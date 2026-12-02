/* RoboTwin — liaison temps réel page <-> ESP32 (WebSocket). Ajoutée APRÈS le script de design, qu'elle ne réécrit pas.
   Principe : l'interface continue de piloter les curseurs ; ce module (1) envoie les consignes à l'ESP32,
   (2) pilote le jumeau 3D avec la position renvoyée par l'ESP32 (position COMMANDÉE, pas mesurée : pas de capteur),
   (3) reflète le mode de sécurité réel du firmware (désarmé / armé / arrêt / hors ligne). */
(function () {
  'use strict';
  var UI = window.RoboTwinUI;
  if (!UI) { console.error('RoboTwinUI absent : lien ESP32 inactif'); return; }
  var AX = ['a1', 'a2', 'a3', 'a4', 'a5', 'a6'];
  var MODE = { DISARMED: 0, ARMED: 1, SOFT_STOP: 2 };
  var host = location.hostname || '192.168.4.1';
  var url = 'ws://' + host + ':81/';

  var ws = null, connected = false, retry = 500, mode = MODE.DISARMED, flags = 0;
  var seq = 0, lastSent = 0, sendTimer = null, pending = null;
  var tel = null;                 // dernière télémétrie {pos[], tgt[]}
  var disp = null;                // position affichée (lissée) du jumeau 3D
  var rtt = null, prevMode = -1, adopted = false;
  var origSet = null, suppress = false;
  function z(v) { return v === 0 ? 1e-6 : v; }   // le design traite 0 comme « absent » pour la base et le roulis : 1e-6° est visuellement identique à 0°
  // Ordre de l'interface : 1 base, 2 épaule, 3 coude, 4 poignet TANGAGE, 5 poignet ROULIS, 6 PINCE.
  // API 3D du design (inchangée) : setAngles(base, épaule, coude, roulis, pince, tangage). Conversion à un seul endroit :
  function draw(a1, a2, a3, a4, a5, a6) { return origSet(z(a1), a2, a3, z(a5), a6, a4); }

  /* ---------- éléments d'interface (créés ici, sans toucher au design) ---------- */
  var led = document.getElementById('conn-led'), label = document.getElementById('conn-label');
  var rttEl = document.createElement('span');
  rttEl.id = 'link-rtt'; rttEl.style.cssText = 'color:#64748b;font-family:var(--font-mono);font-size:10px';
  if (label && label.parentNode) label.parentNode.insertBefore(rttEl, label.nextSibling);
  var toast = document.createElement('div');
  toast.style.cssText = 'position:fixed;left:50%;bottom:16px;transform:translateX(-50%);z-index:80;max-width:92vw;padding:8px 14px;border-radius:8px;background:#7f1d1d;color:#fff;font:12px/1.3 ui-monospace,monospace;display:none;box-shadow:0 4px 14px rgba(0,0,0,.5)';
  document.body.appendChild(toast);
  var toastT = null;
  function say(msg) { toast.textContent = msg; toast.style.display = 'block'; clearTimeout(toastT); toastT = setTimeout(function () { toast.style.display = 'none'; }, 4000); }

  var btnEm = document.getElementById('top-btn-emergency');
  var btnTxt = btnEm ? btnEm.querySelectorAll('span:not(.material-symbols-outlined)') : [];
  function setBtn(t) { for (var i = 0; i < btnTxt.length; i++) btnTxt[i].textContent = t; }

  var mq = window.matchMedia ? window.matchMedia('(max-width: 639px)') : { matches: false };
  function T(long, short) { return mq.matches ? short : long; }   // en-tête étroit (smartphone) : libellés courts
  function setStatus(color, text) {
    if (led) led.className = 'pulse-led ' + color;
    if (label) label.textContent = text;
  }
  function render() {
    if (!connected) {
      setStatus('amber', T('Hors ligne — simulation seule', 'Hors ligne'));
      rttEl.textContent = ''; setBtn('ARRÊT'); UI.setPaused(false); return;
    }
    if (mode === MODE.ARMED) {
      setStatus((flags & 2) ? 'amber' : 'emerald', (flags & 2) ? T('Lien perdu — bras figé', 'Lien perdu') : T('Connecté — servos armés', 'Armé'));
      setBtn('ARRÊT'); UI.setPaused(false);
    } else if (mode === MODE.SOFT_STOP) {
      setStatus('rose', T('ARRÊT actif — bras figé', 'ARRÊT')); setBtn('REPRISE'); UI.setPaused(true);
    } else {
      setStatus('sky', (flags & 8) ? T('Connecté — servos désarmés', 'Désarmé') : T('Connecté — PCA9685 non détecté', 'PCA absent')); setBtn('ARMER'); UI.setPaused(true);
    }
    rttEl.textContent = (rtt == null || mq.matches) ? '' : rtt + ' ms';
  }

  /* ---------- envoi ---------- */
  function raw(s) { if (ws && ws.readyState === 1) { ws.send(s); return true; } return false; }
  function flush() {
    sendTimer = null; if (!pending) return;
    var v = pending; pending = null; lastSent = performance.now();
    raw('S ' + (++seq) + ' ' + v.map(function (x) { return (+x).toFixed(2); }).join(' '));
  }
  function queueSet(v) {            // « le dernier gagne », 50 Hz maximum, la dernière valeur part toujours
    pending = v;
    var wait = 20 - (performance.now() - lastSent);
    if (wait <= 0) flush(); else if (!sendTimer) sendTimer = setTimeout(flush, wait);
  }

  /* ---------- jumeau 3D : enveloppe de setAngles ---------- */
  function install() {
    var api = window.HUMAN_ARM_API;
    if (!api || api.__rt) return false;
    origSet = api.setAngles.bind(api);
    api.setAngles = function (a1, a2, a3, a4, a5, a6) {
      if (suppress) return draw(a1, a2, a3, a4, a5, a6);
      if (!connected) return draw(a1, a2, a3, a4, a5, a6);          // hors ligne : simulation locale
      if (mode === MODE.ARMED) queueSet([a1, a2, a3, a4, a5, a6 === undefined ? 0 : a6]);
      // connecté : la 3D suit la télémétrie (boucle ci-dessous), pas la consigne
    };
    api.__rt = true; return true;
  }
  var tPrev = 0;
  function frame(t) {
    requestAnimationFrame(frame);
    if (!connected || !tel || !origSet) { tPrev = t; return; }
    var dt = Math.min(0.1, (t - tPrev) / 1000); tPrev = t;
    if (!disp) disp = tel.pos.slice();
    var k = Math.min(1, dt * 18);                                       // lissage 25 Hz -> 60 Hz
    for (var i = 0; i < 6; i++) disp[i] += (tel.pos[i] - disp[i]) * k;
    draw(disp[0], disp[1], disp[2], disp[3], disp[4], disp[5]);
  }

  /* Interaction : tant que l'utilisateur touche un curseur / un préréglage, le curseur montre SA consigne ;
     sinon il suit la position actuelle du bras renvoyée par l'ESP32 (curseurs synchrones avec le bras à l'instant T). */
  var lastUser = 0, holding = false;
  function touch() { lastUser = performance.now(); }
  ['pointerdown', 'input', 'change', 'click', 'keydown'].forEach(function (ev) {
    document.addEventListener(ev, function (e) {
      var t = e.target && e.target.closest ? e.target.closest('.presets-grid, #top-btn-home, .servo-item') : null;
      if (t) touch();
    }, true);
  });
    function interacting() {
    return holding || (performance.now() - lastUser < 400);
  }
  function r1(x) { return Math.round(x * 10) / 10; }
  function differs(vals) { var c = UI.getState(); for (var i = 0; i < 6; i++) if (Math.abs(c[AX[i]] - vals[i]) > 0.05) return true; return false; }

  function adopt(vals) {              // aligne curseurs et page sur l'état de l'ESP32 sans rien renvoyer
    var o = {}; for (var i = 0; i < 6; i++) o[AX[i]] = vals[i];
    suppress = true; try { UI.setState(o); } finally { suppress = false; }
  }

  /* ---------- réception ---------- */
  function onMsg(e) {
    var s = String(e.data), p = s.split(' ');
    switch (p[0]) {
      case 'H': {                                                        // H fw min1 max1 ... : vérifie la cohérence des limites
        var bad = [], LIM = (window.RoboTwinTouch && window.RoboTwinTouch.limits) || [];
        for (var i = 0; i < 6; i++) {
          var mn = parseFloat(p[2 + 2 * i]), mx = parseFloat(p[3 + 2 * i]);
          if (LIM[i] && (LIM[i][0] !== mn || LIM[i][1] !== mx)) bad.push(i + 1);
        }
        if (bad.length) say('Limites page ≠ firmware (axes ' + bad.join(', ') + ') — corrigez Config.h ou la page');
        break;
      }
      case 'F': {
        mode = +p[1]; flags = +p[2];
        var pos = [], tgt = [];
        for (var j = 0; j < 6; j++) { pos.push(+p[4 + j]); tgt.push(+p[10 + j]); }
        tel = { pos: pos, tgt: tgt };
        if (!adopted || !(mode === MODE.ARMED && interacting())) {      // sinon : la consigne de l'utilisateur reste affichée
          var cur = pos.map(r1);
          if (!adopted || differs(cur)) adopt(cur);
          adopted = true;
        }
        prevMode = mode;
        render(); break;
      }
      case 'PONG': rtt = Math.max(0, Math.round(performance.now()) - (+p[1])); rttEl.textContent = mq.matches ? '' : rtt + ' ms'; break;
      case 'E': say('ESP32 : ' + p[1] + (p[2] !== '-1' ? ' (axe ' + (+p[2] + 1) + ')' : '') + ' — ' + p.slice(3).join(' ')); break;
    }
  }

  /* ---------- connexion avec reprise automatique ---------- */
  function open() {
    try { ws = new WebSocket(url); } catch (e) { setTimeout(open, retry); return; }
    ws.onopen = function () { connected = true; retry = 500; adopted = false; prevMode = -1; disp = null; render(); };
    ws.onmessage = onMsg;
    ws.onclose = function () { connected = false; tel = null; render(); setTimeout(open, retry); retry = Math.min(2000, retry * 2); };
    ws.onerror = function () { try { ws.close(); } catch (e) {} };
  }
  setInterval(function () { raw('PING ' + Math.round(performance.now())); }, 500);   // maintient le lien vivant côté ESP32 + mesure la latence

  /* ---------- bouton ARRÊT / ARMER / REPRISE ---------- */
  if (btnEm) btnEm.addEventListener('click', function (ev) {
    if (!connected) return;                       // hors ligne : comportement d'origine de la page
    ev.stopImmediatePropagation();
    if (mode === MODE.ARMED) raw('STOP');
    else if (mode === MODE.SOFT_STOP) raw('RESUME');
    else {
      var t = tel ? tel.pos.map(function (x) { return Math.round(x); }).join(' / ') : '?';
      if (window.confirm('Armer les servos ?\nLe bras va rejoindre : ' + t + ' (axes 1→6).\nLa position réelle actuelle n’est pas mesurée : dégagez la zone.')) raw('ARM');
    }
  }, true);

  window.RoboTwinLink = { send: raw, say: say, hold: function (on) { holding = !!on; if (!on) touch(); },
    state: function () { return { connected: connected, mode: mode, flags: flags, rtt: rtt, tel: tel }; } };
  function start() { if (!install()) { setTimeout(start, 50); return; } render(); requestAnimationFrame(frame); open(); }
  start();
})();

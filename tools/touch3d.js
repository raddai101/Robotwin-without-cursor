/* RoboTwin — pilotage DIRECT dans la zone 3D : on touche une partie du bras et on la fait pivoter (plus de curseurs).
   - Base / tourelle ............ axe 1   - Humérus / épaule ........ axe 2   - Avant-bras / coude ...... axe 3
   - Boule + paume du poignet ... axe 4 (tangage)   - Collier du poignet ... axe 5 (roulis)   - Mâchoires ... axe 6 (pince)
   Aucun calcul d'IK : on tourne directement l'articulation (angle d'articulation). L'angle est déduit du mouvement du doigt
   par rapport à la tangente du mouvement de l'articulation à l'écran (valable quelle que soit la vue/orbite).
   Les angles passent ensuite par l'état de la page (RoboTwinUI) puis par link.js -> ESP32 (qui valide et borne par refus). */
(function () {
  'use strict';
  var UI = window.RoboTwinUI;
  if (!UI) { console.error('RoboTwinUI absent : pilotage 3D inactif'); return; }
  var SLOTS = ['a1', 'a2', 'a3', 'a4', 'a5', 'a6'];
  var NAMES = ['Base', 'Épaule', 'Coude', 'Tangage', 'Roulis', 'Pince'];
  var LIM = [[0, 180], [0, 90], [0, 140], [-45, 45], [0, 180], [0, 82]];   // doit rester identique à Config.h (le firmware le vérifie)
  var RAD2DEG = 180 / Math.PI;
  var G = null, T = null, dom = null, joints = [], allMeshes = [], meshJoint = new Map();
  var ring = null, drag = null, hover = null, shownSlot = -1, hudEl = null, chips = [], hintEl = null, usedOnce = false;

  function clamp(v, a, b) { return Math.min(Math.max(v, a), b); }
  function link() { return window.RoboTwinLink || {}; }

  /* ---------- articulations (définies à partir des objets exposés par le design) ---------- */
  function setup() {
    G = window.RoboTwin3D; if (!G) return false;
    T = window.THREE; dom = G.renderer.domElement;
    var p = G.parts, g = G.groups;
    joints = [
      { slot: 0, group: g.baseRot,       axis: [0, 1, 0], scale: 1,           meshes: p.a1,  ring: 1.7 },
      { slot: 1, group: g.shoulderPitch, axis: [1, 0, 0], scale: 1,           meshes: p.a2,  ring: 0.85 },
      { slot: 2, group: g.elbow,         axis: [1, 0, 0], scale: 1,           meshes: p.a3,  ring: 0.75 },
      { slot: 3, group: g.wristPitch,    axis: [1, 0, 0], scale: 1,           meshes: p.a4,  ring: 0.55 },
      { slot: 4, group: g.wristRoll,     axis: [0, 1, 0], scale: 1,           meshes: p.a5,  ring: 0.5 },
      { slot: 5, group: g.jawLeft,       axis: [0, 0, 1], scale: -82 / 26,    meshes: p.a6L, ring: 0.3, openDir: -1 },   // mâchoire gauche : rotation.z = -angle
      { slot: 5, group: g.jawRight,      axis: [0, 0, 1], scale: 82 / 26,     meshes: p.a6R, ring: 0.3, openDir: 1 }
    ];
    joints.forEach(function (j) { j.meshes.forEach(function (m) { allMeshes.push(m); meshJoint.set(m, j); }); });
    ring = new T.Mesh(new T.RingGeometry(0.5, 0.58, 56),
      new T.MeshBasicMaterial({ color: 0x00f0ff, transparent: true, opacity: 0.9, side: T.DoubleSide, depthTest: false }));
    ring.renderOrder = 999; ring.visible = false; G.scene.add(ring);
    return true;
  }

  /* ---------- géométrie écran ---------- */
  function toScreen(v) {
    var r = dom.getBoundingClientRect(), n = v.clone().project(G.camera);
    return { x: (n.x + 1) / 2 * r.width + r.left, y: (1 - n.y) / 2 * r.height + r.top };
  }
  function frame(j) {                       // pivot et axe de rotation en repère monde (à l'instant courant)
    var P = j.group.getWorldPosition(new T.Vector3());
    var A = new T.Vector3(j.axis[0], j.axis[1], j.axis[2]).transformDirection(j.group.parent.matrixWorld);
    return { P: P, A: A };
  }
  function tangentPx(j, X) {                // vitesse écran (px par radian) d'un point X lié à l'articulation
    var f = frame(j), t = new T.Vector3().crossVectors(f.A, X.clone().sub(f.P));
    var s0 = toScreen(X), s1 = toScreen(X.clone().addScaledVector(t, 0.02));
    return [(s1.x - s0.x) / 0.02, (s1.y - s0.y) / 0.02];
  }

  /* ---------- sélection d'une partie ---------- */
  var ray = null;
  function pick(cx, cy) {
    var r = dom.getBoundingClientRect();
    if (!ray) ray = new T.Raycaster();
    ray.setFromCamera(new T.Vector2((cx - r.left) / r.width * 2 - 1, -((cy - r.top) / r.height) * 2 + 1), G.camera);
    var hits = ray.intersectObjects(allMeshes, false);
    if (hits.length) {
      var h = hits[0], j = meshJoint.get(h.object);
      return { joint: j, mesh: h.object, local: h.object.worldToLocal(h.point.clone()) };
    }
    var best = null, bd = 34;               // tolérance au doigt : pièce la plus proche à moins de 34 px
    allMeshes.forEach(function (m) {
      var c = m.getWorldPosition(new T.Vector3()), s = toScreen(c), d = Math.hypot(s.x - cx, s.y - cy);
      if (d < bd) { bd = d; best = { joint: meshJoint.get(m), mesh: m, local: new T.Vector3(0, 0, 0) }; }
    });
    return best;
  }

  /* ---------- glisser ---------- */
  function value(slot) { return UI.getState()[SLOTS[slot]]; }
  function onDown(e) {
    if (e.button !== undefined && e.button !== 0) return;
    var h = pick(e.clientX, e.clientY);
    if (!h) return;                                       // rien sous le doigt : l'orbite de la caméra (design) fonctionne comme avant
    if (UI.isPaused()) {
      var L = link(); if (L.say) L.say(L.state && L.state().connected ? 'Servos non armés : appuyez sur ARMER (ou REPRISE) pour piloter le bras' : 'Pilotage indisponible');
      return;
    }
    e.stopImmediatePropagation(); e.preventDefault();
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY, joint: h.joint, mesh: h.mesh, local: h.local };
    try { G.container.setPointerCapture(e.pointerId); } catch (x) {}
    if (link().hold) link().hold(true);
    shownSlot = h.joint.slot; usedOnce = true; showRing(h.joint); render();
  }
  function onMove(e) {
    if (drag && e.pointerId === drag.id) {
      var dx = e.clientX - drag.x, dy = e.clientY - drag.y;
      drag.x = e.clientX; drag.y = e.clientY;
      if (dx || dy) apply(dx, dy);
      return;
    }
    if (!drag && e.pointerType === 'mouse') {             // survol (souris) : met en évidence l'articulation visée
      var h = pick(e.clientX, e.clientY);
      hover = h ? h.joint : null; shownSlot = hover ? hover.slot : -1;
      G.container.style.cursor = h ? 'pointer' : '';
      if (hover) showRing(hover); else if (ring) ring.visible = false;
      render();
    }
  }
  function onUp(e) {
    if (!drag || e.pointerId !== drag.id) return;
    try { G.container.releasePointerCapture(e.pointerId); } catch (x) {}
    drag = null; if (link().hold) link().hold(false);
    if (ring) ring.visible = false; shownSlot = -1; render();
  }
  function apply(dx, dy) {
    var j = drag.joint, X = drag.mesh.localToWorld(drag.local.clone());
    var d = tangentPx(j, X), m2 = d[0] * d[0] + d[1] * d[1], dth;
    if (m2 < 400 && j.openDir) {                          // mâchoires vues de face : tirer vers l'extérieur = ouvrir, vers l'intérieur = fermer
      var cur0 = value(5), nv0 = clamp(cur0 + j.openDir * dx * 0.5, LIM[5][0], LIM[5][1]);
      if (Math.abs(nv0 - cur0) > 1e-6) UI.setState({ a6: Math.round(nv0 * 100) / 100 });
      return;
    }
    if (m2 < 400) dth = -dy * 0.012;                      // articulation vue « de bout » : repli sur le glissement vertical
    else dth = (dx * d[0] + dy * d[1]) / m2;
    dth = clamp(dth, -0.35, 0.35);
    var cur = value(j.slot), lim = LIM[j.slot];
    var nv = clamp(cur + j.scale * dth * RAD2DEG, lim[0], lim[1]);
    if (Math.abs(nv - cur) > 1e-6) { var o = {}; o[SLOTS[j.slot]] = Math.round(nv * 100) / 100; UI.setState(o); }
  }
  function showRing(j) {
    var f = frame(j);
    ring.position.copy(f.P); ring.quaternion.setFromUnitVectors(new T.Vector3(0, 0, 1), f.A);
    ring.scale.setScalar(j.ring); ring.visible = true;
  }

  /* ---------- affichage des angles (remplace les curseurs) ---------- */
  function buildHud() {
    var card = document.querySelector('.viewer-card'); if (!card) return;
    hudEl = document.createElement('div'); hudEl.className = 'joint-hud';
    hintEl = document.createElement('div'); hintEl.className = 'joint-hint';
    hintEl.textContent = 'Touchez une partie du bras et faites-la pivoter';
    hudEl.appendChild(hintEl);
    var row = document.createElement('div'); row.className = 'joint-row'; hudEl.appendChild(row);
    for (var i = 0; i < 6; i++) {
      var c = document.createElement('span'); c.className = 'joint-chip'; c.setAttribute('data-slot', SLOTS[i]);
      c.innerHTML = '<b>' + (i + 1) + '</b><span class="nm">' + NAMES[i] + '</span><span class="val">–</span>';
      row.appendChild(c); chips.push(c);
    }
    card.appendChild(hudEl); placeHud();
    window.addEventListener('resize', placeHud);
  }
  function placeHud() {
    var f = document.querySelector('.viewer-footer');
    if (hudEl) hudEl.style.bottom = ((f ? f.offsetHeight : 0) + 6) + 'px';
  }
  var lastTxt = [];
  function render() {
    if (!hudEl) return;
    var st = UI.getState();
    for (var i = 0; i < 6; i++) {
      var t = (Math.round(st[SLOTS[i]] * 10) / 10) + '°';
      if (lastTxt[i] !== t) { lastTxt[i] = t; chips[i].querySelector('.val').textContent = t; }
      chips[i].classList.toggle('active', i === shownSlot);
    }
    hintEl.style.display = usedOnce ? 'none' : '';
  }
  function loop() {
    requestAnimationFrame(loop); render();
    if (ring && ring.visible) { var j = drag ? drag.joint : hover; if (j) showRing(j); }
  }

  /* ---------- API de test / diagnostic ---------- */
  function jointOf(i) { return joints[i]; }
  function center(i, k) { var m = joints[i].meshes[k || 0]; return new T.Box3().setFromObject(m).getCenter(new T.Vector3()); }
  window.RoboTwinTouch = {
    ready: function () { return !!G; },
    partScreenPos: function (i, k) { return toScreen(center(i, k)); },
    tangentPx: function (i, k) { return tangentPx(jointOf(i), center(i, k)); },
    // diagnostic/test : point d'écran où l'on saisit réellement l'articulation i (premier point visible de ses pièces)
    tangentAt: function (i, x, y) { var h = pick(x, y); return h ? tangentPx(h.joint, h.mesh.localToWorld(h.local.clone())) : [0, 0]; },
    findPick: function (i, k) {
      var j = jointOf(i), best = null;
      j.meshes.forEach(function (m, mi) {
        if (k !== undefined && k !== null && mi !== k) return;
        var b = new T.Box3().setFromObject(m), c = b.getCenter(new T.Vector3()), sz = b.getSize(new T.Vector3());
        for (var a = -0.5; a <= 0.5 && !best; a += 0.25) for (var bb = -0.5; bb <= 0.5 && !best; bb += 0.25) for (var cc = -0.5; cc <= 0.5 && !best; cc += 0.25) {
          var q = c.clone().add(new T.Vector3(sz.x * a, sz.y * bb, sz.z * cc)), s2 = toScreen(q), h = pick(s2.x, s2.y);
          if (h && h.joint === j && h.mesh === m) best = { x: s2.x, y: s2.y };
        }
      });
      return best;
    },
    limits: LIM
  };

  function start() {
    if (!window.RoboTwin3D) { setTimeout(start, 50); return; }
    if (!setup()) return;
    buildHud();
    var c = G.container;
    c.addEventListener('pointerdown', onDown, true);
    c.addEventListener('pointermove', onMove);
    c.addEventListener('pointerup', onUp);
    c.addEventListener('pointercancel', onUp);
    c.style.touchAction = 'none';
    requestAnimationFrame(loop);
  }
  start();
})();

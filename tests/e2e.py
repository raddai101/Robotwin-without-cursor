import json, time, urllib.request, sys
from playwright.sync_api import sync_playwright
OUT = '/home/claude/w2/tests/shots'; import os; os.makedirs(OUT, exist_ok=True)
res = []
def check(name, ok, info=''):
    res.append(ok); print(('OK   ' if ok else 'ECHEC'), name, info)
def st(pg): return pg.evaluate("()=>{const s=RoboTwinLink.state();return {c:s.connected,m:s.mode,f:s.flags,rtt:s.rtt,pos:s.tel&&s.tel.pos,tgt:s.tel&&s.tel.tgt,label:document.getElementById('conn-label').textContent,btn:document.querySelector('#top-btn-emergency span:not(.material-symbols-outlined)').textContent}}")
def wait(pg, js, ms=4000):
    t = time.time()
    while time.time() - t < ms / 1000:
        if pg.evaluate(js): return True
        pg.wait_for_timeout(30)
    return False

def drag(pg, i, dx, dy, k=None, steps=8):
    p0 = pg.evaluate("([i,k])=>RoboTwinTouch.findPick(i,k)", [i, k]); pg.mouse.move(p0['x'], p0['y']); pg.mouse.down()
    for n in range(1, steps + 1): pg.mouse.move(p0['x'] + dx * n / steps, p0['y'] + dy * n / steps)
    pg.mouse.up(); return p0
def chips(pg): return pg.evaluate("()=>[...document.querySelectorAll('.joint-chip .val')].map(e=>parseFloat(e.textContent))")
def sframes(): return [l for l in json.load(urllib.request.urlopen('http://localhost:8099/__log')) if l.startswith('S ')]
with sync_playwright() as p:
    b = p.chromium.launch(args=['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'])
    pg = b.new_page(viewport={'width': 1400, 'height': 900})
    errs = []; reqs = []
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append('PAGEERR ' + str(e)))
    pg.on('request', lambda r: reqs.append(r.url)); pg.on('dialog', lambda d: d.accept())
    pg.goto('http://localhost:8099/'); 
    check('lien établi (désarmé)', wait(pg, "()=>window.RoboTwinLink&&RoboTwinLink.state().connected&&RoboTwinLink.state().tel"), st(pg)['label'])
    pg.wait_for_timeout(1200); s = st(pg)
    check('mode DÉSARMÉ affiché, bouton = ARMER', s['m'] == 0 and s['btn'] == 'ARMER', f"{s['label']} / {s['btn']}")
    check('latence mesurée (PING/PONG) disponible', s['rtt'] is not None, f"{s['rtt']} ms (boucle locale)")
    check('aucune requête externe', all(u.startswith('http://localhost') or u.startswith('ws://localhost') or u.startswith('data:') for u in reqs), str([u for u in reqs if not u.startswith('http://localhost')][:3]))
    check('aucune erreur console', not errs, str(errs[:3]))
    check('plus aucun curseur dans la page', pg.evaluate("()=>document.querySelectorAll('input[type=range], .servo-range, .servo-item').length")==0)
    check('pastilles d\'angles 1..6 affichées (90,0,0,0,90,0)', chips(pg)==[90,0,0,0,90,0], str(chips(pg)))
    # désarmé : un glissement dans la 3D ne doit rien envoyer et doit expliquer pourquoi
    drag(pg, 2, 0, 60, 2); pg.wait_for_timeout(300)
    log = json.load(urllib.request.urlopen('http://localhost:8099/__log')); check('désarmé : glissement 3D bloqué, aucune consigne envoyée', not any(l.startswith('S ') for l in log) and chips(pg)[2]==0, str(log[-2:]))
    check('désarmé : message « Servos non armés »', 'non armés' in pg.evaluate("()=>[...document.body.children].find(e=>e.style.cssText.includes('fixed')).textContent"))
    # armer
    pg.click('#top-btn-emergency'); check('armé', wait(pg, "()=>RoboTwinLink.state().mode===1"), st(pg)['label'])
    # preset Portée avant -> arrive aux bons angles
    t0 = time.time(); pg.click('#preset-reach')
    first = wait(pg, "()=>RoboTwinLink.state().tel&&RoboTwinLink.state().tel.pos[1]>0.5", 2000); lat = (time.time() - t0) * 1000
    check('le bras (simulé) démarre après le clic', first, f'{lat:.0f} ms clic->1er mouvement (inclut 25 Hz + Playwright)')
    pg.wait_for_timeout(100)
    seen = None; r = None
    for _ in range(60):
        r = pg.evaluate("()=>({chip:parseFloat(document.querySelector('.joint-chip[data-slot=a3] .val').textContent),pos:RoboTwinLink.state().tel.pos[2]})")
        if 5 < r['pos'] < 65 and abs(r['chip'] - r['pos']) < 2: seen = r; break
        pg.wait_for_timeout(40)
    check('pastille axe 3 = position ACTUELLE du bras pendant le mouvement (pas la consigne 75)', seen is not None, str(seen or r))
    want = [90, 45, 75, 0, 90, 45]
    ok = wait(pg, "()=>{const p=RoboTwinLink.state().tel.pos,w=%s;return p.every((v,i)=>Math.abs(v-w[i])<0.1)}" % json.dumps(want), 6000)
    s = st(pg); check('position finale = consigne (6 axes)', ok, str([round(x, 2) for x in s['pos']]))
    log = json.load(urllib.request.urlopen('http://localhost:8099/__log')); last = [l for l in log if l.startswith('S ')][-1].split()
    check('trame S envoyée avec les 6 angles du preset', [float(x) for x in last[2:]] == [90, 45, 75, 0, 90, 45], ' '.join(last))
    pg.wait_for_timeout(600)
    check('pastilles alignées sur la consigne', chips(pg) == want, str(chips(pg)))
    pg.screenshot(path=OUT + '/armed.png')
    # glissement dans la 3D : on saisit chaque partie, la bonne articulation (et elle seule) bouge
    pg.click('#top-btn-home'); wait(pg, "()=>RoboTwinLink.state().tel.pos.every((v,i)=>Math.abs(v-[90,0,0,0,90,0][i])<0.1)", 8000); pg.wait_for_timeout(600)
    cases = [(0,'Base',200,0,0,lambda b,a: a[0]!=b[0]),(1,'Épaule',0,70,3,lambda b,a: a[1]>b[1]),(2,'Coude',0,70,2,lambda b,a: a[2]>b[2]),(3,'Tangage',0,-50,1,lambda b,a: a[3]!=b[3]),(4,'Roulis',150,0,0,lambda b,a: a[4]!=b[4]),(5,'Pince (G)',-40,0,0,lambda b,a: a[5]>b[5]),(6,'Pince (D)',40,0,0,lambda b,a: a[5]>b[5])]
    for i,nm,dx,dy,k,test in cases:
        before = chips(pg); drag(pg, i, dx, dy, k); pg.wait_for_timeout(250); after = chips(pg)
        others = [j for j in range(6) if j != (5 if i==6 else i) and abs(after[j]-before[j])>0.01]
        check(f'glisser « {nm} » : seule l\'articulation correspondante change', test(before, after) and not others, f'{before} -> {after}')
        pg.click('#top-btn-home'); wait(pg, "()=>RoboTwinLink.state().tel.pos.every((v,i)=>Math.abs(v-[90,0,0,0,90,0][i])<0.1)", 9000); pg.wait_for_timeout(300)
    # rafale : trames limitées à 50 Hz, la dernière = valeur affichée
    n0 = len(sframes()); t0 = time.time(); drag(pg, 2, 0, 90, 2, steps=60); dt = time.time() - t0; pg.wait_for_timeout(300); fr = sframes(); nf = len(fr) - n0
    check('rafale de 60 mouvements : cadence <= 50 Hz et dernière trame = pastille 3', nf / max(dt, .01) <= 55 and abs(float(fr[-1].split()[4]) - chips(pg)[2]) < 0.06, f'{nf} trames en {dt:.2f} s ({nf/dt:.0f}/s), dernière {fr[-1]}, pastille {chips(pg)[2]}')
    pg.click('#top-btn-home'); wait(pg, "()=>RoboTwinLink.state().tel.pos.every((v,i)=>Math.abs(v-[90,0,0,0,90,0][i])<0.1)", 9000)
    # sens : la pointe du bras suit le doigt (coude/épaule en pose « portée avant »)
    pg.click('#preset-reach'); wait(pg, "()=>Math.abs(RoboTwinLink.state().tel.pos[2]-75)<0.1", 9000); pg.wait_for_timeout(300)
    for i,nm,K in [(1,'épaule',3),(2,'coude',2)]:
        for sg in (1, -1):
            pg.evaluate("()=>RoboTwinLink.send('S 4998 90 45 75 0 90 45')"); wait(pg, "()=>RoboTwinLink.state().tel.pos.every((v,i)=>Math.abs(v-[90,45,75,0,90,45][i])<0.1)", 9000); pg.wait_for_timeout(500)
            p0 = pg.evaluate("([i,k])=>RoboTwinTouch.findPick(i,k)", [i, K]); d = pg.evaluate("([i,p])=>RoboTwinTouch.tangentAt(i,p.x,p.y)", [i, p0]); n = (d[0]**2 + d[1]**2) ** .5
            u = [sg * d[0] / n, sg * d[1] / n]; t0 = pg.evaluate("()=>RoboTwinTouch.partScreenPos(5)")
            drag(pg, i, u[0] * 8, u[1] * 8, K); wait(pg, "()=>!(RoboTwinLink.state().flags&1)", 6000); pg.wait_for_timeout(300)
            t1 = pg.evaluate("()=>RoboTwinTouch.partScreenPos(5)"); dot = (t1['x'] - t0['x']) * u[0] + (t1['y'] - t0['y']) * u[1]
            check(f'sens {nm} ({"+" if sg>0 else "-"}) : la pointe suit le doigt à l\'écran', dot > 3, f'{dot:.0f} px ; angles apres {chips(pg)} ; tangente {[round(x) for x in d]}')
    # orbite caméra toujours possible sur le fond
    c0 = pg.evaluate("()=>RoboTwin3D.camera.position.toArray()"); pg.mouse.move(120, 300); pg.mouse.down(); pg.mouse.move(260, 330, steps=6); pg.mouse.up()
    check('glisser sur le fond = orbite de la caméra (inchangé)', c0 != pg.evaluate("()=>RoboTwin3D.camera.position.toArray()"))
    pg.evaluate("()=>RoboTwinLink.send('S 4999 90 45 75 0 90 45')"); wait(pg, "()=>Math.abs(RoboTwinLink.state().tel.pos[1]-45)<0.1", 9000)
    # 0° sur l'axe 1 : pas de retour à 90°, pas de saut brusque dans l'affichage 3D
    pg.evaluate("()=>{window.__rad=[];const T=window.THREE,o=T.MathUtils.degToRad;window.THREE=Object.assign({},T,{MathUtils:Object.assign({},T.MathUtils,{degToRad:function(x){window.__rad.push(x);return o(x)}})})}")   # MathUtils est gelé : on remplace l'espace de noms (espion, sans modifier la page)
    pg.evaluate("()=>RoboTwinLink.send('S 5000 0 45 75 0 90 45')")
    ok = wait(pg, "()=>RoboTwinLink.state().tel.pos[0]<0.05", 6000); pg.wait_for_timeout(200)
    ser = pg.evaluate("()=>{const r=window.__rad,o=[];for(let i=0;i<r.length-5;i+=6)o.push(r[i]);return o}")
    check('axe 1 à 0° : le modèle 3D affiche -90° (et non 0 = retour à 90°)', ok and abs(ser[-1] + 90) < 0.01, f'dernier={ser[-1]:.3f} ({len(ser)} images)')
    pg.evaluate("()=>RoboTwinLink.send('S 5001 1 45 75 0 90 45')"); pg.wait_for_timeout(1200)
    pg.evaluate("()=>RoboTwinLink.send('S 5002 90 45 75 0 90 45')"); wait(pg, "()=>Math.abs(RoboTwinLink.state().tel.pos[0]-90)<0.05", 6000); pg.wait_for_timeout(200)
    ser = pg.evaluate("()=>{const r=window.__rad,o=[];for(let i=0;i<r.length-5;i+=6)o.push(r[i]);return o}")
    steps = [abs(ser[i + 1] - ser[i]) for i in range(len(ser) - 1)]
    check('axe 1 : 90° -> 0° -> 1° -> 90° sans saut de 90° dans l\'affichage', max(steps) < 15, f'saut max {max(steps):.2f}°/image sur {len(ser)} images (images lentes du Chromium sans GPU)')
    pg.evaluate("()=>{window.__rad.length=0}")
    pg.evaluate("()=>RoboTwinLink.send('S 7000 90 45 75 20 120 41')")
    wait(pg, "()=>{const p=RoboTwinLink.state().tel.pos;return Math.abs(p[3]-20)<0.05&&Math.abs(p[4]-120)<0.05&&Math.abs(p[5]-41)<0.05}", 8000); pg.wait_for_timeout(300)
    last6 = pg.evaluate("()=>window.__rad.slice(-6)")
    # appels degToRad de setAngles : base-90, épaule, coude, roulis-90, tangage, mâchoire
    check('3D : roulis=120 -> 30°, tangage=20 -> 20°, pince=41 -> mâchoire 13° (chaque angle sur la bonne articulation)', abs(last6[3] - 30) < 0.01 and abs(last6[4] - 20) < 0.01 and abs(last6[5] - 13) < 0.01, str([round(x, 2) for x in last6]))
    pg.evaluate("()=>RoboTwinLink.send('S 7001 90 45 75 0 90 45')"); wait(pg, "()=>RoboTwinLink.state().tel.pos[5]>44.95", 8000)
    # limites : refus explicite, pas de saturation
    pg.evaluate("()=>RoboTwinLink.send('S 999 90 95 0 0 90 0')"); pg.wait_for_timeout(300)
    toast = pg.evaluate("()=>[...document.body.children].find(e=>e.style.cssText.includes('fixed')).textContent")
    check('hors limites : refus RANGE affiché (axe 2)', 'RANGE' in toast and 'axe 2' in toast, toast)
    pg.evaluate("()=>RoboTwinLink.send('S 1000 90 0 0 90 0 NaN')"); pg.wait_for_timeout(250)
    check('NaN refusé', 'PARSE' in pg.evaluate("()=>[...document.body.children].find(e=>e.style.cssText.includes('fixed')).textContent"))
    # arrêt logiciel
    pg.click('#top-btn-emergency'); check('arrêt logiciel (freinage)', wait(pg, "()=>RoboTwinLink.state().mode===2"), st(pg)['label'])
    pg.wait_for_timeout(1500); s = st(pg); check('arrêté : plus de mouvement', not (s['f'] & 1))
    check('bouton = REPRISE', s['btn'] == 'REPRISE')
    pg.click('#top-btn-emergency'); check('reprise -> armé', wait(pg, "()=>RoboTwinLink.state().mode===1"))
    # ARRÊT virtuel : priorité sur une consigne, aucune reprise automatique
    pg.click('#top-btn-emergency'); wait(pg, "()=>RoboTwinLink.state().mode===2")
    pg.evaluate("()=>RoboTwinLink.send('S 6000 80 0 0 0 90 0')"); pg.wait_for_timeout(250)
    check('consigne refusée pendant l\'ARRÊT', 'STOPPED' in pg.evaluate("()=>[...document.body.children].find(e=>e.style.cssText.includes('fixed')).textContent"))
    pg.wait_for_timeout(2500); check('toujours à l\'arrêt après 2,5 s (pas de reprise seule)', st(pg)['m'] == 2)
    pg.screenshot(path=OUT + '/stop.png')
    pg.evaluate("()=>RoboTwinLink.send('DISARM')"); check('DISARM -> désarmé', wait(pg, "()=>RoboTwinLink.state().mode===0"), st(pg)['label'])

    # ---------- Smartphone : zone 3D plein écran, glisser au doigt ----------
    ctx = b.new_context(viewport={'width': 360, 'height': 640}, is_mobile=True, has_touch=True)
    mp = ctx.new_page(); mp.on('dialog', lambda d: d.accept()); mp.goto('http://localhost:8099/')
    wait(mp, "()=>window.RoboTwinLink&&RoboTwinLink.state().connected&&RoboTwinLink.state().tel"); mp.wait_for_timeout(800)
    h = mp.evaluate("()=>document.getElementById('canvas-container').getBoundingClientRect().height")
    check('mobile : zone 3D grande (> 55 % de la hauteur), aucun curseur', h > 640 * .55 and mp.evaluate("()=>document.querySelectorAll('input[type=range]').length")==0, f'{h:.0f} px')
    check('mobile : pas de défilement horizontal', mp.evaluate("()=>document.documentElement.scrollWidth<=360"))
    mp.click('#top-btn-emergency'); wait(mp, "()=>RoboTwinLink.state().mode===1")
    if mp.evaluate("()=>RoboTwinLink.state().mode")==1:
        mp.click('#top-btn-home'); wait(mp, "()=>RoboTwinLink.state().tel.pos.every((v,i)=>Math.abs(v-[90,0,0,0,90,0][i])<0.1)", 9000); mp.wait_for_timeout(300)
    p0 = mp.evaluate("()=>RoboTwinTouch.findPick(2)"); d = mp.evaluate("([p])=>RoboTwinTouch.tangentAt(2,p.x,p.y)", [p0]); nn = (d[0]**2 + d[1]**2) ** .5
    ux, uy = (d[0] / nn, d[1] / nn) if nn > 1 else (0, 1)
    cdp = ctx.new_cdp_session(mp)
    def touch(typ, x, y): cdp.send('Input.dispatchTouchEvent', {'type': typ, 'touchPoints': [] if typ == 'touchEnd' else [{'x': x, 'y': y}]})
    touch('touchStart', p0['x'], p0['y'])
    for n in range(1, 9): touch('touchMove', p0['x'], p0['y'] + 6 * n)
    mp.wait_for_timeout(150); v1 = mp.evaluate("()=>parseFloat(document.querySelector('.joint-chip[data-slot=a3] .val').textContent)")
    for n in range(1, 17): touch('touchMove', p0['x'], p0['y'] + 48 - 6 * n)
    touch('touchEnd', 0, 0); mp.wait_for_timeout(300)
    v = mp.evaluate("()=>parseFloat(document.querySelector('.joint-chip[data-slot=a3] .val').textContent)")
    check('mobile : glisser un doigt sur le coude le fait pivoter (touch, bas puis haut)', max(v, v1) > 5, str([v, ux, uy, p0, mp.evaluate("()=>[RoboTwinLink.state().mode, RoboTwinUI.isPaused(), RoboTwinUI.getState()]")]))
    mp.screenshot(path=OUT + '/phone_scrolled.png')
    ctx.close()
    b.close()
print('\n%d/%d vérifications OK' % (sum(res), len(res))); sys.exit(0 if all(res) else 1)

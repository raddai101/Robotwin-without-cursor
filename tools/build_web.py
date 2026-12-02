#!/usr/bin/env python3
"""Génère WebPage.h et WebAssets.{h,cpp} du firmware à partir de la page de design de l'utilisateur.
Usage : build_web.py <design.html> <dossier_firmware>
Modifications apportées à la page (le CSS, le design 3D et les articulations ne sont PAS modifiés) :
  1. Google Fonts / three.js CDN / Material Symbols -> ressources locales (le point d'accès n'a pas Internet).
  2. Icônes Material Symbols -> SVG intégrés.
  3. Exposition de window.RoboTwinUI (état/pause) ; libellé initial cohérent.
  4. Ajout de link.js : WebSocket temps réel, curseurs synchrones avec le bras, contournement du `s1 || 90` du design (0° -> 1e-6°).
"""
import sys, re, os, gzip, subprocess, base64, tempfile, pathlib, shutil
SRC, FW = sys.argv[1], sys.argv[2]
SLIDERS = '--sliders' in sys.argv   # version AVEC curseurs (design d'origine) ; sinon version SANS curseurs (pilotage direct 3D)
HERE = pathlib.Path(__file__).resolve().parent
APP = pathlib.Path('/home/claude/w/app')
html = open(SRC, encoding='utf-8').read()

def sub1(old, new, s):
    assert s.count(old) == 1, f"motif introuvable/ambigu ({s.count(old)}): {old[:60]!r}"
    return s.replace(old, new)

# 1) Ressources externes -> locales (le point d'accès n'a pas Internet). CSS et design : inchangés.
html, n = re.subn(r'<link [^>]*href="https://fonts\.[^>]*>\s*', '', html); assert n == 4, n
html = sub1('<script src="https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"></script>', '<script src="/three.min.js"></script>', html)
fonts = [('Geist', 'geist', '300 700'), ('JetBrains Mono', 'jetbrains-mono', '400 600'), ('Space Grotesk', 'space-grotesk', '500 700')]
ff = ''.join("  @font-face{font-family:'%s';font-style:normal;font-weight:%s;font-display:swap;src:url(/f/%s.woff2) format('woff2')}\n" % (n, w, s) for n, s, w in fonts)
extra = ff + """  .material-symbols-outlined{display:inline-block;width:1em;height:1em;flex:none;vertical-align:middle}
  .pulse-led.amber{background-color:#fbbf24;box-shadow:0 0 8px rgba(251,191,36,.6)}
  .pulse-led.sky{background-color:#38bdf8;box-shadow:0 0 8px rgba(56,189,248,.6);animation:none}
"""
html = sub1('<style>\n', '<style>\n' + extra, html)

# 2) Icônes Material Symbols -> SVG intégrés (mêmes classes, mêmes styles en ligne)
ICON = {
 'precision_manufacturing': '<path d="M3 20h8M7 20v-5l5-6h4M16 9l4 4M12 9a2 2 0 1 0 4 0 2 2 0 0 0-4 0M18.5 14.5l2 2"/>',
 'psychology': '<circle cx="12" cy="12" r="2.2"/><circle cx="5" cy="6" r="1.6"/><circle cx="19" cy="6" r="1.6"/><circle cx="5" cy="18" r="1.6"/><circle cx="19" cy="18" r="1.6"/><path d="M6.3 7l4 3.6M17.7 7l-4 3.6M6.3 17l4-3.6M17.7 17l-4-3.6"/>',
 'home': '<path d="M3 11l9-8 9 8M5 10v10h5v-6h4v6h5V10"/>',
 'pan_tool': '<path d="M8 13V5a1.5 1.5 0 0 1 3 0v6M11 11V3.5a1.5 1.5 0 0 1 3 0V11M14 11V5a1.5 1.5 0 0 1 3 0v8M8 13l-1.6-2.2a1.5 1.5 0 0 0-2.4 1.8L8 19a5 5 0 0 0 4 2h2a5 5 0 0 0 5-5v-3"/>',
 'pinch': '<path d="M4 4l6 6M20 4l-6 6M10 10l2 2 2-2M12 12v8M9 16l3 4 3-4"/>',
 'bedtime': '<path d="M20 14.5A8 8 0 0 1 9.5 4 8.5 8.5 0 1 0 20 14.5z"/>',
}
def icon(m):
    st = m.group(1) or ''
    return ('<svg class="material-symbols-outlined"%s viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" '
            'stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">%s</svg>') % (st, ICON[m.group(2)])
html, n = re.subn(r'<span class="material-symbols-outlined"( style="[^"]*")?>(\w+)</span>', icon, html); assert n == 8, n

# 2b) Nouvel ordre des moteurs : 4 = poignet tangage (ex-6), 5 = poignet roulis (ex-4), 6 = pince (ex-5).
#     Les curseurs, préréglages et l'état de la page suivent le nouvel ordre ; l'API 3D (setAngles) n'est PAS modifiée :
#     link.js convertit l'ordre interface -> ordre de l'API 3D à un seul endroit (fonction draw).
html = sub1("      a4: 90,\n      a5: 40,\n      a6: 0\n", "      a4: 0,\n      a5: 90,\n      a6: 40\n", html)
assert html.count("{ a1: 90, a2: 0, a3: 0, a4: 90, a5: 0, a6: 0 }") == 2
html = html.replace("{ a1: 90, a2: 0, a3: 0, a4: 90, a5: 0, a6: 0 }", "{ a1: 90, a2: 0, a3: 0, a4: 0, a5: 90, a6: 0 }")
html = sub1("{ a1: 90, a2: 45, a3: 75, a4: 90, a5: 45, a6: 0 }", "{ a1: 90, a2: 45, a3: 75, a4: 0, a5: 90, a6: 45 }", html)
html = sub1("{ a1: 90, a2: 35, a3: 60, a4: 90, a5: 35, a6: 0 }", "{ a1: 90, a2: 35, a3: 60, a4: 0, a5: 90, a6: 35 }", html)
html = sub1("{ a1: 90, a2: 15, a3: 110, a4: 90, a5: 10, a6: 0 }", "{ a1: 90, a2: 15, a3: 110, a4: 0, a5: 90, a6: 10 }", html)


if SLIDERS:
    # Version AVEC curseurs : les 3 derniers blocs de curseurs suivent le nouvel ordre (4 tangage, 5 roulis, 6 pince)
    def blk(n, key, badge_cls, title, mn, mx, df):
        return (f'<div class="servo-item" data-axis="{key}" data-default="{df}" data-max="{mx}" data-min="{mn}">\n<div class="servo-header">\n<div class="axis-label-group">\n'
                f'<span class="axis-number-badge{badge_cls}">{n}</span>\n<span class="axis-title">Axe {n} - {title}</span>\n</div>\n</div>\n<div class="slider-row">\n'
                f'<button class="step-btn" data-step="-5" type="button">-</button>\n<input class="servo-range" max="{mx}" min="{mn}" placeholder="{df}" type="range" value="{df}">\n'
                f'<button class="step-btn" data-step="5" type="button">+</button>\n<input class="servo-number" max="{mx}" min="{mn}" type="number" value="{df}">\n</div>\n</div>\n')
    i0 = html.index('<div class="servo-item" data-axis="a4"'); i1 = html.index('</div>\n</div>\n</div>\n</div>\n</main>')
    new = (blk(4, 'a4', '', 'Poignet (Flexion / Tangage)', -45, 45, 0) + '<!-- AXE 5 -->\n' +
           blk(5, 'a5', '', 'Poignet (Prono-supination / Roulis)', 0, 180, 90) + '<!-- AXE 6 -->\n' +
           blk(6, 'a6', ' gripper', 'Pince (Préhenseur &amp; Mâchoires)', 0, 82, 40))
    html = html[:i0] + new + html[i1:]

# 2c) Couleur du bras : orange vif tirant vers le rouge (matériau orangeMat uniquement) — les deux versions
html = sub1("        color: 0xd97706,\n", "        color: 0xdc2000,\n", html)
if not SLIDERS:
  # 2b') Cadrage de la caméra : le bras droit (pose de référence) dépassait en haut de la zone 3D maintenant que les curseurs sont retirés
  html = html.replace("radius: 7.2", "radius: 11.0").replace("camera.lookAt(0, 1.6, 0);", "camera.lookAt(0, 2.2, 0);").replace("Math.min(12.0, spherical.radius", "Math.min(16.0, spherical.radius")

  # 2d) Plus de curseurs : on supprime la colonne de commandes ; on pilote directement dans la zone 3D (touch3d.js).
  a = html.index('<!-- COLONNE DROITE'); b = html.index('</div>\n</main>')
  html = html[:a] + html[b:]
  assert 'servo-item' not in html.split('<script>')[0].split('<body')[1]

  # 2e) Exposition (ajout seul) des objets de la scène pour le picking : la géométrie et les articulations ne sont PAS modifiées.
  hook = """      window.RoboTwin3D = {
          scene: scene, camera: camera, renderer: renderer, container: container,
          groups: { baseRot: baseRotGroup, shoulderPitch: shoulderPitchGroup, elbow: elbowGroup, wristRoll: wristRollGroup,
                    wristPitch: wristPitchGroup, jawLeft: jawLeft, jawRight: jawRight },
          parts: {
            a1: [baseFlange, baseBody, baseRing, shoulderTurret],
            a2: [shoulderSphere, shoulderCapR, shoulderCapL, upperArm, humerusDetail],
            a3: [elbowJoint, elbowPin, forearm, forearmInlay],
            a4: [wristBall, palmBase, gearLeft, gearRight, statusLed],
            a5: [wristBaseCollar],
            a6L: [jawMeshLeft, padLeft],
            a6R: [jawMeshRight, padRight]
          }
        };

        function handleResize() {"""
  html = sub1("      function handleResize() {", hook, html)

  # 2f) Mise en page : une seule colonne (la scène 3D occupe l'espace libéré), HUD des angles, tactile.
  LAYOUT = """
    /* ===== Pilotage direct dans la zone 3D (plus de curseurs) ===== */
    .dashboard-grid { grid-template-columns: 100%; }
    #canvas-container { height: clamp(360px, calc(100vh - 230px), 820px); height: clamp(360px, calc(100dvh - 230px), 820px); touch-action: none; }
    .joint-hud { position: absolute; left: 8px; right: 8px; z-index: 10; display: flex; flex-direction: column; align-items: center; gap: 4px; pointer-events: none; }
    .joint-hint { font-size: 11px; color: #cbd5e1; background: rgba(2, 6, 23, 0.8); border: 1px solid var(--border-color); border-radius: 4px; padding: 2px 8px; }
    .joint-row { display: flex; flex-wrap: wrap; justify-content: center; gap: 4px; }
    .joint-chip { display: inline-flex; align-items: center; gap: 4px; padding: 3px 7px; border-radius: 4px; background: rgba(2, 6, 23, 0.85);
      border: 1px solid var(--border-color); font-family: var(--font-mono); font-size: 11px; color: #e2e8f0; white-space: nowrap; }
    .joint-chip b { color: var(--cyan-accent); font-weight: 600; }
    .joint-chip .nm { color: var(--text-muted); }
    .joint-chip.active { border-color: var(--cyan-bright); box-shadow: 0 0 8px rgba(0, 240, 255, 0.45); color: #ffffff; }
    @media (max-width: 639px), (max-height: 500px) and (pointer: coarse) {
      .btn-neutral-home .preset-label { display: none; }   /* en-tête étroit : icône seule pour laisser la place à l'état et à ARRÊT */
      .main-content { padding: 6px; }
      #canvas-container { height: clamp(220px, calc(100vh - 196px), 700px); height: clamp(220px, calc(100dvh - 196px), 700px); }
      .viewer-footer { padding: 4px 8px; }
      .presets-grid { grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 5px; }
      .preset-btn { flex-direction: column; gap: 2px; padding: 5px 2px; font-size: 10px; }
      .joint-chip { padding: 2px 4px; font-size: 10px; gap: 3px; }
      .joint-chip .nm { display: none; }
      .joint-hint { font-size: 10px; }
    }
    @media (max-height: 500px) and (orientation: landscape) and (pointer: coarse) {
      #canvas-container { height: calc(100vh - 150px); min-height: 150px; }
    }
  """
  html = sub1('</style>', LAYOUT + '</style>', html)

# 3) Exposition contrôlée de l'état de la page (le design 3D et les articulations ne sont PAS modifiés)
expose = """    window.RoboTwinUI = {
      getState: function () { return Object.assign({}, armState); },
      setState: function (v) { Object.assign(armState, v); updateUIControls(); },
      setPaused: function (p) { isPaused = !!p; },
      isPaused: function () { return isPaused; }
    };
    updateUIControls();
  })();"""
html = sub1("    updateUIControls();\n  })();", expose, html)
html = sub1('<span id="conn-label" style="color: #cbd5e1; font-weight: 500;" class="">Arrêt actif</span>', '<span id="conn-label" style="color: #cbd5e1; font-weight: 500;" class="">Hors ligne — simulation seule</span>', html)
html = sub1('<span class="pulse-led rose" id="conn-led"></span>', '<span class="pulse-led amber" id="conn-led"></span>', html)

# 4) Lien temps réel
link = open(HERE / 'link.js', encoding='utf-8').read()
touch = open(HERE / 'touch3d.js', encoding='utf-8').read() if not SLIDERS else "window.RoboTwinTouch = { ready: function () { return true; }, limits: [[0,180],[0,90],[0,140],[-45,45],[0,180],[0,82]] };"
html = sub1('</body>', '<script>\n' + link + '\n</script>\n<script>\n' + touch + '\n</script>\n</body>', html)
css = ''
ext = re.findall(r'(?:src|href)="(https?://[^"]+)"', html)
assert not ext, ext
assert 'googleapis' not in html and 'cdnjs' not in html

# WebPage.h (un seul module contenant TOUT le contenu de la page)
DELIM = 'RTWIN'
assert (')' + DELIM + '"') not in html
CH = 12000   # GCC accepte de longs littéraux ; on découpe tout de même pour rester sous les limites des outils
parts = [html[i:i + CH] for i in range(0, len(html), CH)]
body = '\n'.join('R"%s(%s)%s"' % (DELIM, p, DELIM) for p in parts)
open(os.path.join(FW, 'WebPage.h'), 'w', encoding='utf-8').write(
 '// WebPage.h — GÉNÉRÉ par tools/build_web.py : TOUT le contenu de la page web (HTML + CSS + JS).\n'
 '// Ne pas éditer à la main : modifiez la page source puis relancez le script.\n#pragma once\n#include <Arduino.h>\n'
 'static const char kWebPage[] PROGMEM =\n' + body + ';\nstatic const size_t kWebPageLen = sizeof(kWebPage) - 1;\n\n'
 '// Ressources binaires (three.js gzip, polices) : définies dans WebPage.cpp\n'
 'struct WebAsset { const char* path; const char* mime; const uint8_t* data; size_t len; bool gz; };\n'
 'extern const WebAsset kWebAssets[];\nextern const size_t kWebAssetCount;\n')

# WebPage.cpp : three.js (gzip) + polices woff2
assets = [('/three.min.js', 'application/javascript', gzip.compress((APP / 'node_modules/three/build/three.min.js').read_bytes(), 9), True)]
for n, s, w in fonts:
    d = (APP / f'node_modules/@fontsource-variable/{s}/files/{s}-latin-wght-normal.woff2').read_bytes()
    assets.append((f'/f/{s}.woff2', 'font/woff2', d, False))
def arr(b): return ','.join(str(x) for x in b)
cpp = '// WebPage.cpp — GÉNÉRÉ par tools/build_web.py (three.js r128 gzip + polices woff2).\n#include "WebPage.h"\n'
for i, (p, m, d, g) in enumerate(assets):
    cpp += 'static const uint8_t a%d[] PROGMEM = {%s};\n' % (i, arr(d))
cpp += 'const WebAsset kWebAssets[] = {\n' + ''.join('  {"%s","%s",a%d,%d,%s},\n' % (p, m, i, len(d), 'true' if g else 'false') for i, (p, m, d, g) in enumerate(assets)) + '};\n'
cpp += 'const size_t kWebAssetCount = %d;\n' % len(assets)
open(os.path.join(FW, 'WebPage.cpp'), 'w').write(cpp)
print('page: %d o' % len(html.encode()))
for p, m, d, g in assets: print('asset', p, len(d), 'o')
print('total flash ~ %d Ko' % ((len(html.encode()) + sum(len(a[2]) for a in assets)) // 1024))

# RoboTwin — firmware ESP32 (jumeau numérique du bras 6 axes)

Le ESP32 est **la box Wi-Fi** (mode Access Point), **héberge votre page** et **pilote les 6 servos** via un PCA9685.
Vous vous connectez au Wi-Fi `RoboTwin-ARM`, vous ouvrez `http://192.168.4.1`, et la page pilote le bras réel.

## ⚠️ État de vérification (à lire d'abord)
| Vérifié ici (PC) | **Non vérifié** |
|---|---|
| Logique pure (mouvement, protocole, sécurité) : `tests/run.sh` → 93 vérifications | **Le firmware n'a JAMAIS été compilé pour ESP32 ni exécuté sur une carte** (la chaîne de compilation ESP32 était inaccessible dans mon environnement) |
| Syntaxe C++ des modules Arduino contre des en-têtes factices (`tests/stubs`) — détecte les fautes de syntaxe/types, **pas** les différences d'API réelles | Wi-Fi AP, WebSocket, I²C, PCA9685, tâches FreeRTOS sur le vrai matériel |
| Page générée + vrais modules C++ derrière un WebSocket, pilotés par Chromium : `tests/e2e.py` (43/43 : glisser chaque pièce, sens de rotation, orbite caméra, tactile smartphone émulé, refus, ARRÊT) | Latence réelle (mes 44 ms mesurées sont celles d'un Chromium sans GPU en boucle locale, **pas** celles de l'ESP32) |
| | Étalonnage mécanique, couples/charges, courants (aucune donnée fournie) |

Attendez-vous donc à devoir corriger un détail de compilation à la première tentative. Procédez par étapes (section « Mise en service »).

## Matériel (votre liste) et câblage
ESP32 DevKit · PCA9685 · 4× MG996R (canaux 0-3) · 2× MG90 (canaux 4-5) · alim 6 V / 12 A · USB 5 V pour l'ESP32 · condensateurs 1000–2200 µF (sur V+ du PCA9685, au plus près) et 100 nF · bouton d'arrêt d'urgence.

| Signal | ESP32 | Remarque |
|---|---|---|
| SDA / SCL | GPIO 21 / 22 | PCA9685 alimenté VCC = 3,3 V (logique) |
| OE du PCA9685 | GPIO 4 | **ajoutez une résistance 10 kΩ OE → 3,3 V** : sorties coupées pendant le démarrage de l'ESP32 |
| GND | commun ESP32 / PCA9685 / alim 6 V | indispensable |
| V+ du PCA9685 | 6 V alim servos | jamais depuis le 5 V USB |

Le « régulateur 3,3 V » de votre liste n'est pas nécessaire si vous utilisez le 3,3 V de la DevKit pour le VCC du PCA9685 ; sinon branchez-le à cet endroit.
Les 12 A annoncés doivent être comparés au courant de blocage réel des 6 servos (MG996R ≈ 2,5 A chacun au blocage) : **non vérifié**.

### Arrêt : uniquement le bouton ARRÊT de la page
Il n'y a **plus de bouton physique**. Le bouton **ARRÊT** (en haut à droite de la page) freine le bras de façon contrôlée (≈ 0,3 s) puis le maintient en position ; toute consigne est refusée jusqu'à **REPRISE**. Ce n'est **pas** un arrêt d'urgence certifié : il dépend du Wi-Fi, de la page et du firmware, et **ne coupe pas l'alimentation 6 V** (servos sous tension, couple maintenu). Si le Wi-Fi tombe ou que la page se ferme, le firmware freine tout seul au bout de 1,5 s. Si le ESP32 lui-même se bloque, rien ne coupe les servos. Un interrupteur sur l'alimentation 6 V reste la seule protection indépendante du logiciel.

## Installation (Arduino IDE)
1. Gestionnaire de cartes : **esp32 by Espressif** (testé en intention avec les versions 2.x/3.x).
2. Gestionnaire de bibliothèques : **WebSockets** (Markus Sattler). Aucune autre bibliothèque.
3. Dossier `RoboTwin_ESP32/` ouvert dans l'IDE (le nom du dossier = nom du `.ino`). Carte : *ESP32 Dev Module*.
4. **Outils → Partition Scheme → « Huge APP (3MB No OTA) »** (ou « Minimal SPIFFS »). La page + three.js + polices occupent ~300 Ko ; le schéma par défaut (1,3 Mo) risque d'être trop juste.
5. **Changez le mot de passe** `kApPassword` dans `Config.h` (8 caractères minimum, sinon le firmware refuse de démarrer le Wi-Fi).

## Structure : 5 modules + le sketch
`RoboTwin_ESP32.ino` (sketch principal, ~10 lignes) et :
1. **`Config.h`** — câblage, réseau, table des axes à étalonner (aucune logique).
2. **`Cerveau.h/.cpp`** — logique pure : protocole, mouvement (vitesse/accélération, validation), sécurité. Sans Arduino : testée sur PC.
3. **`Robot.h/.cpp`** — PCA9685 (I²C), tâche FreeRTOS de commande 100 Hz, assemblage et LED d'état.
4. **`Reseau.h/.cpp`** — point d'accès Wi-Fi + portail captif, serveur HTTP, WebSocket temps réel.
5. **`WebPage.h/.cpp`** — **tout le contenu de la page** (`WebPage.h`) ; `WebPage.cpp` ne contient que three.js (gzip) et les polices en binaire.
Temps réel : tâche de commande épinglée au cœur 1 (`vTaskDelayUntil`, 10 ms), réseau au cœur 0, états/horodatages par `millis()`/`micros()`, aucun `delay()`. Consigne « dernier gagne » (pas de file qui s'allonge), télémétrie poussée à 25 Hz, pas de polling HTTP.

## Mise en service (dans cet ordre)
1. **Sans servos ni alim 6 V** : téléversez, ouvrez le moniteur série (115200), connectez-vous au Wi-Fi, ouvrez `http://192.168.4.1`. Le libellé doit indiquer « Connecté — servos désarmés » (et « PCA9685 non détecté » si I²C absent).
2. Branchez le PCA9685 (sans alim servos) : le libellé doit passer à « servos désarmés » avec PCA détecté.
3. **Étalonnage [À ÉTALONNER] dans `Config.h`**, un servo à la fois, bras démonté de sa charge : `servoOffset`, `servoSign`, `pulseMinUs/MaxUs`, `vmax/amax`. Les valeurs fournies sont des hypothèses (centre = 90°, 500–2500 µs), **pas des mesures**. Le firmware refuse de démarrer si les butées sortent de 0–180° servo.
4. Alim 6 V ; armez, puis testez d'abord le bouton ARRÊT (libellé « ARRÊT actif — bras figé », bouton REPRISE).
5. « ARMER » → confirmation → le bras rejoint la position affichée.

## Comportements de sécurité (implémentés)
- Démarrage **désarmé**, sorties coupées. Réarmement **jamais automatique** (après ARRÊT, perte de lien…).
- Consigne hors limites / NaN / trame malformée : **refusée avec un message** (jamais saturée en silence).
- Perte de lien > 1,5 s (la page envoie un PING toutes les 500 ms) : freinage contrôlé puis maintien, drapeau affiché ; le bras ne repart pas seul.
- Aucun capteur de position : **la « position » renvoyée est la position commandée**, pas une mesure. Au premier ARM après un démarrage, le bras rejoint la position affichée depuis sa position réelle inconnue (risque de saut) : dégagez la zone.
- Pas de contrôle de collision CAD dans cette page : seules les limites d'axes sont appliquées.

## Ordre des moteurs (numéro du moteur = canal PCA9685 + 1)
| Moteur | Rôle | Canal PCA9685 | Plage de la page |
|---|---|---|---|
| 1 | Base pivotante | 0 | 0–180° |
| 2 | Épaule | 1 | 0–90° |
| 3 | Coude | 2 | 0–140° |
| 4 | **Poignet tangage** (flexion) — ex-moteur 6 | 3 | −45 à 45° |
| 5 | **Poignet roulis** (prono-supination) — ex-moteur 4 | 4 | 0–180° |
| 6 | **Pince** — ex-moteur 5 | 5 | 0–82° |

Le même ordre est utilisé par la page, le protocole et `Config.h`. **Rebranchez les servos en conséquence** : tangage sur le canal 3, roulis sur le canal 4, pince sur le canal 5. Les butées d'impulsion de `Config.h` suivent le canal (500–2500 µs sur les canaux 0-3, 500–2400 µs sur les canaux 4-5) : adaptez-les si le type de servo branché sur un canal est différent. **[À ÉTALONNER]** comme le reste.

## Servo 2 (épaule) monté à l'envers — inversion matérielle
`Config.h`, axe 2 : `offs=90, sign=-1` → angle servo = 90 − angle d'interface. À la mise sous tension le servo est à **90°** (repos = interface 0°) ; il parcourt **90° → 0°** quand l'interface va de 0 à 90°, et revient à 90°. La page, le protocole et les limites 0–90° ne changent pas ; les autres axes non plus. **À vérifier sur le robot** : si le sens est bon mais le repos décalé, ajustez `offs`. Retour arrière : `offs=0, sign=+1`.

## Deux versions de la page
- `sans_curseurs/` : pilotage direct dans la zone 3D (ci-dessous).
- `avec_curseurs/` : design d'origine avec ses 6 curseurs (nouvel ordre des moteurs, bras orange-rouge, synchrone avec le bras). La mise en page « curseurs verticaux sur smartphone » de la version précédente **n'est pas reprise**. Générée avec `python3 tools/build_web.py page.html RoboTwin_ESP32 --sliders`.
Le firmware (tous les `.cpp`/`Config.h`) est identique dans les deux ; seuls `WebPage.h` et `WebPage.cpp` diffèrent.

## Modifications faites à votre page (la scène 3D et les articulations ne sont pas touchées)
Générées par `tools/build_web.py` à partir de `e4d46558-code.html` ; votre fichier source reste intact.
1. **Hors ligne.** Google Fonts, le CDN three.js et Material Symbols sont remplacés par des fichiers servis par l'ESP32 (mêmes polices, même three.js r128) et des icônes SVG.
2. **Nouvel ordre des moteurs** (tableau ci-dessus) : pastilles, préréglages et état de la page. L'API 3D du design reste `setAngles(base, épaule, coude, roulis, pince, tangage)` ; `link.js` convertit l'ordre de l'interface vers cet ordre à un seul endroit (fonction `draw`).
3. **Plus de curseurs : pilotage direct dans la zone 3D** (`tools/touch3d.js`). On touche une partie du bras et on la fait pivoter (souris ou doigt) : base/tourelle → axe 1 ; humérus/épaule → axe 2 ; avant-bras/coude → axe 3 ; boule et paume du poignet → axe 4 (tangage) ; collier du poignet → axe 5 (roulis) ; mâchoires → axe 6 (pince : tirer vers l'extérieur ouvre). Un anneau cyan montre l'axe de l'articulation saisie ; une ligne de pastilles « 1 Base 90° … 6 Pince 0° » remplace les curseurs. Glisser sur le fond fait toujours tourner la caméra ; la molette zoome (ordinateur). Smartphone : la zone 3D occupe la hauteur de l'écran (tolérance de 34 px autour d'une pièce pour les petits doigts). Le cadrage de la caméra a été éloigné pour que le bras droit entier reste visible.
   - **Principe** : l'angle est déduit du mouvement du doigt projeté sur la tangente à l'écran du mouvement de l'articulation (pivot + axe en repère monde, vrais objets Three.js). C'est un pilotage **articulaire** (pas de cinématique inverse) : on commande directement l'angle de l'articulation saisie, borné aux limites de `Config.h`. Vu exactement de face, une articulation de tangage bouge dans l'axe de la caméra : un repli vertical est alors utilisé (tournez la vue pour plus de précision).
   - Désarmé : un glissement n'envoie rien et un message demande d'armer. Armé : trames `S` limitées à 50 Hz, la dernière valeur gagne ; l'ESP32 valide et refuse tout hors limites.
   - **Non implémenté** : glisser le bout de la pince en X/Y/Z (cinématique inverse), pincer pour zoomer. Les X/Y/Z affichés viennent de la formule du design (165/145/70 mm), **non vérifiée** sur votre CAO.
4. **Couleur du bras** : orange vif tirant vers le rouge (`orangeMat` : `0xdc2000`, qui donne à l'écran environ #F9550A – #F96F13 avec l'éclairage de votre scène).
5. **Pastilles synchrones avec le bras** : quand vous ne touchez à rien, les pastilles affichent la position **actuelle** du bras renvoyée par l'ESP32 (25 Hz) ; pendant que vous agissez, ils montrent votre consigne.
6. **0° ≠ 90°.** Le code 3D d'origine traite 0 comme « absent » (`s1 || 90`, `s4 || 90`) ; sans le modifier, le lien lui passe 0,000001° au lieu de 0. *(Correction propre : remplacer `||` par `??` à ces deux lignes.)*
7. `window.RoboTwinUI` et `link.js` (WebSocket) ajoutés ; le bouton ARRÊT devient ARRÊT / REPRISE / ARMER selon l'état réel ; la 3D suit la position renvoyée par l'ESP32 (lissée). Hors ligne, la page fonctionne en simulation seule.

## Protocole (page ↔ ESP32, WebSocket port 81, texte)
Page→ESP32 : `S <seq> a1..a6` · `ARM` · `DISARM` · `STOP` · `RESUME` · `Q` · `PING <n>`.
ESP32→page : `H <fw> min/max×6` · `F <mode> <flags> <ack> pos×6 cible×6` · `PONG <n>` · `E <code> <axe> <msg>`.
`DISARM` n'a pas de bouton : console du navigateur `RoboTwinLink.send('DISARM')`.

## Régénérer la page / tester
`python3 tools/build_web.py <votre_page.html> RoboTwin_ESP32` (requiert Node + tailwindcss 3 + polices fontsource, voir le script) · `tests/run.sh` · `tests/e2e.py` (nécessite `node tests/mock_esp.mjs` et `/tmp/sim_esp` compilé depuis `tests/sim_esp.cpp` + `Cerveau.cpp`). Le simulateur `sim_esp` **reproduit** la coordination de la tâche de commande (`Robot.cpp`) avec les vrais modules purs ; ce n'est pas le firmware lui-même.
#   R o b o t w i n - w i t h o u t - c u r s o r  
 
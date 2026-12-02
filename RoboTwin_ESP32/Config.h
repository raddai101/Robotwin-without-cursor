// Config.h — TOUT ce qui dépend du câblage et de la mécanique est ici. Aucune logique.
// Les valeurs marquées [À ÉTALONNER] sont des hypothèses : vérifiez-les sur le bras réel AVANT d'armer les servos.
#pragma once
#include <stdint.h>


// ---- Type décrivant un axe (utilisé par Config et par le cerveau) ----
// AxisTypes.h — types purs (sans Arduino) partagés par la configuration, le moteur de mouvement et les tests PC.

constexpr int kAxisCount = 6;

struct AxisConfig {
  const char* name;       // nom affiché
  uint8_t     pcaChannel; // canal du PCA9685 (0..15)
  float       uiMin;      // limite basse autorisée (degrés, repère de l'interface web)
  float       uiMax;      // limite haute autorisée
  float       uiHome;     // position initiale au démarrage (doit être dans [uiMin, uiMax])
  float       servoOffset;// angle_servo = servoOffset + servoSign * angle_ui   (degrés, 0..180)
  int8_t      servoSign;  // +1 ou -1
  uint16_t    pulseMinUs; // impulsion pour 0°   du servo
  uint16_t    pulseMaxUs; // impulsion pour 180° du servo
  float       vmaxDegS;   // vitesse max  (limite logicielle de sécurité, deg/s, repère UI)
  float       amaxDegS2;  // accélération max (limite logicielle de sécurité, deg/s²)
};

#define FW_VERSION "1.0.0"

// ---------------- Réseau (mode Access Point) ----------------
constexpr const char* kApSsid        = "RoboTwin-ARM";
constexpr const char* kApPassword    = "robotwin2025";   // 8 caractères minimum — CHANGEZ-LE
constexpr int         kApChannel     = 1;
constexpr int         kApMaxClients  = 4;                // clients Wi-Fi simultanés
constexpr const char* kMdnsName      = "robotwin";       // http://robotwin.local (iOS/Windows/Linux ; pas Android)
constexpr bool        kCaptiveDns    = true;             // tout nom de domaine ouvre la page (évite que le téléphone coupe le Wi-Fi « sans internet »)
constexpr int         kHttpPort      = 80;
constexpr int         kWsPort        = 81;

// ---------------- Broches (ESP32 DevKit) ----------------
constexpr int kPinSda   = 21;   // I2C vers PCA9685
constexpr int kPinScl   = 22;
constexpr int kPinPcaOe = 4;    // PCA9685 OE : HIGH = sorties désactivées (actif bas)
constexpr int kPinLed   = 2;    // LED d'état (intégrée)

// ---------------- I2C / PCA9685 ----------------
constexpr uint8_t  kPcaAddress  = 0x40;
constexpr uint32_t kI2cHz       = 400000;
constexpr float    kPwmFreqHz   = 50.0f;     // servos analogiques/numériques standard

// ---------------- Temps réel ----------------
constexpr uint32_t kControlPeriodMs   = 10;    // boucle de commande 100 Hz (tâche FreeRTOS, vTaskDelayUntil)
constexpr uint32_t kTelemetryPeriodMs = 40;    // diffusion de l'état vers la page : 25 Hz
constexpr uint32_t kLinkTimeoutMs     = 1500;  // aucun message reçu => le bras se fige (freinage contrôlé)

// ---------------- Axes (ordre = a1..a6 de l'interface = numéro du moteur = canal PCA9685 + 1) ----------------
// Moteur 4 = poignet tangage (flexion), moteur 5 = poignet roulis (prono-supination), moteur 6 = PINCE.
// Canaux 0-3 : MG996R, canaux 4-5 : MG90 (liste de matériel). [À ÉTALONNER] offsets/sens/impulsions.
// Vitesses/accélérations : plafonds de sécurité choisis (le matériel n'en fournit pas), à ajuster selon la charge.
constexpr AxisConfig kAxes[kAxisCount] = {
  // name                     ch  uiMin uiMax uiHome offs sign  pMin  pMax  vmax  amax
  { "Axe 1 Base",              0,    0, 180,   90,    0,  +1,  500, 2500,   90,  300 },
  { "Axe 2 Epaule",            1,    0,  90,    0,   90,  -1,  500, 2500,   60,  200 },   // SERVO INVERSÉ : au repos (interface 0°) le servo est à 90° ; interface 0→90° => servo 90→0° (angle servo = 90 - angle interface)
  { "Axe 3 Coude",             2,    0, 140,    0,    0,  +1,  500, 2500,   60,  200 },
  { "Axe 4 Poignet (tangage)", 3,  -45,  45,    0,   90,  +1,  500, 2500,  120,  400 },
  { "Axe 5 Poignet (roulis)",  4,    0, 180,   90,    0,  +1,  500, 2400,  120,  400 },
  { "Axe 6 Pince",             5,    0,  82,    0,    0,  +1,  500, 2400,  150,  600 },
};

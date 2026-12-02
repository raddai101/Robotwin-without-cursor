// Robot — matériel (PCA9685, bouton d'arrêt) + « cerveau » temps réel (tâche FreeRTOS 100 Hz) + assemblage du firmware.
// Seule la tâche de commande touche au MotionEngine, au SafetyState et au bus I2C ; le réseau lui parle par file/boîte aux lettres.
#pragma once
#include <Arduino.h>
#include "Cerveau.h"

struct NetEvent { char code[10]; int8_t axis; char msg[48]; };   // erreur à renvoyer à la page

namespace RobotControl {
bool submit(const Command& c);                  // dépose une commande analysée (Set = « dernier gagne », les autres en file)
bool popEvent(NetEvent& e);                     // erreurs asynchrones à diffuser
Telemetry telemetry();                          // copie cohérente de l'état courant
void noteMessage(uint32_t nowMs);               // le réseau signale « message reçu » (surveillance de lien)
void setClientCount(uint8_t n);
Mode mode();
}
namespace RobotApp {
void setupAll();      // appelé par setup()
void serviceLed();    // appelé par loop() : LED d'état par millis()
}

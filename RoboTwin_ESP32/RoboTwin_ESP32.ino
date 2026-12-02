// RoboTwin_ESP32 — jumeau numérique d'un bras 6 axes : ESP32 en point d'accès, page web hébergée, commande temps réel.
// Ce fichier est volontairement minimal : toute la logique est dans les modules (*.h / *.cpp) du même dossier.
//   Config.h     câblage, réseau, axes (à étalonner)
//   Cerveau      logique pure : protocole, mouvement (vitesse/accélération), sécurité — testée sur PC
//   Robot        PCA9685 + bouton d'arrêt + tâche FreeRTOS de commande 100 Hz + assemblage
//   Reseau       point d'accès Wi-Fi, serveur HTTP, WebSocket temps réel
//   WebPage      TOUT le contenu de la page web (WebPage.h) + three.js/polices (WebPage.cpp)
#include "Robot.h"

void setup() { RobotApp::setupAll(); }

void loop() {
  RobotApp::serviceLed();    // loop() tourne sur le cœur 1 à basse priorité ; le temps réel est dans les tâches FreeRTOS
}

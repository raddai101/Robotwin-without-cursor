// Reseau — point d'accès Wi-Fi + portail captif, serveur HTTP (héberge la page) et WebSocket temps réel (port 81).
#pragma once
#include <Arduino.h>
namespace WifiAp {
bool begin();                 // false si la configuration est invalide (ex. mot de passe < 8 caractères)
void service();               // répond aux requêtes DNS (portail captif)
uint8_t stationCount();
IPAddress ip();
}
namespace WebUi {
void begin();
void service();
}
namespace RealtimeLink {      // protocole texte : voir Cerveau.h
void begin();
void service();               // à appeler très souvent (boucle réseau)
}

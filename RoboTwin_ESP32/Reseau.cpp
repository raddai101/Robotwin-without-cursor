#include "Reseau.h"
#include "Cerveau.h"
#include "Robot.h"
#include "WebPage.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WebSocketsServer.h>   // bibliothèque « WebSockets » de Markus Sattler (Arduino Library Manager)
#include <WiFi.h>
#include <string.h>

// ============ Wi-Fi AP ============
namespace {
DNSServer gDns;
const IPAddress kIp(192, 168, 4, 1), kMask(255, 255, 255, 0);
}

namespace WifiAp {
bool begin() {
  if (strlen(kApPassword) < 8 || strlen(kApPassword) > 63) {
    Serial.println("[ERREUR] kApPassword doit faire 8 a 63 caracteres (Config.h)");
    return false;                                 // on refuse un point d'accès ouvert : il commande un robot
  }
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(kIp, kIp, kMask);
  if (!WiFi.softAP(kApSsid, kApPassword, kApChannel, 0, kApMaxClients)) { Serial.println("[ERREUR] softAP"); return false; }
  WiFi.setSleep(false);                           // pas d'économie d'énergie radio : latence minimale
  if (kCaptiveDns) gDns.start(53, "*", kIp);
  if (MDNS.begin(kMdnsName)) { MDNS.addService("http", "tcp", kHttpPort); }
  Serial.printf("[AP] SSID=%s  IP=%s\n", kApSsid, WiFi.softAPIP().toString().c_str());
  return true;
}
void service() { if (kCaptiveDns) gDns.processNextRequest(); }
uint8_t stationCount() { return WiFi.softAPgetStationNum(); }
IPAddress ip() { return WiFi.softAPIP(); }
}  // namespace WifiAp

// ============ Serveur HTTP ============
namespace {
WebServer gHttp(kHttpPort);

void sendPage() {
  gHttp.sendHeader("Cache-Control", "no-store");
  gHttp.send_P(200, "text/html; charset=utf-8", kWebPage, kWebPageLen);
}
void sendAsset(size_t i) {                        // three.js (gzip) et polices : table générée dans WebAssets
  const WebAsset& a = kWebAssets[i];
  if (a.gz) gHttp.sendHeader("Content-Encoding", "gzip");
  gHttp.sendHeader("Cache-Control", "public, max-age=86400");
  gHttp.send_P(200, a.mime, (PGM_P)a.data, a.len);
}
void sendStatus() {
  const Telemetry t = RobotControl::telemetry();
  char b[160];
  snprintf(b, sizeof b, "{\"fw\":\"%s\",\"mode\":%u,\"flags\":%u,\"heap\":%u,\"uptime_ms\":%lu}", FW_VERSION, t.mode, t.flags,
           (unsigned)ESP.getFreeHeap(), (unsigned long)millis());
  gHttp.send(200, "application/json", b);
}
void redirectToRoot() {                           // portail captif : toute URL inconnue ramène à la page
  gHttp.sendHeader("Location", "http://192.168.4.1/", true);
  gHttp.send(302, "text/plain", "");
}
}  // namespace

namespace WebUi {
void begin() {
  gHttp.on("/", HTTP_GET, sendPage);
  gHttp.on("/index.html", HTTP_GET, sendPage);
  for (size_t i = 0; i < kWebAssetCount; i++) gHttp.on(kWebAssets[i].path, HTTP_GET, [i]() { sendAsset(i); });
  gHttp.on("/status", HTTP_GET, sendStatus);
  gHttp.on("/favicon.ico", HTTP_GET, []() { gHttp.send(204); });
  gHttp.onNotFound(redirectToRoot);
  gHttp.begin();
}
void service() { gHttp.handleClient(); }
}  // namespace WebUi

// ============ WebSocket temps réel ============
namespace {
WebSocketsServer gWs(kWsPort);
MotionEngine gValidator(kAxes);   // utilisé en lecture seule (validate) : sans état partagé avec la tâche de commande
uint32_t gLastTelMs = 0;
uint8_t gClientCount = 0;

void sendErr(uint8_t num, const char* code, int axis, const char* msg) {
  char b[128]; const size_t n = formatError(b, sizeof b, code, axis, msg);
  if (n) gWs.sendTXT(num, b, n);
}
void sendTel(int num /* -1 = tous */) {
  char b[200]; const size_t n = formatTelemetry(b, sizeof b, RobotControl::telemetry());
  if (!n) return;
  if (num < 0) gWs.broadcastTXT(b, n); else gWs.sendTXT((uint8_t)num, b, n);
}

void onEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  switch (type) {
    case WStype_CONNECTED: {
      gClientCount = gWs.connectedClients();
      RobotControl::setClientCount(gClientCount);
      RobotControl::noteMessage(millis());
      char b[220]; const size_t n = formatHello(b, sizeof b, FW_VERSION, kAxes);
      if (n) gWs.sendTXT(num, b, n);
      sendTel((int)num);                                   // état courant immédiat : la page s'y aligne
      break;
    }
    case WStype_DISCONNECTED:
      gClientCount = gWs.connectedClients();
      RobotControl::setClientCount(gClientCount);
      break;
    case WStype_TEXT: {
      RobotControl::noteMessage(millis());
      Command c;
      const ParseResult pr = parseCommand((const char*)payload, len, c);
      if (pr == ParseResult::Empty) break;
      if (pr != ParseResult::Ok) { sendErr(num, "PARSE", -1, "trame invalide"); break; }
      switch (c.type) {
        case CmdType::Ping: { char b[24]; const size_t n = formatPong(b, sizeof b, c.seq); if (n) gWs.sendTXT(num, b, n); break; }
        case CmdType::Query: sendTel((int)num); break;
        case CmdType::Set: {
          const int bad = gValidator.validate(c.v);        // refus immédiat et explicite, jamais de saturation silencieuse
          if (bad >= 0) { sendErr(num, "RANGE", bad, "consigne hors limites"); break; }
          if (!RobotControl::submit(c)) sendErr(num, "REFUSED", -1, "tache de commande indisponible");
          break;
        }
        default:
          if (!RobotControl::submit(c)) sendErr(num, "REFUSED", -1, "tache de commande indisponible");
      }
      break;
    }
    default: break;                                        // binaire, fragments, ping/pong : ignorés
  }
}
}  // namespace

namespace RealtimeLink {
void begin() {
  gWs.begin();
  gWs.onEvent(onEvent);
  gWs.enableHeartbeat(10000, 3000, 2);                     // détecte un client disparu (téléphone éteint) en ~16 s
}
void service() {
  gWs.loop();
  NetEvent e;
  while (RobotControl::popEvent(e)) {                      // erreurs venant de la tâche de commande -> tous les clients
    char b[128]; const size_t n = formatError(b, sizeof b, e.code, e.axis, e.msg);
    if (n) gWs.broadcastTXT(b, n);
  }
  const uint32_t now = millis();
  if (gClientCount > 0 && now - gLastTelMs >= kTelemetryPeriodMs) { gLastTelMs = now; sendTel(-1); }
}
}  // namespace RealtimeLink

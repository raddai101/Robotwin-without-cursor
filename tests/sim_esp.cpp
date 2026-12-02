// sim_esp — simulateur PC du ESP32 : fait tourner LES VRAIS modules Protocol/MotionEngine/SafetyState avec la même logique
// de coordination que RobotControl.cpp (reproduite ici, car FreeRTOS/Wire ne tournent pas sur PC). Entrée : trames (une par ligne,
// préfixe '@<ms>' non utilisé) ; sortie : trames à diffuser. Lignes spéciales : #HELLO, #BYE.
#include "../RoboTwin_ESP32/Config.h"
#include "../RoboTwin_ESP32/Cerveau.h"
#include <chrono>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
using Clk = std::chrono::steady_clock;
static uint32_t nowMs() { static auto t0 = Clk::now(); return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(Clk::now() - t0).count(); }
MotionEngine mot(kAxes); SafetyState saf; bool pca = true, outs = false, haveSet = false; Command pend; uint32_t ack = 0, lastMsg = 0; bool client = false;
static void out(const char* s, size_t n) { fwrite(s, 1, n, stdout); fputc('\n', stdout); fflush(stdout); }
static void err(const char* c, int a, const char* m) { char b[128]; size_t n = formatError(b, sizeof b, c, a, m); if (n) out(b, n); }
static void tel() { Telemetry t{}; t.mode = saf.mode(); t.flags = (mot.moving() ? FLAG_MOVING : 0) | (saf.linkLost() ? FLAG_LINK_LOST : 0) | (pca ? FLAG_PCA_READY : 0); t.ackSeq = ack; memcpy(t.pos, mot.pos(), sizeof t.pos); memcpy(t.tgt, mot.target(), sizeof t.tgt); char b[200]; size_t n = formatTelemetry(b, sizeof b, t); if (n) out(b, n); }
static void apply(Action a) { switch (a) { case Action::EnableOutputs: outs = true; break; case Action::DisableOutputs: outs = false; mot.freezeNow(); break; case Action::BrakeNow: mot.brake(); break; case Action::HoldHere: mot.freezeNow(); break; default: break; } }
static void handle(const char* line, size_t len) {
  if (!strncmp(line, "#HELLO", 6)) { client = true; lastMsg = nowMs(); char b[220]; size_t n = formatHello(b, sizeof b, FW_VERSION, kAxes); out(b, n); tel(); return; }
  if (!strncmp(line, "#BYE", 4)) { client = false; return; }
  lastMsg = nowMs(); Command c; ParseResult pr = parseCommand(line, len, c);
  if (pr == ParseResult::Empty) return; if (pr != ParseResult::Ok) { err("PARSE", -1, "trame invalide"); return; }
  Action act = Action::None; const char* why = nullptr;
  switch (c.type) {
    case CmdType::Ping: { char b[24]; out(b, formatPong(b, sizeof b, c.seq)); break; }
    case CmdType::Query: tel(); break;
    case CmdType::Set: { int bad = mot.validate(c.v); if (bad >= 0) { err("RANGE", bad, "consigne hors limites"); break; } pend = c; haveSet = true; break; }
    case CmdType::Arm: if (saf.arm(pca, &why, &act)) apply(act); else err("REFUSED", -1, why); break;
    case CmdType::Disarm: if (saf.disarm(&act)) apply(act); break;
    case CmdType::Stop: if (saf.stop(&why, &act)) apply(act); else err("NOTARMED", -1, "arret logiciel refuse"); break;
    case CmdType::Resume: if (saf.resume(&why, &act)) apply(act); else err("REFUSED", -1, why); break;
    default: break;
  }
}
int main() {
  mot.resetToHome(); uint32_t lastCtl = nowMs(), lastTel = lastCtl; char buf[512]; size_t bl = 0;
  for (;;) {
    struct pollfd p = {0, POLLIN, 0}; if (poll(&p, 1, 2) > 0 && (p.revents & POLLIN)) { ssize_t r = read(0, buf + bl, sizeof buf - bl - 1); if (r <= 0) return 0; bl += r;
      char* nl; while ((nl = (char*)memchr(buf, '\n', bl))) { size_t L = nl - buf; handle(buf, L); memmove(buf, nl + 1, bl - L - 1); bl -= L + 1; } }
    uint32_t n = nowMs();
    if (n - lastCtl >= kControlPeriodMs) { float dt = (n - lastCtl) * 1e-3f; lastCtl = n;
      uint32_t since = client ? n - lastMsg : UINT32_MAX; if (since < kLinkTimeoutMs) saf.noteClientMessage();
      apply(saf.tick(pca, since, kLinkTimeoutMs));
      if (haveSet) { haveSet = false; if (saf.mode() == MODE_SOFT_STOP) err("STOPPED", -1, "arret logiciel actif"); else if (!saf.acceptsMotion()) err("NOTARMED", -1, "servos non armes"); else if (mot.setTargets(pend.v) >= 0) err("RANGE", -1, "hors limites"); else ack = pend.seq; }
      mot.update(dt); }
    if (client && n - lastTel >= kTelemetryPeriodMs) { lastTel = n; tel(); }
  }
}

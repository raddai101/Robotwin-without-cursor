// Tests PC (g++) des modules purs : MotionEngine, Protocol, SafetyState. Build : tests/run.sh
#include "../RoboTwin_ESP32/Config.h"
#include "../RoboTwin_ESP32/Cerveau.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <limits>
static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("  ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
#define TEST(n) printf("- %s\n", n);

int main() {
  MotionEngine m(kAxes);
  TEST("configuration valide");
  const char* why = nullptr; CHECK(m.checkConfig(&why)); printf("    (%s)\n", why);

  TEST("validation : hors limites, NaN, inf refusés — jamais saturés");
  float ok[6] = {90, 0, 0, 0, 90, 0}; CHECK(m.validate(ok) == -1);
  float bad[6] = {90, 91, 0, 0, 90, 0}; CHECK(m.validate(bad) == 1);
  float bad2[6] = {90, 0, 141, 0, 90, 0}; CHECK(m.validate(bad2) == 2);
  float bad3[6] = {90, 0, 0, 0, 90, 83}; CHECK(m.validate(bad3) == 5);   // pince (axe 6) : 0..82
  // Axe 2 (épaule) : servo inversé => angle servo = 90 - angle interface (repos 90°, course 90°→0°) ; les autres axes ne sont pas inversés
  CHECK(m.servoDeg(1, 0) == 90.0f); CHECK(m.servoDeg(1, 90) == 0.0f); CHECK(m.servoDeg(1, 45) == 45.0f);
  CHECK(m.pulseUs(1, 0) > m.pulseUs(1, 90));
  CHECK(m.servoDeg(2, 0) == 0.0f && m.servoDeg(2, 70) == 70.0f && m.servoDeg(0, 90) == 90.0f);
  float nanv[6] = {90, 0, 0, 0, 90, 0}; nanv[3] = std::numeric_limits<float>::quiet_NaN(); CHECK(m.validate(nanv) == 3);
  nanv[3] = INFINITY; CHECK(m.validate(nanv) == 3);
  float before[6]; memcpy(before, m.target(), sizeof before);
  CHECK(m.setTargets(bad) == 1); CHECK(memcmp(before, m.target(), sizeof before) == 0);   // cibles inchangées

  TEST("mouvement : limites de vitesse et d'accélération respectées, aucun saut, arrivée sans dépassement");
  m.resetToHome();
  float tgt[6] = {10, 80, 130, 40, 170, 60}; CHECK(m.setTargets(tgt) == -1);
  float prevPos[6], prevVel[6] = {0}; memcpy(prevPos, m.pos(), sizeof prevPos);
  const float dt = 0.01f; float maxOver[6] = {0}; bool vOk = true, aOk = true, jumpOk = true; int steps = 0;
  while (m.update(dt) && steps < 100000) {
    for (int i = 0; i < 6; i++) {
      const float v = m.vel()[i];
      if (fabsf(v) > kAxes[i].vmaxDegS * 1.0001f) vOk = false;
      if (fabsf(v - prevVel[i]) / dt > kAxes[i].amaxDegS2 * 1.001f) aOk = false;
      if (fabsf(m.pos()[i] - prevPos[i]) > kAxes[i].vmaxDegS * dt * 1.001f) jumpOk = false;
      const float over = (tgt[i] > before[i]) ? m.pos()[i] - tgt[i] : tgt[i] - m.pos()[i];
      if (over > maxOver[i]) maxOver[i] = over;
      prevVel[i] = v; prevPos[i] = m.pos()[i];
    }
    steps++;
  }
  CHECK(vOk); CHECK(aOk); CHECK(jumpOk); CHECK(steps < 100000);
  for (int i = 0; i < 6; i++) { CHECK(fabsf(m.pos()[i] - tgt[i]) < 1e-3f); CHECK(maxOver[i] < 0.05f); }
  printf("    (%d pas de 10 ms = %.2f s)\n", steps, steps * dt);

  TEST("mouvement : positions toujours dans les limites, y compris avec cibles aux bornes");
  m.resetToHome(); float lo[6], hi[6]; for (int i = 0; i < 6; i++) { lo[i] = kAxes[i].uiMin; hi[i] = kAxes[i].uiMax; }
  bool inRange = true;
  for (int rep = 0; rep < 4; rep++) { m.setTargets(rep % 2 ? lo : hi); for (int s = 0; s < 3000; s++) { m.update(dt); for (int i = 0; i < 6; i++) if (m.pos()[i] < lo[i] - 1e-4f || m.pos()[i] > hi[i] + 1e-4f) inRange = false; } }
  CHECK(inRange);

  TEST("retargeting en mouvement : continuité de vitesse (pas de changement brutal)");
  m.resetToHome(); float t1[6] = {170, 0, 0, 0, 90, 0}; m.setTargets(t1);
  for (int s = 0; s < 60; s++) m.update(dt);
  float vb = m.vel()[0]; float t2[6] = {5, 0, 0, 0, 90, 0}; m.setTargets(t2); m.update(dt);
  CHECK(fabsf(m.vel()[0] - vb) <= kAxes[0].amaxDegS2 * dt * 1.001f);

  TEST("freinage contrôlé (brake) : s'arrête à la distance prévue, sans arrêt instantané");
  m.resetToHome(); m.setTargets(t1); for (int s = 0; s < 40; s++) m.update(dt);
  const float p0 = m.pos()[0], v0 = m.vel()[0]; m.brake();
  const float expect = p0 + v0 * v0 / (2 * kAxes[0].amaxDegS2); int k = 0; while (m.update(dt) && k++ < 5000) {}
  CHECK(fabsf(m.pos()[0] - expect) < 0.2f); CHECK(m.pos()[0] < t1[0]); CHECK(fabsf(m.vel()[0]) < 1e-3f);
  m.resetToHome(); m.setTargets(t1); for (int s = 0; s < 50; s++) m.update(dt); m.freezeNow();
  CHECK(m.vel()[0] == 0 && m.target()[0] == m.pos()[0]);

  TEST("conversion angle UI -> impulsion (MG996R/MG90)");
  CHECK(fabsf(m.pulseUs(0, 0) - 500) < 1e-3f); CHECK(fabsf(m.pulseUs(0, 180) - 2500) < 1e-3f); CHECK(fabsf(m.pulseUs(0, 90) - 1500) < 1e-3f);
  CHECK(fabsf(m.pulseUs(3, 0) - 1500) < 1e-2f);                          // axe 4 (tangage) : 0° UI = 90° servo, MG996R 500-2500
  CHECK(fabsf(m.pulseUs(3, -45) - 1000) < 1e-2f);
  CHECK(fabsf(m.pulseUs(4, 90) - 1450) < 1e-2f);                         // axe 5 (roulis), MG90 500-2400
  CHECK(fabsf(m.pulseUs(5, 82) - (500 + 1900 * (82.0f / 180.0f))) < 1e-2f);   // axe 6 (pince)
  TEST("ordre des moteurs : 4 tangage, 5 roulis, 6 pince ; moteur N = canal N-1");
  CHECK(strstr(kAxes[3].name, "tangage") && strstr(kAxes[4].name, "roulis") && strstr(kAxes[5].name, "Pince"));
  for (int i = 0; i < 6; i++) CHECK(kAxes[i].pcaChannel == i);

  TEST("configuration invalide détectée");
  AxisConfig badCfg[6]; memcpy(badCfg, kAxes, sizeof badCfg); badCfg[2].uiMax = 400; MotionEngine mb(badCfg); CHECK(!mb.checkConfig(&why));
  memcpy(badCfg, kAxes, sizeof badCfg); badCfg[1].pcaChannel = 0; MotionEngine mc(badCfg); CHECK(!mc.checkConfig(&why));

  TEST("protocole : analyse des trames valides");
  Command c;
  CHECK(parseCommand("S 12 90 0 0 90 0 0", 18, c) == ParseResult::Ok && c.type == CmdType::Set && c.seq == 12 && c.v[0] == 90);
  const char* ln2 = "S 7 12.5 -0 33.25 179.9 1e1 -45\r\n"; CHECK(parseCommand(ln2, strlen(ln2), c) == ParseResult::Ok && fabsf(c.v[2] - 33.25f) < 1e-4f && c.v[4] == 10 && c.v[5] == -45);
  CHECK(parseCommand("ARM", 3, c) == ParseResult::Ok && c.type == CmdType::Arm);
  CHECK(parseCommand("STOP\n", 5, c) == ParseResult::Ok && c.type == CmdType::Stop);
  CHECK(parseCommand("PING 4242", 9, c) == ParseResult::Ok && c.type == CmdType::Ping && c.seq == 4242);
  TEST("protocole : trames invalides rejetées");
  CHECK(parseCommand("", 0, c) == ParseResult::Empty); CHECK(parseCommand("  \r\n", 4, c) == ParseResult::Empty);
  CHECK(parseCommand("S 1 90 0 0 90 0", 15, c) == ParseResult::BadArgs);          // 5 valeurs
  CHECK(parseCommand("S 1 90 0 0 90 0 0 5", 19, c) == ParseResult::BadArgs);        // 7 valeurs
  CHECK(parseCommand("S 1 90 0 0 90 0 abc", 19, c) == ParseResult::BadArgs);
  CHECK(parseCommand("S 1 90 0 0 90 0 12x", 19, c) == ParseResult::BadArgs);
  CHECK(parseCommand("S 1 90 0 0 90 0 nan", 19, c) != ParseResult::Ok);
  CHECK(parseCommand("S 1 90 0 0 90 0 inf", 19, c) != ParseResult::Ok);
  CHECK(parseCommand("S x 90 0 0 90 0 0", 17, c) == ParseResult::BadArgs);
  CHECK(parseCommand("S -1 90 0 0 90 0 0", 18, c) == ParseResult::BadArgs);
  CHECK(parseCommand("ARM now", 7, c) == ParseResult::BadArgs); CHECK(parseCommand("FOO", 3, c) == ParseResult::Unknown); CHECK(parseCommand("arm", 3, c) == ParseResult::Unknown);
  char longb[400]; memset(longb, 'A', sizeof longb); CHECK(parseCommand(longb, sizeof longb, c) == ParseResult::TooLong);
  TEST("protocole : formats sortants");
  char buf[256]; Telemetry t; t.mode = MODE_ARMED; t.flags = FLAG_MOVING | FLAG_PCA_READY; t.ackSeq = 99; for (int i = 0; i < 6; i++) { t.pos[i] = 10.04f * i; t.tgt[i] = 20.0f + i; }
  size_t n = formatTelemetry(buf, sizeof buf, t); CHECK(n > 0 && strncmp(buf, "F 1 9 99 0.0 10.0 20.1", 22) == 0); printf("    %s\n", buf);
  CHECK(formatTelemetry(buf, 20, t) == 0);
  n = formatHello(buf, sizeof buf, FW_VERSION, kAxes); CHECK(n > 0); printf("    %s\n", buf);
  CHECK(formatPong(buf, sizeof buf, 7) == 6 && strcmp(buf, "PONG 7") == 0);
  n = formatError(buf, sizeof buf, "RANGE", 2, "hors limites"); CHECK(n > 0 && strcmp(buf, "E RANGE 2 hors limites") == 0);

  TEST("sécurité : démarrage désarmé ; armer ; ARRÊT (virtuel) ; reprise ; désarmer");
  SafetyState s; Action a = Action::None; const char* w = nullptr;
  CHECK(s.mode() == MODE_DISARMED && !s.outputsEnabled() && !s.acceptsMotion());
  CHECK(!s.stop(&w, &a) && !strcmp(w, "NOTARMED"));
  CHECK(!s.arm(false, &w, &a));                         // PCA non prêt
  CHECK(s.arm(true, &w, &a) && a == Action::EnableOutputs && s.mode() == MODE_ARMED && s.acceptsMotion());
  CHECK(s.stop(&w, &a) && a == Action::BrakeNow && s.mode() == MODE_SOFT_STOP && s.outputsEnabled() && !s.acceptsMotion());
  CHECK(s.resume(&w, &a) && s.mode() == MODE_ARMED);
  CHECK(s.stop(&w, &a)); CHECK(s.disarm(&a) && a == Action::DisableOutputs && s.mode() == MODE_DISARMED && !s.outputsEnabled());
  CHECK(!s.resume(&w, &a));                              // reprise impossible hors arrêt
  TEST("sécurité : l'arrêt ne se réarme jamais seul (aucune transition automatique vers ARMED)");
  SafetyState sx; sx.arm(true, &w, &a); sx.stop(&w, &a);
  for (int i = 0; i < 1000; i++) sx.tick(true, 0, 1500);
  CHECK(sx.mode() == MODE_SOFT_STOP);
  TEST("sécurité : perte de lien => freinage une seule fois, flag, pas de désarmement");
  SafetyState s2; s2.arm(true, &w, &a);
  CHECK(s2.tick(true, 100, 1500) == Action::None && !s2.linkLost());
  CHECK(s2.tick(true, 1600, 1500) == Action::BrakeNow && s2.linkLost() && s2.mode() == MODE_ARMED);
  CHECK(s2.tick(true, 5000, 1500) == Action::None);       // pas de répétition
  s2.noteClientMessage(); CHECK(!s2.linkLost());
  TEST("sécurité : sans client (UINT32_MAX) en armé => freinage ; désarmé => rien");
  SafetyState s3; CHECK(s3.tick(true, UINT32_MAX, 1500) == Action::None);
  s3.arm(true, &w, &a); CHECK(s3.tick(true, UINT32_MAX, 1500) == Action::BrakeNow);

  printf("\n%d vérifications, %d échec(s)\n", total, fails);
  return fails ? 1 : 0;
}

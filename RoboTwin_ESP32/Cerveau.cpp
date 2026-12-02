#include "Cerveau.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ================= Protocol.cpp =================
static const size_t kMaxLine = 160;

static const char* skipSpace(const char* p, const char* end) { while (p < end && (*p == ' ' || *p == '\t')) p++; return p; }

// lit un flottant décimal ; refuse tout caractère parasite
static bool readFloat(const char*& p, const char* end, float& out) {
  p = skipSpace(p, end);
  if (p >= end) return false;
  char* e = nullptr;
  const float v = strtof(p, &e);
  if (e == p || e > end) return false;
  if (e < end && *e != ' ' && *e != '\t') return false;
  out = v; p = e; return true;
}
static bool readU32(const char*& p, const char* end, uint32_t& out) {
  p = skipSpace(p, end);
  if (p >= end || *p < '0' || *p > '9') return false;
  char* e = nullptr;
  const unsigned long v = strtoul(p, &e, 10);
  if (e == p || e > end) return false;
  if (e < end && *e != ' ' && *e != '\t') return false;
  out = (uint32_t)v; p = e; return true;
}

ParseResult parseCommand(const char* line, size_t len, Command& out) {
  out = Command();
  if (len > kMaxLine) return ParseResult::TooLong;
  // copie bornée + retrait des fins de ligne / espaces
  char buf[kMaxLine + 1];
  memcpy(buf, line, len); buf[len] = 0;
  size_t n = len;
  while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == '\n' || buf[n - 1] == ' ' || buf[n - 1] == '\t' || buf[n - 1] == 0)) buf[--n] = 0;
  const char* p = skipSpace(buf, buf + n);
  const char* end = buf + n;
  if (p >= end) return ParseResult::Empty;

  const char* w = p; while (p < end && *p != ' ' && *p != '\t') p++;
  const size_t wl = (size_t)(p - w);
  auto is = [&](const char* s) { return strlen(s) == wl && memcmp(w, s, wl) == 0; };

  if (is("S")) {
    out.type = CmdType::Set;
    if (!readU32(p, end, out.seq)) return ParseResult::BadArgs;
    for (int i = 0; i < kAxisCount; i++) {
      if (!readFloat(p, end, out.v[i])) return ParseResult::BadArgs;
      if (!isfinite(out.v[i])) return ParseResult::NotFinite;
    }
    if (skipSpace(p, end) != end) return ParseResult::BadArgs;          // arguments en trop
    return ParseResult::Ok;
  }
  if (is("PING")) { out.type = CmdType::Ping; if (!readU32(p, end, out.seq)) return ParseResult::BadArgs; return ParseResult::Ok; }
  struct { const char* n; CmdType t; } simple[] = {{"ARM", CmdType::Arm}, {"DISARM", CmdType::Disarm}, {"STOP", CmdType::Stop}, {"RESUME", CmdType::Resume}, {"Q", CmdType::Query}};
  for (auto& s : simple) if (is(s.n)) { if (skipSpace(p, end) != end) return ParseResult::BadArgs; out.type = s.t; return ParseResult::Ok; }
  return ParseResult::Unknown;
}

size_t formatTelemetry(char* buf, size_t cap, const Telemetry& t) {
  int n = snprintf(buf, cap, "F %u %u %lu", (unsigned)t.mode, (unsigned)t.flags, (unsigned long)t.ackSeq);
  if (n < 0 || (size_t)n >= cap) return 0;
  size_t o = (size_t)n;
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < kAxisCount; i++) {
      n = snprintf(buf + o, cap - o, " %.1f", (double)(pass == 0 ? t.pos[i] : t.tgt[i]));
      if (n < 0 || (size_t)n >= cap - o) return 0;
      o += (size_t)n;
    }
  return o;
}
size_t formatHello(char* buf, size_t cap, const char* fw, const AxisConfig* axes) {
  int n = snprintf(buf, cap, "H %s", fw);
  if (n < 0 || (size_t)n >= cap) return 0;
  size_t o = (size_t)n;
  for (int i = 0; i < kAxisCount; i++) {
    n = snprintf(buf + o, cap - o, " %.1f %.1f", (double)axes[i].uiMin, (double)axes[i].uiMax);
    if (n < 0 || (size_t)n >= cap - o) return 0;
    o += (size_t)n;
  }
  return o;
}
size_t formatPong(char* buf, size_t cap, uint32_t token) {
  const int n = snprintf(buf, cap, "PONG %lu", (unsigned long)token);
  return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}
size_t formatError(char* buf, size_t cap, const char* code, int axis, const char* msg) {
  const int n = snprintf(buf, cap, "E %s %d %s", code, axis, msg);
  return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}

// ================= MotionEngine.cpp =================
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

MotionEngine::MotionEngine(const AxisConfig* axes) : ax_(axes) {
  for (int i = 0; i < kAxisCount; i++) { pos_[i] = tgt_[i] = ax_[i].uiHome; vel_[i] = 0; }
}

bool MotionEngine::checkConfig(const char** why) const {
  static const char* kMsg[] = {"ok", "uiMin>=uiMax", "home hors limites", "angle servo hors 0..180", "impulsions invalides", "canal PCA invalide ou en double", "vitesse/acceleration <= 0", "servoSign invalide"};
  auto fail = [&](int k) { if (why) *why = kMsg[k]; return false; };
  uint32_t used = 0;
  for (int i = 0; i < kAxisCount; i++) {
    const AxisConfig& a = ax_[i];
    if (!(a.uiMin < a.uiMax)) return fail(1);
    if (a.uiHome < a.uiMin || a.uiHome > a.uiMax) return fail(2);
    if (a.servoSign != 1 && a.servoSign != -1) return fail(7);
    const float s0 = a.servoOffset + a.servoSign * a.uiMin, s1 = a.servoOffset + a.servoSign * a.uiMax;
    if (s0 < 0 || s0 > 180 || s1 < 0 || s1 > 180) return fail(3);
    if (a.pulseMinUs < 400 || a.pulseMaxUs > 2600 || a.pulseMinUs >= a.pulseMaxUs) return fail(4);
    if (a.pcaChannel > 15 || (used & (1u << a.pcaChannel))) return fail(5);
    used |= 1u << a.pcaChannel;
    if (!(a.vmaxDegS > 0) || !(a.amaxDegS2 > 0)) return fail(6);
  }
  if (why) *why = kMsg[0];
  return true;
}

int MotionEngine::validate(const float ui[kAxisCount]) const {
  for (int i = 0; i < kAxisCount; i++) {
    if (!isfinite(ui[i])) return i;
    if (ui[i] < ax_[i].uiMin || ui[i] > ax_[i].uiMax) return i;     // JAMAIS de saturation silencieuse : on refuse
  }
  return -1;
}

void MotionEngine::reset(const float pos[kAxisCount]) {
  for (int i = 0; i < kAxisCount; i++) { pos_[i] = tgt_[i] = pos[i]; vel_[i] = 0; }
  moving_ = false;
}
void MotionEngine::resetToHome() {
  float h[kAxisCount]; for (int i = 0; i < kAxisCount; i++) h[i] = ax_[i].uiHome; reset(h);
}

int MotionEngine::setTargets(const float ui[kAxisCount]) {
  const int bad = validate(ui);
  if (bad >= 0) return bad;
  for (int i = 0; i < kAxisCount; i++) tgt_[i] = ui[i];
  return -1;
}

void MotionEngine::brake() {
  for (int i = 0; i < kAxisCount; i++) {
    const float v = vel_[i], d = v * fabsf(v) / (2.0f * ax_[i].amaxDegS2);
    tgt_[i] = clampf(pos_[i] + d, ax_[i].uiMin, ax_[i].uiMax);
  }
}
void MotionEngine::freezeNow() {
  for (int i = 0; i < kAxisCount; i++) { tgt_[i] = pos_[i]; vel_[i] = 0; }
  moving_ = false;
}

bool MotionEngine::update(float dt) {
  if (dt <= 0) return moving_;
  if (dt > 0.1f) dt = 0.1f;                       // jamais de grand pas après un retard d'ordonnancement
  bool any = false;
  for (int i = 0; i < kAxisCount; i++) {
    const AxisConfig& a = ax_[i];
    const float err = tgt_[i] - pos_[i];
    if (fabsf(err) < 0.02f && fabsf(vel_[i]) < 1.0f) {   // arrivé : pas de micro-vibrations
      pos_[i] = tgt_[i]; vel_[i] = 0; continue;
    }
    // vitesse désirée : racine de la distance restante (décélération à amax) plafonnée par vmax
    // marge d'un pas (|v|·dt) : tient compte du retard de la boucle discrète pour ne pas arriver trop vite
    float rem = fabsf(err) - fabsf(vel_[i]) * dt; if (rem < 0) rem = 0;
    float vdes = sqrtf(2.0f * a.amaxDegS2 * rem);
    if (vdes > a.vmaxDegS) vdes = a.vmaxDegS;
    if (err < 0) vdes = -vdes;
    const float dv = a.amaxDegS2 * dt;
    vel_[i] += clampf(vdes - vel_[i], -dv, dv);
    pos_[i] += vel_[i] * dt;
    // on ne dépasse jamais les limites ni la cible (évite le dépassement numérique)
    if ((err > 0 && pos_[i] > tgt_[i]) || (err < 0 && pos_[i] < tgt_[i])) { pos_[i] = tgt_[i]; vel_[i] = 0; }
    pos_[i] = clampf(pos_[i], a.uiMin, a.uiMax);
    any = true;
  }
  moving_ = any;
  return any;
}

float MotionEngine::servoDeg(int i, float ui) const {
  return clampf(ax_[i].servoOffset + ax_[i].servoSign * ui, 0.0f, 180.0f);
}
float MotionEngine::pulseUs(int i, float ui) const {
  const AxisConfig& a = ax_[i];
  return a.pulseMinUs + (a.pulseMaxUs - a.pulseMinUs) * (servoDeg(i, ui) / 180.0f);
}

// ================= SafetyState.cpp =================
Action SafetyState::tick(bool pcaReady, uint32_t sinceMsg, uint32_t linkTimeout) {
  (void)pcaReady;
  if (mode_ == MODE_ARMED && sinceMsg > linkTimeout && !linkLost_) {
    linkLost_ = true; return Action::BrakeNow;     // perte de lien : freinage contrôlé puis maintien de la position
  }
  return Action::None;
}

bool SafetyState::arm(bool pcaReady, const char** why, Action* act) {
  if (!pcaReady) { *why = "REFUSED"; return false; }
  if (mode_ == MODE_ARMED) { *act = Action::None; return true; }
  mode_ = MODE_ARMED; linkLost_ = false; *act = Action::EnableOutputs; return true;
}
bool SafetyState::disarm(Action* act) {
  mode_ = MODE_DISARMED; *act = Action::DisableOutputs; return true;
}
bool SafetyState::stop(const char** why, Action* act) {
  if (mode_ != MODE_ARMED) { *why = "NOTARMED"; return false; }
  mode_ = MODE_SOFT_STOP; *act = Action::BrakeNow; return true;
}
bool SafetyState::resume(const char** why, Action* act) {
  if (mode_ != MODE_SOFT_STOP) { *why = "REFUSED"; return false; }
  mode_ = MODE_ARMED; linkLost_ = false; *act = Action::HoldHere; return true;
}

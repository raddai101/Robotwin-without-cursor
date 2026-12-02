#include "Robot.h"
#include "Reseau.h"
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <string.h>

// ============================ 1. PCA9685 (I2C, sans delay()) ============================
// Pca9685 — pilote minimal du PCA9685 (I2C), SANS delay() : l'initialisation est une machine d'états pilotée par millis().
// Utilisé uniquement par la tâche de commande (Wire n'est pas partagé entre tâches).


class Pca9685 {
 public:
  Pca9685(uint8_t addr, int pinOe) : addr_(addr), pinOe_(pinOe) {}
  /// À appeler en premier dans setup() : sorties matérielles coupées (OE = HIGH). Ne touche pas encore à l'I2C.
  void beginPins();
  /// Démarre (ou redémarre) l'initialisation I2C : fréquence PWM 50 Hz, toutes les sorties à zéro.
  void startInit(float pwmHz);
  /// À appeler à chaque cycle de commande. Fait avancer l'initialisation ; ensuite surveille les erreurs I2C.
  void service(uint32_t nowMs);
  bool ready() const { return state_ == State::Ready; }
  /// Impulsion en µs sur un canal (0..15). Retourne false si non prêt ou si l'I2C a échoué (compté).
  bool setPulseUs(uint8_t channel, float us);
  /// Coupe tous les canaux (ni impulsion ni maintien) — logiciel ; l'OE matériel est géré par setOutputsEnabled.
  bool allOff();
  /// OE matériel : true = sorties actives (OE bas). false = sorties en haute impédance (OE haut).
  void setOutputsEnabled(bool on);
  uint32_t i2cErrors() const { return errors_; }

 private:
  enum class State : uint8_t { Idle, Sleeping, WaitOsc, Ready, Failed };
  bool write8(uint8_t reg, uint8_t val);
  bool writeBurst(uint8_t reg, const uint8_t* d, uint8_t n);
  uint8_t addr_;
  int pinOe_;
  State state_ = State::Idle;
  uint32_t tState_ = 0;
  float pwmHz_ = 50;
  uint8_t consecutiveErr_ = 0;
  uint32_t errors_ = 0;
  uint8_t tries_ = 0;
};

namespace {
constexpr uint8_t REG_MODE1 = 0x00, REG_MODE2 = 0x01, REG_LED0 = 0x06, REG_ALL_OFF_H = 0xFD, REG_PRESCALE = 0xFE;
constexpr uint8_t M1_SLEEP = 0x10, M1_AI = 0x20, M1_RESTART = 0x80;
constexpr uint8_t M2_OUTDRV = 0x04;
}  // namespace

void Pca9685::beginPins() {
  pinMode(pinOe_, OUTPUT);
  digitalWrite(pinOe_, HIGH);  // sorties désactivées tant que rien n'est validé
}

void Pca9685::setOutputsEnabled(bool on) { digitalWrite(pinOe_, on ? LOW : HIGH); }

bool Pca9685::write8(uint8_t reg, uint8_t val) { return writeBurst(reg, &val, 1); }

bool Pca9685::writeBurst(uint8_t reg, const uint8_t* d, uint8_t n) {
  Wire.beginTransmission(addr_);
  Wire.write(reg);
  Wire.write(d, n);
  const bool ok = (Wire.endTransmission() == 0);
  if (ok) consecutiveErr_ = 0;
  else { errors_++; if (consecutiveErr_ < 255) consecutiveErr_++; }
  return ok;
}

void Pca9685::startInit(float pwmHz) {
  pwmHz_ = pwmHz;
  tries_ = 0;
  state_ = State::Idle;
}

void Pca9685::service(uint32_t now) {
  switch (state_) {
    case State::Idle: {
      // MODE1 : SLEEP + auto-incrément, puis prescaler (modifiable seulement en sommeil), toutes sorties OFF.
      bool ok = write8(REG_MODE1, M1_SLEEP | M1_AI);
      const uint8_t prescale = (uint8_t)(25000000.0f / (4096.0f * pwmHz_) - 1.0f + 0.5f);   // 50 Hz -> 121
      ok = ok && write8(REG_PRESCALE, prescale) && write8(REG_MODE2, M2_OUTDRV) && write8(REG_ALL_OFF_H, 0x10);
      if (ok) { state_ = State::Sleeping; tState_ = now; }
      else if (++tries_ >= 20) state_ = State::Failed;                       // module absent / câblage I2C
      else tState_ = now;
      break;
    }
    case State::Sleeping:
      if (now - tState_ >= 2) {                                              // sortie de sommeil, puis ≥ 500 µs pour l'oscillateur
        if (write8(REG_MODE1, M1_AI)) { state_ = State::WaitOsc; tState_ = now; }
        else if (++tries_ >= 20) state_ = State::Failed;
      }
      break;
    case State::WaitOsc:
      if (now - tState_ >= 2) {
        if (write8(REG_MODE1, M1_AI | M1_RESTART)) state_ = State::Ready;
        else if (++tries_ >= 20) state_ = State::Failed;
      }
      break;
    case State::Ready:
      if (consecutiveErr_ >= 5) state_ = State::Failed;                      // bus en défaut : on le déclare, on ne l'ignore pas
      break;
    case State::Failed:
      if (now - tState_ >= 1000) { tState_ = now; tries_ = 0; state_ = State::Idle; }   // nouvelle tentative chaque seconde
      else if (tState_ == 0) tState_ = now;
      break;
  }
}

bool Pca9685::setPulseUs(uint8_t ch, float us) {
  if (state_ != State::Ready || ch > 15 || !(us > 0)) return false;
  const float period = 1000000.0f / pwmHz_;
  int ticks = (int)(us / period * 4096.0f + 0.5f);
  if (ticks < 0) ticks = 0;
  if (ticks > 4095) ticks = 4095;
  const uint8_t d[4] = {0, 0, (uint8_t)(ticks & 0xFF), (uint8_t)(ticks >> 8)};   // ON=0, OFF=ticks
  return writeBurst(REG_LED0 + 4 * ch, d, 4);
}

bool Pca9685::allOff() {
  if (state_ != State::Ready) return false;
  return write8(REG_ALL_OFF_H, 0x10);
}

// ============================ 2. Tâche de commande temps réel (cœur 1) ============================
#include <freertos/FreeRTOS.h>

namespace {
MotionEngine gMotion(kAxes);
SafetyState gSafety;
Pca9685 gPca(kPcaAddress, kPinPcaOe);

QueueHandle_t qSet = nullptr;      // boîte aux lettres de longueur 1 : dernière consigne
QueueHandle_t qCtl = nullptr;      // ordres ARM/DISARM/STOP/RESUME/PING/Q
QueueHandle_t qEvt = nullptr;      // erreurs vers la page
portMUX_TYPE gMux = portMUX_INITIALIZER_UNLOCKED;
Telemetry gTel;
volatile uint32_t gLastMsgMs = 0;
volatile uint8_t gClients = 0;
bool gOutputsOn = false;
bool gNeedWrite = false;

void emit(const char* code, int axis, const char* msg) {
  NetEvent e; memset(&e, 0, sizeof e);
  strncpy(e.code, code, sizeof e.code - 1); e.axis = (int8_t)axis; strncpy(e.msg, msg, sizeof e.msg - 1);
  xQueueSend(qEvt, &e, 0);                       // file pleine : on abandonne l'erreur plutôt que de bloquer la commande
}

void writeAllPulses() {
  for (int i = 0; i < kAxisCount; i++) gPca.setPulseUs(kAxes[i].pcaChannel, gMotion.pulseUs(i, gMotion.pos()[i]));
}

void applyAction(Action a) {
  switch (a) {
    case Action::EnableOutputs:
      writeAllPulses();                           // la bonne impulsion AVANT de réactiver les sorties
      gPca.setOutputsEnabled(true); gOutputsOn = true; break;
    case Action::DisableOutputs:
      gPca.setOutputsEnabled(false); gOutputsOn = false; gMotion.freezeNow(); break;
    case Action::BrakeNow: gMotion.brake(); break;
    case Action::HoldHere: gMotion.freezeNow(); break;
    default: break;
  }
}

void handleCtl(const Command& c) {
  Action act = Action::None; const char* why = nullptr;
  switch (c.type) {
    case CmdType::Arm:
      if (gSafety.arm(gPca.ready(), &why, &act)) applyAction(act);
      else emit("REFUSED", -1, why ? why : "refus");
      break;
    case CmdType::Disarm: if (gSafety.disarm(&act)) applyAction(act); break;
    case CmdType::Stop:   if (gSafety.stop(&why, &act)) applyAction(act); else emit("NOTARMED", -1, "arret logiciel refuse"); break;
    case CmdType::Resume: if (gSafety.resume(&why, &act)) applyAction(act); else emit("REFUSED", -1, why ? why : "refus"); break;
    default: break;
  }
}

void handleSet(const Command& c) {
  if (gSafety.mode() == MODE_SOFT_STOP) { emit("STOPPED", -1, "arret logiciel actif"); return; }
  if (!gSafety.acceptsMotion()) { emit("NOTARMED", -1, "servos non armes"); return; }
  const int bad = gMotion.setTargets(c.v);       // revalidation : rien n'est modifié si invalide
  if (bad >= 0) { emit("RANGE", bad, "consigne hors limites"); return; }
  portENTER_CRITICAL(&gMux); gTel.ackSeq = c.seq; portEXIT_CRITICAL(&gMux);
}

void controlTask(void*) {
  const TickType_t period = pdMS_TO_TICKS(kControlPeriodMs);
  TickType_t wake = xTaskGetTickCount();
  uint32_t lastUs = micros();
  for (;;) {
    vTaskDelayUntil(&wake, period);              // périodique, sans delay()
    const uint32_t nowMs = millis(), nowUs = micros();
    float dt = (nowUs - lastUs) * 1e-6f; lastUs = nowUs;

    gPca.service(nowMs);

    // 1) Sécurité : bouton, perte de lien
    const uint32_t since = (gClients == 0) ? UINT32_MAX : (nowMs - gLastMsgMs);
    if (since < kLinkTimeoutMs) gSafety.noteClientMessage();   // lien rétabli (jamais de reprise de mouvement automatique)
    applyAction(gSafety.tick(gPca.ready(), since, kLinkTimeoutMs));

    // 2) Ordres de contrôle, puis dernière consigne
    Command c;
    while (xQueueReceive(qCtl, &c, 0) == pdTRUE) handleCtl(c);
    if (xQueueReceive(qSet, &c, 0) == pdTRUE) handleSet(c);

    // 3) Mouvement et sortie vers les servos
    const bool mv = gMotion.update(dt);
    if (gOutputsOn && gPca.ready() && (mv || gNeedWrite)) { writeAllPulses(); gNeedWrite = false; }
    if (mv) gNeedWrite = true;                   // une dernière écriture à l'arrivée (position exacte)

    // 4) Instantané pour la télémétrie
    uint8_t fl = 0;
    if (mv) fl |= FLAG_MOVING;
    if (gSafety.linkLost()) fl |= FLAG_LINK_LOST;
    if (gPca.ready()) fl |= FLAG_PCA_READY;
    portENTER_CRITICAL(&gMux);
    gTel.mode = gSafety.mode(); gTel.flags = fl;
    memcpy(gTel.pos, gMotion.pos(), sizeof gTel.pos); memcpy(gTel.tgt, gMotion.target(), sizeof gTel.tgt);
    portEXIT_CRITICAL(&gMux);
  }
}
}  // namespace

namespace RobotControl {
void begin() {
  const char* why = nullptr;
  if (!gMotion.checkConfig(&why)) {              // configuration incohérente : on ne démarre JAMAIS les servos
    Serial.printf("[ERREUR CONFIG] %s\n", why);
    return;
  }
  gMotion.resetToHome();
  gTel = Telemetry{};
  memcpy(gTel.pos, gMotion.pos(), sizeof gTel.pos); memcpy(gTel.tgt, gMotion.target(), sizeof gTel.tgt);
  qSet = xQueueCreate(1, sizeof(Command));
  qCtl = xQueueCreate(8, sizeof(Command));
  qEvt = xQueueCreate(8, sizeof(NetEvent));
  Wire.begin(kPinSda, kPinScl, kI2cHz);
  Wire.setTimeOut(5);                            // un bus bloqué ne doit pas figer la boucle (ms)
  gPca.startInit(kPwmFreqHz);
  xTaskCreatePinnedToCore(controlTask, "ctl", 4096, nullptr, 4, nullptr, 1);
}
bool submit(const Command& c) {
  if (!qSet) return false;
  if (c.type == CmdType::Set) return xQueueOverwrite(qSet, &c) == pdPASS;   // dernier gagne : aucune file qui s'allonge
  return xQueueSend(qCtl, &c, 0) == pdPASS;
}
bool popEvent(NetEvent& e) { return qEvt && xQueueReceive(qEvt, &e, 0) == pdTRUE; }
Telemetry telemetry() { Telemetry t; portENTER_CRITICAL(&gMux); t = gTel; portEXIT_CRITICAL(&gMux); return t; }
void noteMessage(uint32_t nowMs) { gLastMsgMs = nowMs; }
void setClientCount(uint8_t n) { gClients = n; }
Mode mode() { return (Mode)gTel.mode; }
}  // namespace RobotControl

// ============================ 3. Assemblage du firmware ============================
#include <freertos/FreeRTOS.h>

namespace {
bool gNetOk = false;

void netTask(void*) {                             // cœur 0 : Wi-Fi, HTTP, WebSocket, DNS
  for (;;) {
    WifiAp::service();
    WebUi::service();
    RealtimeLink::service();
    vTaskDelay(1);                                // cède le CPU 1 tick (1 ms) ; aucune attente bloquante
  }
}
}  // namespace

namespace RobotApp {
void setupAll() {
  // 1) Sécurité d'abord : OE haut (sorties PCA9685 coupées) avant toute autre chose.
  pinMode(kPinPcaOe, OUTPUT); digitalWrite(kPinPcaOe, HIGH);
  pinMode(kPinLed, OUTPUT);
  Serial.begin(115200);
  Serial.printf("\nRoboTwin ESP32 v%s\n", FW_VERSION);
  // 2) Tâche de commande (désarmée au démarrage), puis réseau.
  RobotControl::begin();
  gNetOk = WifiAp::begin();
  if (gNetOk) {
    WebUi::begin();
    RealtimeLink::begin();
    xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 3, nullptr, 0);
  }
}

void serviceLed() {                               // motifs : réseau KO = clignotement très rapide ; ARMÉ = fixe ;
  const uint32_t t = millis();                    // ARRÊT LOGICIEL = rapide ; DÉSARMÉ = lent
  bool on;
  if (!gNetOk) on = (t / 80) & 1;
  else switch (RobotControl::mode()) {
    case MODE_ARMED: on = true; break;
    case MODE_SOFT_STOP: on = (t / 150) & 1; break;
    default: on = (t % 1500) < 100;
  }
  digitalWrite(kPinLed, on);
}
}  // namespace RobotApp

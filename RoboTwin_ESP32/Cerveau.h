// Cerveau — logique PURE du robot (aucune dépendance Arduino/FreeRTOS : testée sur PC avec g++).
//   1. Protocol      : trames texte page <-> ESP32 (analyse stricte, formats sortants)
//   2. MotionEngine  : validation des consignes, profil vitesse/accélération, angle -> impulsion
//   3. SafetyState   : états DISARMED / ARMED / SOFT_STOP, perte de lien
#pragma once
#include "Config.h"
#include <stddef.h>
#include <stdint.h>

// ================= PROTOCOLE =================
// Protocol — trames texte du lien WebSocket (une trame = une ligne ASCII). Module PUR, testé sur PC.
//
// Page -> ESP32 :
//   S <seq> <a1> <a2> <a3> <a4> <a5> <a6>   consignes absolues des 6 axes (degrés, repère interface)
//   ARM | DISARM | STOP | RESUME | Q        armer / désarmer / arrêt logiciel / reprise / demande d'état
//   PING <jeton>                            mesure de latence
// ESP32 -> page :
//   H <version> <min1> <max1> ... <min6> <max6>      à la connexion : limites appliquées par le firmware
//   F <mode> <flags> <ackSeq> <p1..p6> <t1..t6>      état à 25 Hz : positions COMMANDÉES (pas mesurées) et cibles
//   PONG <jeton>
//   E <code> <axe|-1> <message>                      refus (RANGE, NOTARMED, STOPPED, PARSE, REFUSED)
#include <stddef.h>
#include <stdint.h>

enum class CmdType : uint8_t { None, Set, Arm, Disarm, Stop, Resume, Ping, Query };
enum class ParseResult : uint8_t { Ok, Empty, Unknown, BadArgs, NotFinite, TooLong };

struct Command {
  CmdType  type = CmdType::None;
  uint32_t seq = 0;                 // Set : numéro de séquence ; Ping : jeton
  float    v[kAxisCount] = {0};
};

enum Mode : uint8_t { MODE_DISARMED = 0, MODE_ARMED = 1, MODE_SOFT_STOP = 2 };
enum Flag : uint8_t { FLAG_MOVING = 1, FLAG_LINK_LOST = 2, FLAG_PCA_READY = 8 };

struct Telemetry {
  uint8_t  mode = MODE_DISARMED;
  uint8_t  flags = 0;
  uint32_t ackSeq = 0;
  float    pos[kAxisCount] = {0};
  float    tgt[kAxisCount] = {0};
};

ParseResult parseCommand(const char* line, size_t len, Command& out);
size_t formatTelemetry(char* buf, size_t cap, const Telemetry& t);      // retourne la longueur (0 si cap insuffisant)
size_t formatHello(char* buf, size_t cap, const char* fw, const AxisConfig* axes);
size_t formatPong(char* buf, size_t cap, uint32_t token);
size_t formatError(char* buf, size_t cap, const char* code, int axis, const char* msg);

// ================= MOUVEMENT =================
// MotionEngine — validation des consignes, profil de vitesse/accélération, conversion angle -> impulsion.
// Module PUR (aucune dépendance Arduino) : testé sur PC. Utilisé uniquement par la tâche de commande.
#include <stddef.h>

class MotionEngine {
 public:
  explicit MotionEngine(const AxisConfig* axes);

  /// Vérifie la configuration (butées dans 0..180° servo, home dans les limites, canaux uniques). Retourne false + message.
  bool checkConfig(const char** why) const;

  /// Valide un vecteur de consignes (repère UI). Retourne -1 si OK, sinon l'indice de l'axe fautif (NaN ou hors limites).
  int validate(const float ui[kAxisCount]) const;

  /// Remet les positions ET les cibles à `pos` (vitesses nulles).
  void reset(const float pos[kAxisCount]);
  void resetToHome();

  /// Définit les cibles. Refuse (retourne l'axe fautif) sans rien modifier si une valeur est invalide.
  int setTargets(const float ui[kAxisCount]);

  /// Freine : la cible devient la position d'arrêt atteignable avec l'accélération max (pas d'arrêt instantané).
  void brake();
  /// Fige immédiatement sur place (arrêt) : cible = position, vitesse nulle.
  void freezeNow();

  /// Avance de dt secondes. Retourne true tant qu'un axe bouge.
  bool update(float dtSec);

  const float* pos() const { return pos_; }
  const float* target() const { return tgt_; }
  const float* vel() const { return vel_; }
  bool moving() const { return moving_; }

  /// Angle UI -> angle servo (0..180) -> largeur d'impulsion en µs.
  float servoDeg(int axis, float ui) const;
  float pulseUs(int axis, float ui) const;

 private:
  const AxisConfig* ax_;
  float pos_[kAxisCount];
  float tgt_[kAxisCount];
  float vel_[kAxisCount];
  bool moving_ = false;
};

// ================= SÉCURITÉ =================
// SafetyState — machine d'états de sécurité (DISARMED / ARMED / SOFT_STOP). Module PUR, testé sur PC.
//
//  - Au démarrage : DISARMED (sorties PCA9685 coupées).
//  - STOP (bouton ARRÊT de la page) : freinage contrôlé puis maintien de la position, consignes refusées jusqu'à RESUME.
//    C'est un arrêt LOGICIEL : il dépend du Wi-Fi, de la page et du firmware ; il ne coupe pas l'alimentation.
//  - Jamais de réarmement automatique : il faut un ordre ARM explicite.
//  - Perte de lien : les cibles sont gelées (flag LINK_LOST), le bras ne repart pas tout seul.

enum class Action : uint8_t { None, EnableOutputs, DisableOutputs, BrakeNow, HoldHere };

class SafetyState {
 public:
  Mode mode() const { return mode_; }
  bool outputsEnabled() const { return mode_ == MODE_ARMED || mode_ == MODE_SOFT_STOP; }
  bool linkLost() const { return linkLost_; }
  bool acceptsMotion() const { return mode_ == MODE_ARMED; }

  /// Appelé à chaque cycle : PCA prêt, ms depuis le dernier message client (UINT32_MAX si aucun client).
  /// Retourne l'action matérielle à effectuer (freinage sur perte de lien).
  Action tick(bool pcaReady, uint32_t sinceLastMsgMs, uint32_t linkTimeoutMs);

  /// Commandes utilisateur. Retournent true si acceptées ; `why` = code d'erreur si refusées.
  bool arm(bool pcaReady, const char** why, Action* act);
  bool disarm(Action* act);
  bool stop(const char** why, Action* act);
  bool resume(const char** why, Action* act);
  void noteClientMessage() { linkLost_ = false; }

 private:
  Mode     mode_ = MODE_DISARMED;
  bool     linkLost_ = false;
};


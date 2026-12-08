#pragma once
// Combates por turnos (desafio diario y Aventura estilo roguelite).
// Logica pura sin pantalla: la UI de TamaPoke.ino la anima evento a evento.
// Se prueba en el PC (test/test_battle.cpp).
#include <stdint.h>
#include "moves.h"

class Pet;

struct Fighter {
  int16_t dex = 0;
  uint16_t level = 1;
  uint16_t hp = 1, maxHp = 1;
  uint16_t atk = 1, def = 1, spe = 1;
  uint8_t type = 0;
  int8_t atkStage = 0, defStage = 0, speStage = 0;  // -3..+3 (cada paso x1.25)
  uint8_t moves[4] = { 0, 0, 0, 0 };
  uint8_t nMoves = 0;
  bool isPet = false;
  bool boss = false;
  bool charm = false;      // amuleto de Aventura: aguanta un KO con 1 PS
  bool hangOnUsed = false; // vinculo alto: una vez por combate aguanta con 1 PS
  uint8_t bond = 0;        // solo la mascota
  uint8_t careDmgPct = 100;  // hambre/cansancio pegan menos (%)
  uint8_t critOdds = 16;     // 1 de N; felicidad alta = mas criticos
};

// evento de un turno para la animacion
struct BattleHit {
  bool byPet = false;       // lo hace la mascota (si no, el rival)
  uint8_t move = 0;
  uint16_t dmg = 0;         // dano hecho al otro
  uint16_t heal = 0;        // PS recuperados por quien actua
  uint8_t eff = 2;          // 0 casi inmune (x0.25), 1 poco eficaz, 2 normal, 4 muy eficaz
  bool miss = false, crit = false;
  bool faint = false;       // el defensor se debilito
  bool hungOn = false;      // el defensor aguanto con 1 PS (vinculo)
  bool charmSaved = false;  // el defensor aguanto con 1 PS (amuleto)
  int8_t statStage = 0;     // +1/-1 si el movimiento cambia una estadistica
  uint8_t stat = 0;         // 0 ATK, 1 DEF, 2 VEL
  bool statOnFoe = false;   // el cambio es al rival
  uint16_t defHpAfter = 0, actHpAfter = 0;  // PS tras el golpe (defensor / atacante)
};
struct BattleTurn {
  BattleHit hit[2];
  uint8_t n = 0;
};

// recompensas de Aventura (elegir 1 de 3 entre oleadas)
enum : uint8_t { RW_POTION = 0, RW_FULL, RW_ATK, RW_DEF, RW_SPE, RW_MAXHP, RW_CHARM, RW_CANDY, RW_COUNT };

// movimientos que sabe una especie a un nivel: los 4 ultimos aprendidos
uint8_t movesFor(int16_t dex, uint16_t level, uint8_t out[4]);
// ultimo movimiento aprendido en (fromLvl, toLvl], o -1 si ninguno
int newMoveBetween(int16_t dex, uint16_t fromLvl, uint16_t toLvl);

uint16_t fighterHp(uint8_t baseHp, uint8_t gene, uint16_t level);
void fighterFromPet(const Pet &p, Fighter &f);
void fighterWild(int16_t dex, uint16_t level, bool boss, Fighter &f);

// eficacia 0/1/2/4 de un movimiento contra un tipo
uint8_t typeEff(uint8_t moveType, uint8_t defType);
// dano de un golpe (sin aleatorio ni critico: para la IA y los tests)
uint16_t baseDamage(const Fighter &a, const Fighter &d, uint8_t move);

// elige el movimiento del rival (mejor dano casi siempre, a veces otro)
uint8_t foeChooseMove(const Fighter &foe, const Fighter &pet);
// resuelve un turno: la mascota usa moves[petSlot]; el rival elige solo
BattleTurn battleTurn(Fighter &pet, Fighter &foe, uint8_t petSlot);

// rivales: nivel del desafio diario / de una oleada, y especie al azar creible
uint16_t dailyFoeLevel(uint16_t petLevel);
uint16_t waveFoeLevel(uint16_t petLevel, uint16_t wave);
bool isBossWave(uint16_t wave);
int16_t pickWild(uint16_t level, bool boss, uint16_t maxBst = 0);
// suma de estadisticas base (PS+ATK+DEF+VEL) de una especie
uint16_t dexBst(int16_t dex);
// tope de fuerza de los rivales de Aventura: cerca de tu especie al principio,
// mas fuertes a medida que avanzas (0 = sin tope)
uint16_t waveMaxBst(int16_t petDex, uint16_t wave);

// recompensas: 3 distintas para la oleada y su efecto
void rewardChoices(uint16_t wave, uint8_t out[3]);
void applyReward(Fighter &pet, uint8_t rw);
// tras superar una oleada de Aventura se recupera un 25% de PS (un respiro),
// o la mitad si la siguiente es de jefe
void waveClearedHeal(Fighter &pet, uint16_t nextWave);

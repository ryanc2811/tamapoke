#include "battle.h"
#include <Arduino.h>
#include "dex.h"
#include "pet.h"

static const LearnDef *learnset(int16_t dex, uint8_t *n) {
#if DEX_CUSTOM_LEARN_FIRST
  if (dex >= DEX_CUSTOM_LEARN_FIRST) { *n = LEARN_BUMPY_N; return LEARN_BUMPY; }
#endif
  uint8_t t = (dex >= 1 && dex <= DEX_COUNT) ? DEX_TYPE[dex] : 0;
  *n = LEARN_TYPE_N[t];
  return LEARN_TYPE_TBL[t];
}

uint8_t movesFor(int16_t dex, uint16_t level, uint8_t out[4]) {
  uint8_t n;
  const LearnDef *L = learnset(dex, &n);
  uint8_t known[16];
  uint8_t k = 0;
  for (uint8_t i = 0; i < n && k < 16; i++)
    if (L[i].level <= level) known[k++] = L[i].move;
  uint8_t start = k > 4 ? k - 4 : 0, c = 0;
  for (uint8_t i = start; i < k; i++) out[c++] = known[i];
  return c;
}

int newMoveBetween(int16_t dex, uint16_t fromLvl, uint16_t toLvl) {
  uint8_t n;
  const LearnDef *L = learnset(dex, &n);
  int found = -1;
  for (uint8_t i = 0; i < n; i++)
    if (L[i].level > fromLvl && L[i].level <= toLvl && L[i].level > 1) found = L[i].move;
  return found;
}

uint16_t fighterHp(uint8_t baseHp, uint8_t gene, uint16_t level) {
  uint32_t v = (uint32_t)baseHp * gene / 100 + (uint32_t)level * 2 + 10;
  return v > 999 ? 999 : (uint16_t)v;
}

void fighterFromPet(const Pet &p, Fighter &f) {
  f = Fighter();
  f.isPet = true;
  f.dex = p.speciesId;
  f.level = p.level();
  const DexEntry &d = DEX_TBL[p.speciesId];
  f.maxHp = f.hp = fighterHp(d.bHp, (uint8_t)((p.geneAtk + p.geneDef) / 2), f.level);
  f.atk = p.atkStat();
  f.def = p.defStat();
  f.spe = p.speStat();
  f.type = DEX_TYPE[p.speciesId];
  f.nMoves = movesFor(p.speciesId, f.level, f.moves);
  f.bond = p.bond;
  // el cuidado cuenta: con hambre o agotado pega menos; feliz, mas criticos
  uint8_t pct = 100;
  if (p.fullness < 30) pct -= 15;
  if (p.energy < 30) { pct -= 10; f.spe = f.spe * 85 / 100; }
  f.careDmgPct = pct;
  f.critOdds = p.joy >= 80 ? 8 : 16;
}

void fighterWild(int16_t dex, uint16_t level, bool boss, Fighter &f) {
  f = Fighter();
  f.dex = dex;
  f.level = level < 1 ? 1 : level;
  f.boss = boss;
  const DexEntry &d = DEX_TBL[dex];
  f.maxHp = fighterHp(d.bHp, 100, f.level);
  if (boss) f.maxHp = f.maxHp * 23 / 20;  // jefe: +15% PS
  f.hp = f.maxHp;
  f.atk = d.bAtk + f.level;
  f.def = d.bDef + f.level;
  f.spe = d.bSpe + f.level;
  f.type = DEX_TYPE[dex];
  f.nMoves = movesFor(dex, f.level, f.moves);
}

uint8_t typeEff(uint8_t moveType, uint8_t defType) {
  if (moveType >= NUM_TYPES || defType >= NUM_TYPES) return 2;
  return TYPE_EFF[moveType][defType];
}

static uint32_t stageMul(uint32_t v, int8_t st) {
  // x1.25 por paso, /1.25 hacia abajo
  for (int8_t i = 0; i < st; i++) v = v * 5 / 4;
  for (int8_t i = 0; i > st; i--) v = v * 4 / 5;
  return v ? v : 1;
}

uint16_t baseDamage(const Fighter &a, const Fighter &d, uint8_t move) {
  const MoveDef &m = MOVE_TBL[move];
  if (m.power == 0) return 0;
  uint32_t atk = stageMul(a.atk, a.atkStage), def = stageMul(d.def, d.defStage);
  uint32_t dmg = ((2 * (uint32_t)a.level / 5 + 2) * m.power * atk / def) / 50 + 2;
  if (m.type == a.type && m.type != TY_NORMAL) dmg = dmg * 3 / 2;  // mismo tipo (STAB)
  if (a.type == TY_NORMAL && m.type == TY_NORMAL) dmg = dmg * 3 / 2;
  // inmunidad suavizada a x0.25: con un solo Pokemon por bando, un fantasma
  // contra un normal se quedaba sin poder herirse nunca y el combate no acababa
  uint8_t e = typeEff(m.type, d.type);
  dmg = e ? dmg * e / 2 : dmg / 4;
  dmg = dmg * a.careDmgPct / 100;
  if (dmg > 999) dmg = 999;
  if (dmg == 0) dmg = 1;
  return (uint16_t)dmg;
}

uint8_t foeChooseMove(const Fighter &foe, const Fighter &pet) {
  if (foe.nMoves == 0) return 0;
  if (random(100) < 30) return foe.moves[random(foe.nMoves)];
  uint8_t best = foe.moves[0];
  uint32_t bestV = 0;
  for (uint8_t i = 0; i < foe.nMoves; i++) {
    const MoveDef &m = MOVE_TBL[foe.moves[i]];
    uint32_t v = (uint32_t)baseDamage(foe, pet, foe.moves[i]) * m.acc;
    if (m.power == 0) v = (m.effect == MV_HEAL && foe.hp * 2 < foe.maxHp) ? 99999 : 1;
    if (v > bestV) { bestV = v; best = foe.moves[i]; }
  }
  return best;
}

static void doMove(Fighter &a, Fighter &d, uint8_t move, BattleHit &h) {
  const MoveDef &m = MOVE_TBL[move];
  h.byPet = a.isPet;
  h.move = move;
  h.eff = 2;
  if (m.acc < 100 && (long)random(100) >= m.acc) {
    h.miss = true;
  } else if (m.power == 0) {
    int8_t *st = nullptr;
    switch (m.effect) {
      case MV_ATK_UP: st = &a.atkStage; h.stat = 0; h.statStage = 1; break;
      case MV_DEF_UP: st = &a.defStage; h.stat = 1; h.statStage = 1; break;
      case MV_SPE_UP: st = &a.speStage; h.stat = 2; h.statStage = 1; break;
      case MV_FOE_ATK_DN: st = &d.atkStage; h.stat = 0; h.statStage = -1; h.statOnFoe = true; break;
      case MV_FOE_DEF_DN: st = &d.defStage; h.stat = 1; h.statStage = -1; h.statOnFoe = true; break;
      case MV_FOE_SPE_DN: st = &d.speStage; h.stat = 2; h.statStage = -1; h.statOnFoe = true; break;
      case MV_HEAL: {
        uint16_t want = a.maxHp / 2, room = a.maxHp - a.hp;
        h.heal = want < room ? want : room;
        a.hp += h.heal;
        break;
      }
      default: break;
    }
    if (st) {
      int v = *st + h.statStage;
      if (v > 3 || v < -3) h.statStage = 0;  // ya al limite: no cambia
      else *st = (int8_t)v;
    }
  } else {
    h.eff = typeEff(m.type, d.type);
    uint32_t dmg = baseDamage(a, d, move);
    if (h.eff && random(a.critOdds ? a.critOdds : 16) == 0) { h.crit = true; dmg = dmg * 3 / 2; }
    dmg = dmg * (85 + random(16)) / 100;
    if (dmg == 0) dmg = 1;  // siempre hace algo: ningun combate se atasca
    if (dmg >= d.hp) {
      if (d.charm) {               // amuleto: se gasta y deja 1 PS
        d.charm = false;
        h.charmSaved = true;
        dmg = d.hp - 1;
      } else if (d.isPet && !d.hangOnUsed && d.bond >= 80 && d.hp > 1 && random(100) < 25) {
        d.hangOnUsed = true;       // vinculo: aguanta por ti
        h.hungOn = true;
        dmg = d.hp - 1;
      }
    }
    if (dmg > d.hp) dmg = d.hp;
    d.hp -= dmg;
    h.dmg = (uint16_t)dmg;
    if (m.effect == MV_DRAIN && dmg) {
      uint16_t want = dmg / 2 ? dmg / 2 : 1, room = a.maxHp - a.hp;
      h.heal = want < room ? want : room;
      a.hp += h.heal;
    }
    h.faint = (d.hp == 0);
  }
  h.defHpAfter = d.hp;
  h.actHpAfter = a.hp;
}

BattleTurn battleTurn(Fighter &pet, Fighter &foe, uint8_t petSlot) {
  BattleTurn t;
  if (pet.nMoves == 0 || pet.hp == 0 || foe.hp == 0) return t;
  if (petSlot >= pet.nMoves) petSlot = 0;
  uint8_t pm = pet.moves[petSlot], fm = foeChooseMove(foe, pet);
  int pp = MOVE_TBL[pm].prio, fp = MOVE_TBL[fm].prio;
  uint32_t ps = stageMul(pet.spe, pet.speStage), fs = stageMul(foe.spe, foe.speStage);
  bool petFirst = (pp != fp) ? pp > fp : (ps != fs ? ps > fs : random(2) == 0);
  Fighter &a1 = petFirst ? pet : foe, &d1 = petFirst ? foe : pet;
  doMove(a1, d1, petFirst ? pm : fm, t.hit[t.n++]);
  if (d1.hp > 0) doMove(d1, a1, petFirst ? fm : pm, t.hit[t.n++]);
  return t;
}

uint16_t dailyFoeLevel(uint16_t petLevel) {
  int v = (int)petLevel - 2 + (int)random(5);  // -2..+2
  return v < 2 ? 2 : (uint16_t)v;
}

// Aventura: se lucha con un solo Pokemon y los PS se arrastran entre oleadas,
// asi que la curva empieza bastante por debajo de tu nivel y sube despacio
// (+3 niveles cada 5 oleadas: tu nivel se alcanza hacia la oleada 17). Los
// jefes, solo un poco mas fuertes.
uint16_t waveFoeLevel(uint16_t petLevel, uint16_t wave) {
  int v = (int)petLevel - 10 + (int)wave * 3 / 5;
  if (isBossWave(wave)) v += 2;
  return v < 2 ? 2 : (v > 250 ? 250 : (uint16_t)v);
}

bool isBossWave(uint16_t wave) { return wave > 0 && wave % 10 == 0; }

uint16_t dexBst(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return 0;
  const DexEntry &d = DEX_TBL[dex];
  return (uint16_t)d.bHp + d.bAtk + d.bDef + d.bSpe;
}

uint16_t waveMaxBst(int16_t petDex, uint16_t wave) {
  // oleada 1: hasta el 85% de tu especie; +2% por oleada; los jefes +5%
  uint32_t pct = 85 + (uint32_t)wave * 2;
  if (isBossWave(wave)) pct += 5;
  if (pct > 160) pct = 160;
  return (uint16_t)((uint32_t)dexBst(petDex) * pct / 100);
}

int16_t pickWild(uint16_t level, bool boss, uint16_t maxBst) {
  // candidatos: especies oficiales que pueden existir a ese nivel; las
  // legendarias solo como jefe a partir de nivel 40; los jefes prefieren formas
  // finales o raras
  int16_t cand[DEX_COUNT];
  int n = 0;
  for (int pass = 0; pass < 3 && n == 0; pass++) {
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      if (maxBst && pass < 2 && dexBst(d) > maxBst) continue;  // ultimo pase: sin tope
#ifdef DEX_CUSTOM_FIRST
      if (d >= DEX_CUSTOM_FIRST) continue;  // Bumpy no sale de salvaje
#endif
      if (DEX_MIN_LV[d] > level) continue;
      bool legend = DEX_TBL[d].rarity == R_LEGENDARIO;
      if (legend && !(boss && level >= 40)) continue;
      if (boss && pass == 0 && !maxBst) {  // jefe sin tope: prefiere formas finales o raras
        bool strong = legend || DEX_TBL[d].evolvesTo == 0 || DEX_TBL[d].rarity == R_RARO;
        if (!strong) continue;
      }
      cand[n++] = d;
    }
  }
  return n ? cand[random(n)] : 16;
}

void rewardChoices(uint16_t wave, uint8_t out[3]) {
  // pesos: pocion y mejoras comunes; cura total, amuleto y caramelo raros
  static const uint8_t W[RW_COUNT] = { 34, 12, 15, 15, 12, 12, 5, 8 };
  uint8_t c = 0;
  for (int guard = 0; c < 3 && guard < 200; guard++) {
    int total = 0;
    for (uint8_t i = 0; i < RW_COUNT; i++) total += W[i];
    int r = random(total);
    uint8_t pick = 0;
    for (uint8_t i = 0; i < RW_COUNT; i++) {
      if (r < W[i]) { pick = i; break; }
      r -= W[i];
    }
    bool dup = false;
    for (uint8_t j = 0; j < c; j++) dup |= out[j] == pick;
    if (!dup) out[c++] = pick;
  }
  for (; c < 3; c++) out[c] = (uint8_t)(c == 0 ? RW_POTION : c == 1 ? RW_ATK : RW_DEF);
}

void waveClearedHeal(Fighter &p, uint16_t nextWave) {
  // antes de un jefe, un descanso mas largo (la mitad de los PS)
  uint16_t h = isBossWave(nextWave) ? p.maxHp / 2 : p.maxHp / 4, room = p.maxHp - p.hp;
  p.hp += h < room ? h : room;
}

void applyReward(Fighter &p, uint8_t rw) {
  switch (rw) {
    case RW_POTION: { uint16_t h = p.maxHp * 2 / 5; p.hp = (p.hp + h > p.maxHp) ? p.maxHp : p.hp + h; break; }
    case RW_FULL: p.hp = p.maxHp; break;
    case RW_ATK: if (p.atkStage < 3) p.atkStage++; break;
    case RW_DEF: if (p.defStage < 3) p.defStage++; break;
    case RW_SPE: if (p.speStage < 3) p.speStage++; break;
    case RW_MAXHP: { uint16_t add = p.maxHp * 15 / 100 + 1; p.maxHp += add; p.hp += add; break; }
    case RW_CHARM: p.charm = true; break;
    case RW_CANDY: break;  // XP extra: lo aplica quien llama (Pet::addXp)
    default: break;
  }
}

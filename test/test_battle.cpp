// Combates (battle.cpp), movimientos (moves.h) y juego de memoria (memgame.h).
#include "framework.h"
#include "../battle.h"
#include "../dex.h"
#include "../pet.h"
#include "../memgame.h"
#include <cstring>

static void makeHatched(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  p.chooseStarter(dex);
  p.eggTap(); p.eggTap(); p.eggTap();
}

TEST(moves, toda_especie_sabe_al_menos_dos_movimientos_al_nivel_1) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    uint8_t m[4];
    uint8_t n = movesFor(d, 1, m);
    CHECK_MSG(n >= 2 && n <= 4, std::string("pocos movimientos: ") + DEX_TBL[d].name);
    for (uint8_t i = 0; i < n; i++) CHECK(m[i] < NUM_MOVES);
  }
}

TEST(moves, nunca_mas_de_cuatro_y_crecen_con_el_nivel) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) {
    uint8_t m[4];
    CHECK(movesFor(d, 99, m) == 4);
  }
  uint8_t m[4] = { 0, 0, 0, 0 };
  uint8_t n = movesFor(4, 1, m);  // CHARMANDER: Ember al nivel 1
  bool ember = false;
  for (int i = 0; i < n; i++) ember |= strcmp(MOVE_TBL[m[i]].name, "Ember") == 0;
  CHECK(ember);
  n = movesFor(6, 50, m);  // CHARIZARD 50: Fire Blast ya aprendido
  bool blast = false;
  for (int i = 0; i < n; i++) blast |= strcmp(MOVE_TBL[m[i]].name, "Fire Blast") == 0;
  CHECK(blast);
}

TEST(moves, bumpy_tiene_sus_propios_movimientos) {
  uint8_t m[4];
  uint8_t n = movesFor(252, 1, m);
  bool cozy = false;
  for (int i = 0; i < n; i++) cozy |= strcmp(MOVE_TBL[m[i]].name, "Cozy Ember") == 0;
  CHECK(cozy);
  CHECK_EQ(newMoveBetween(253, 35, 36), (int)88);  // Blazing Ram al 36
  CHECK_STREQ(MOVE_TBL[newMoveBetween(254, 40, 60)].name, "Inferno Stampede");
  CHECK_EQ(newMoveBetween(252, 1, 1), -1);
}

TEST(moves, los_tipos_de_las_especies_son_validos) {
  for (int16_t d = 0; d <= DEX_COUNT; d++) CHECK(DEX_TYPE[d] < NUM_TYPES);
  CHECK_EQ((int)DEX_TYPE[4], (int)TY_FUEGO);
  CHECK_EQ((int)DEX_TYPE[252], (int)TY_FUEGO);
}

TEST(battle, la_tabla_de_tipos_es_la_de_los_juegos) {
  CHECK_EQ((int)typeEff(TY_FUEGO, TY_PLANTA), 4);
  CHECK_EQ((int)typeEff(TY_AGUA, TY_FUEGO), 4);
  CHECK_EQ((int)typeEff(TY_FUEGO, TY_AGUA), 1);
  CHECK_EQ((int)typeEff(TY_NORMAL, TY_FANTASMA), 0);
  CHECK_EQ((int)typeEff(TY_ELECTRICO, TY_TIERRA), 0);
  CHECK_EQ((int)typeEff(TY_PSIQUICO, TY_SINIESTRO), 0);
  CHECK_EQ((int)typeEff(TY_NORMAL, TY_NORMAL), 2);
}

TEST(battle, el_dano_premia_la_eficacia) {
  Fighter a, d1, d2;
  fighterWild(4, 30, false, a);   // CHARMANDER 30
  fighterWild(1, 30, false, d1);  // BULBASAUR (planta)
  fighterWild(7, 30, false, d2);  // SQUIRTLE (agua)
  uint8_t ember = 7;
  CHECK_STREQ(MOVE_TBL[ember].name, "Ember");
  CHECK(baseDamage(a, d1, ember) > baseDamage(a, d2, ember) * 3);
}

TEST(battle, un_combate_siempre_termina) {
  for (int seed = 1; seed <= 40; seed++) {
    randomSeed(seed);
    Fighter pet, foe;
    fighterWild(1 + seed % 251, 20 + seed, false, pet);
    pet.isPet = true;
    fighterWild(pickWild(20 + seed, seed % 10 == 0), 20 + seed, seed % 10 == 0, foe);
    int turns = 0;
    while (pet.hp && foe.hp && turns < 200) {
      BattleTurn t = battleTurn(pet, foe, (uint8_t)(turns % pet.nMoves));
      CHECK(t.n >= 1 && t.n <= 2);
      for (int i = 0; i < t.n; i++) {
        CHECK(t.hit[i].move < NUM_MOVES);
        CHECK(t.hit[i].eff <= 4);
      }
      turns++;
    }
    CHECK_MSG(turns < 200, "el combate no termina");
    CHECK(pet.hp <= pet.maxHp && foe.hp <= foe.maxHp);
  }
}

TEST(battle, el_amuleto_salva_un_ko) {
  Fighter pet, foe;
  fighterWild(129, 5, false, pet);   // MAGIKARP debil
  pet.isPet = true;
  pet.charm = true;
  fighterWild(150, 80, false, foe);  // MEWTWO 80
  BattleTurn t = battleTurn(pet, foe, 0);
  bool saved = false;
  for (int i = 0; i < t.n; i++) saved |= t.hit[i].charmSaved;
  if (saved) CHECK_EQ(pet.hp, (uint16_t)1);
  CHECK(!pet.charm || pet.hp > 0);
}

TEST(battle, el_rival_salvaje_existe_a_ese_nivel) {
  for (int seed = 1; seed <= 100; seed++) {
    randomSeed(seed);
    uint16_t lv = 2 + seed % 60;
    int16_t d = pickWild(lv, false);
    CHECK_RANGE(d, (int16_t)1, (int16_t)251);
    CHECK(DEX_MIN_LV[d] <= lv);
    CHECK_MSG(DEX_TBL[d].rarity != R_LEGENDARIO, "legendario fuera de un jefe");
  }
}

TEST(battle, recompensas_distintas_y_validas) {
  for (int seed = 1; seed <= 50; seed++) {
    randomSeed(seed);
    uint8_t r[3];
    rewardChoices(seed, r);
    for (int i = 0; i < 3; i++) CHECK(r[i] < RW_COUNT);
    CHECK(r[0] != r[1] && r[1] != r[2] && r[0] != r[2]);
  }
  Fighter f;
  fighterWild(1, 10, false, f);
  f.hp = 1;
  applyReward(f, RW_FULL);
  CHECK_EQ(f.hp, f.maxHp);
  for (int i = 0; i < 6; i++) applyReward(f, RW_ATK);
  CHECK_EQ((int)f.atkStage, 3);
}

TEST(battle, las_oleadas_suben_y_cada_diez_hay_jefe) {
  CHECK(isBossWave(10) && isBossWave(20) && !isBossWave(9) && !isBossWave(0));
  CHECK(waveFoeLevel(30, 20) > waveFoeLevel(30, 2));
  // curva suave: las primeras oleadas van bien por debajo de tu nivel
  CHECK(waveFoeLevel(30, 1) <= 22);
  CHECK(waveFoeLevel(30, 9) < 30);
}

TEST(battle, superar_una_oleada_cura_un_poco) {
  Fighter f;
  fighterWild(1, 20, false, f);
  f.hp = 1;
  waveClearedHeal(f, 3);
  CHECK_EQ(f.hp, (uint16_t)(1 + f.maxHp / 4));
  f.hp = 1;
  waveClearedHeal(f, 10);  // antes del jefe: la mitad
  CHECK_EQ(f.hp, (uint16_t)(1 + f.maxHp / 2));
  f.hp = f.maxHp;
  waveClearedHeal(f, 4);
  CHECK_EQ(f.hp, f.maxHp);
}

// simulacion: una mascota media (nivel 20, buen cuidado, eligiendo su mejor
// movimiento y cogiendo pociones) tiene que pasar de la oleada 5 casi siempre
TEST(battle, la_aventura_no_es_un_muro_al_empezar) {
  int reached5 = 0;
  for (int seed = 1; seed <= 60; seed++) {
    randomSeed(seed);
    Fighter pet;
    fighterWild(5, 20, false, pet);  // CHARMELEON 20
    pet.isPet = true;
    uint16_t wave = 1;
    while (pet.hp && wave < 30) {
      Fighter foe;
      int turns = 0;
      fighterWild(pickWild(waveFoeLevel(20, wave), isBossWave(wave), waveMaxBst(5, wave)), waveFoeLevel(20, wave), isBossWave(wave), foe);
      while (pet.hp && foe.hp) {
        uint8_t best = 0;
        uint16_t bd = 0;
        for (uint8_t i = 0; i < pet.nMoves; i++) {
          uint16_t d = baseDamage(pet, foe, pet.moves[i]);
          if (d > bd) { bd = d; best = i; }
        }
        battleTurn(pet, foe, best);
        if (++turns > 300) break;
      }
      if (!pet.hp) break;
      wave++;
      waveClearedHeal(pet, wave);
      applyReward(pet, RW_POTION);
    }
    if (wave > 5) reached5++;
  }
  // sin entrenar ni elegir mejoras (solo pociones): al menos 2 de cada 3 partidas
  CHECK_MSG(reached5 >= 40, "demasiado dificil: pocas partidas pasan de la oleada 5");
}

TEST(petbattle, el_cuidado_cuenta_en_combate) {
  Pet p;
  makeHatched(p, 4);
  p.ageMinutes = 20 * 60;
  Fighter good, bad;
  p.fullness = 90; p.energy = 90; p.joy = 90;
  fighterFromPet(p, good);
  p.fullness = 10; p.energy = 10; p.joy = 10;
  fighterFromPet(p, bad);
  CHECK(good.careDmgPct > bad.careDmgPct);
  CHECK(good.critOdds < bad.critOdds);
  CHECK(good.spe > bad.spe);
}

TEST(petbattle, ganar_da_racha_xp_y_alegria_y_solo_una_vez_al_dia) {
  Pet p;
  makeHatched(p, 4);
  p.energy = 100;
  p.syncClock(1796680000);  // con reloj: hay limite diario
  CHECK(p.canDailyBattle());
  uint16_t lv = p.level();
  p.dailyBattleResult(true);
  CHECK_EQ(p.winStreak, (uint16_t)1);
  CHECK_EQ(p.battleWins, (uint16_t)1);
  CHECK(p.level() > lv);  // +60 min de XP
  CHECK(!p.canDailyBattle());
}

TEST(petbattle, la_xp_no_acorta_la_vida) {
  Pet p;
  makeHatched(p, 4);
  uint32_t age = p.ageMinutes;
  p.addXp(600);
  CHECK_EQ(p.ageMinutes, age);
  CHECK(p.level() >= 11);
}

TEST(petbattle, medalla_de_aventura_al_llegar_a_la_oleada_10) {
  Pet p;
  makeHatched(p, 4);
  p.adventureResult(9);
  CHECK(!p.hasMedal(MED_ADVENTURE));
  p.adventureResult(10);
  CHECK(p.hasMedal(MED_ADVENTURE));
  CHECK_EQ(p.advBest, (uint16_t)10);
}

TEST(donut, solo_la_linea_de_bumpy_los_adora) {
  Pet p;
  makeHatched(p, 252);
  CHECK(p.lovesDonuts());
  p.fullness = 20; p.joy = 20;
  p.feedDonut();
  CHECK_EQ(p.fullness, (uint8_t)50);
  CHECK(p.showDonutLove());
  Pet q;
  makeHatched(q, 4);
  CHECK(!q.lovesDonuts());
}

TEST(memory, la_secuencia_crece_y_un_fallo_acaba) {
  randomSeed(3);
  MemGame g;
  g.start();
  CHECK_EQ(g.len, (uint8_t)1);
  CHECK_EQ((int)g.tap(g.seq[0]), 2);  // ronda 1 completa
  CHECK_EQ(g.len, (uint8_t)2);
  CHECK_EQ(g.rounds(), (uint16_t)1);
  CHECK_EQ((int)g.tap(g.seq[0]), 1);
  CHECK_EQ((int)g.tap((uint8_t)((g.seq[1] + 1) % 4)), 0);  // fallo
  CHECK(g.over);
  CHECK_EQ(g.rounds(), (uint16_t)1);
}

TEST(memory, el_premio_entrena_la_defensa_y_guarda_record) {
  Pet p;
  makeHatched(p, 4);
  uint8_t g = p.memoryResult(8);
  CHECK_EQ((int)g, 4);
  CHECK_EQ(p.memHi, (uint16_t)8);
}

// Tests de la coleccion de Navidad: Santuario, Guarderia, huevos y buzon.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../collection.h"
#include "../dex.h"
#include <string.h>

static const uint32_t T0 = 1000u * 86400;

static void hatchedPet(Pet &p) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
}

static Collection *gCol = nullptr;
static void retireToCol(const PetRecord &r) { gCol->addToSanctuary(r); }

TEST(collection, huevo_no_avanza_apagado) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  p.syncClock(T0);
  CHECK(p.isEgg());
  p.syncClock(T0 + 600 * 60);  // 10 h apagado
  CHECK_MSG(p.isEgg(), "el huevo no debe eclosionar con la placa apagada");
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

TEST(collection, registro_ida_y_vuelta) {
  Pet p;
  hatchedPet(p);
  p.trAtk = 42; p.bond = 77; p.ageMinutes = 5000; p.xpBonus = 300;
  p.rename("Biscuit");
  PetRecord r;
  p.toRecord(r);
  CHECK_EQ(r.species, (int16_t)4);
  CHECK_EQ(r.trAtk, (uint8_t)42);
  CHECK(strcmp(r.nick, "Biscuit") == 0);
  Pet q;
  hatchedPet(q);
  q.fromRecord(r);
  CHECK_EQ(q.speciesId, (int16_t)4);
  CHECK_EQ(q.bond, (uint8_t)77);
  CHECK_EQ(q.ageMinutes, (uint32_t)5000);
  CHECK_EQ(q.level(), p.level());
  CHECK(strcmp(q.nick, "Biscuit") == 0);
  CHECK(!q.wantFarewellButton());  // no se despide nada mas volver
}

TEST(collection, primero_es_fundador) {
  Pet p;
  hatchedPet(p);
  CHECK(p.recFlags & PR_FOUNDER);
  CHECK(p.trait < TRAIT_COUNT);
}

TEST(collection, despedida_va_al_santuario) {
  Pet p;
  hatchedPet(p);
  Collection c;
  c.begin();
  c.reset();
  gCol = &c;
  p.onRetire = retireToCol;
  p.startFarewell();
  mockAdvanceMillis(CEREMONY_MS + 10);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK_EQ(c.sanctN, (uint8_t)1);
  CHECK_EQ(c.sanct[0].species, (int16_t)4);
  CHECK(c.sanct[0].flags & PR_FOUNDER);
  // la escapada por abandono tampoco se pierde: se queda con Nurse El, sin vinculo
  Pet q;
  hatchedPet(q);
  q.bond = 80;
  q.onRetire = retireToCol;
  q.startRunaway();
  mockAdvanceMillis(CEREMONY_MS + 10);
  q.update(millis());
  CHECK_EQ(c.sanctN, (uint8_t)2);
  CHECK_EQ(c.sanct[1].bond, (uint8_t)0);
  CHECK_EQ(q.ranAwaySpecies, (int16_t)4);
  gCol = nullptr;
}

TEST(collection, santuario_persiste) {
  mockNvsReset();
  Collection c;
  c.begin();
  PetRecord r;
  newbornRecord(25, true, 77, r);
  CHECK(c.addToSanctuary(r));
  Collection d;
  d.begin();
  CHECK_EQ(d.sanctN, (uint8_t)1);
  CHECK_EQ(d.sanct[0].species, (int16_t)25);
  CHECK(d.sanct[0].flags & PR_SHINY);
  PetRecord out;
  CHECK(d.takeFromSanctuary(0, out));
  CHECK_EQ(d.sanctN, (uint8_t)0);
  CHECK(!d.takeFromSanctuary(0, out));
}

TEST(collection, guarderia_incuba_en_tiempo_real) {
  mockNvsReset();
  Collection c;
  c.begin();
  CHECK(c.addEgg(16, false, EGG_COMMON));
  CHECK(c.addEgg(19, false, EGG_RARE));
  CHECK(c.addEgg(21, false, EGG_COMMON));
  CHECK_EQ(c.firstStoredEgg(), (int8_t)0);
  CHECK(c.incubate(0, T0));
  CHECK(c.incubate(1, T0));
  CHECK(!c.incubate(2, T0));  // solo 2 incubadoras
  CHECK_EQ(c.eggMinutesLeft(0, T0), (uint32_t)360);
  CHECK(!c.eggReady(0, T0 + 359 * 60));
  CHECK(c.eggReady(0, T0 + 360 * 60));
  CHECK(!c.eggReady(1, T0 + 360 * 60));  // la rara tarda 24 h
  // reloj hacia atras: no cuenta nada
  CHECK_EQ(c.eggMinutesLeft(0, T0 - 5000), (uint32_t)360);
  PetRecord r;
  CHECK(c.hatchEgg(0, T0 + 360 * 60, 1000, r));
  CHECK_EQ(r.species, (int16_t)16);
  CHECK_EQ(c.eggN, (uint8_t)2);
  CHECK_EQ(c.sanctN, (uint8_t)1);
  CHECK_EQ(c.hatched, (uint16_t)1);
  CHECK(c.events & EV_NURSERY_HATCH);
  CHECK(c.incubate(c.firstStoredEgg(), T0 + 400 * 60));  // incubadora libre
}

TEST(collection, abrigar_ahorra_tiempo_con_tope) {
  mockNvsReset();
  Collection c;
  c.begin();
  c.addEgg(16, false, EGG_COMMON);
  c.incubate(0, T0);
  CHECK(c.warmEgg(0, T0 + 60));
  CHECK(!c.warmEgg(0, T0 + 120));  // enfriamiento
  CHECK_EQ(c.eggMinutesLeft(0, T0 + 60), (uint32_t)(360 - WARM_MINUTES - 1));
  uint32_t t = T0 + 60;
  int n = 1;
  while (c.warmEgg(0, t += WARM_COOLDOWN_S)) n++;
  CHECK_EQ(n, WARM_CAP_MIN / WARM_MINUTES);
}

TEST(collection, guarderia_llena) {
  mockNvsReset();
  Collection c;
  c.begin();
  for (int i = 0; i < NURSERY_MAX; i++) CHECK(c.addEgg(16, false, EGG_COMMON));
  CHECK(c.nurseryFull());
  CHECK(!c.addEgg(16, false, EGG_COMMON));
}

TEST(collection, probabilidad_huevo_diario_con_piedad) {
  uint8_t pity = 0;
  mockForceRandom(99);  // siempre falla la tirada
  for (int i = 0; i < 20; i++) CHECK(!dailyEggDrop(pity));
  mockForceRandom(74);  // 74 < 75: el tope de 75% acierta
  CHECK(dailyEggDrop(pity));
  CHECK_EQ(pity, (uint8_t)0);
  mockForceRandom(30);  // 30 >= 25: sin piedad falla
  CHECK(!dailyEggDrop(pity));
  CHECK_EQ(pity, (uint8_t)1);
  CHECK(dailyEggDrop(pity));  // 30 < 35
  mockClearForcedRandom();
}

TEST(collection, probabilidad_jefes) {
  CHECK_EQ(bossEggChance(5), (uint8_t)0);
  CHECK_EQ(bossEggChance(10), (uint8_t)15);
  CHECK_EQ(bossEggChance(20), (uint8_t)25);
  CHECK_EQ(bossEggChance(40), (uint8_t)45);
  CHECK_EQ(bossEggChance(50), (uint8_t)50);
  CHECK_EQ(bossEggChance(90), (uint8_t)50);
  CHECK_EQ(bossEggChance(15), (uint8_t)0);
}

TEST(collection, especie_segun_rareza) {
  Pet p;
  hatchedPet(p);
  for (int i = 0; i < 300; i++) {
    for (uint8_t t = 0; t < EGG_TIERS; t++) {
      int16_t d = pickEggSpeciesForTier(t, p);
      CHECK(d >= 1 && d <= DEX_COUNT);
      uint8_t r = DEX_TBL[d].rarity;
      if (t == EGG_LEGEND) CHECK_EQ(r, (uint8_t)R_LEGENDARIO);
      else if (t == EGG_RARE) CHECK_EQ(r, (uint8_t)R_RARO);
      else CHECK_EQ(r, (uint8_t)R_COMUN);
    }
  }
}

TEST(collection, buzon) {
  mockNvsReset();
  Collection c;
  c.begin();
  CHECK(c.deliver(0x1234, 10));
  CHECK(!c.deliver(0x1234, 11));  // la misma carta solo una vez
  CHECK_EQ(c.unreadCount(), (uint8_t)1);
  c.mail[0].read = 1;
  c.save();
  Collection d;
  d.begin();
  CHECK_EQ(d.unreadCount(), (uint8_t)0);
  CHECK(d.hasMail(0x1234));
  d.reset();
  CHECK_EQ(d.mailN, (uint8_t)0);
}

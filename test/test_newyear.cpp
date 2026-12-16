// Tests de la actualizacion de Año Nuevo: monedas, tienda y expediciones.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../collection.h"
#include "../newyear.h"
#include <string.h>

static const uint32_t T0 = 1000u * 86400;

static void freshPet(Pet &p) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
}

TEST(newyear, cerrado_hasta_el_1_de_enero) {
  mockNvsReset();
  Town t;
  t.begin();
  CHECK(!t.checkUnlock(2026));
  CHECK_EQ(t.earn(CO_DAILY_WIN, 25, 10), (uint16_t)25);  // se ahorra desde Navidad
  CHECK(t.checkUnlock(2027));
  CHECK_EQ(t.coins, (uint32_t)NY_GIFT_COINS + 25);
  CHECK(!t.checkUnlock(2027));  // el regalo solo una vez
  Town u;
  u.begin();
  CHECK(u.open());
  CHECK_EQ(u.coins, (uint32_t)NY_GIFT_COINS + 25);
}

TEST(newyear, forzado_para_probar) {
  mockNvsReset();
  Town t;
  t.begin();
  t.forced = true;
  CHECK(t.checkUnlock(2026));
}

TEST(newyear, tope_de_cuidados_y_login_diario) {
  mockNvsReset();
  Town t;
  t.begin();
  t.checkUnlock(2027);
  uint32_t c0 = t.coins;
  int got = 0;
  for (int i = 0; i < 40; i++) got += t.earn(CO_CARE, 2, 5);
  CHECK_EQ(got, CARE_COIN_CAP);
  CHECK_EQ(t.earn(CO_CARE, 2, 6), (uint16_t)2);  // dia nuevo
  CHECK_EQ(t.earn(CO_LOGIN, 15, 6), (uint16_t)15);
  CHECK_EQ(t.earn(CO_LOGIN, 15, 6), (uint16_t)0);
  CHECK_EQ(t.coins, c0 + CARE_COIN_CAP + 2 + 15);
}

TEST(newyear, comprar_golosina_y_decoracion) {
  Pet p;
  freshPet(p);
  Collection c;
  c.begin();
  Town t;
  t.begin();
  t.checkUnlock(2027);
  p.joy = 50;
  CHECK_EQ(t.buy(0, p, c), (uint8_t)0);  // Poffin
  CHECK_EQ(p.joy, (uint8_t)75);
  CHECK_EQ(t.coins, (uint32_t)(NY_GIFT_COINS - 30));
  CHECK_EQ(t.buy(6, p, c), (uint8_t)0);  // arbol: se coloca solo
  CHECK(t.owns(6));
  CHECK_EQ(t.placed[DS_LEFT], (uint8_t)6);
  CHECK_EQ(t.buy(6, p, c), (uint8_t)2);  // ya lo tiene
  CHECK_EQ(t.buy(4, p, c), (uint8_t)1);  // Rare Candy: sin dinero (70 < 300)
  t.place(6);
  CHECK_EQ(t.placed[DS_LEFT], (uint8_t)DECOR_NONE);
  t.place(6);
  CHECK_EQ(t.placed[DS_LEFT], (uint8_t)6);
  t.place(7);  // no lo tiene: nada
  CHECK_EQ(t.placed[DS_RIGHT], (uint8_t)DECOR_NONE);
}

TEST(newyear, huevo_de_la_suerte) {
  Pet p;
  freshPet(p);
  Collection c;
  c.begin();
  Town t;
  t.begin();
  t.checkUnlock(2027);
  CHECK_EQ(t.buy(5, p, c), (uint8_t)0);
  CHECK_EQ(c.eggN, (uint8_t)1);
  CHECK(c.eggs[0].tier <= EGG_UNCOMMON);
  for (int i = 1; i < NURSERY_MAX; i++) c.addEgg(16, false, EGG_COMMON);
  t.coins = 1000;
  CHECK_EQ(t.buy(5, p, c), (uint8_t)3);  // Guarderia llena
}

TEST(newyear, catalogo_coherente) {
  for (int i = 0; i < SHOP_COUNT; i++) {
    CHECK(SHOP[i].price > 0);
    CHECK(strlen(SHOP[i].name) <= 16);
    CHECK(strlen(SHOP[i].blurb) <= 24);
    if (SHOP[i].kind == IT_DECOR) CHECK(SHOP[i].slot < DS_COUNT);
  }
  for (int i = 0; i < 5; i++) CHECK_EQ(SHOP[i].kind, (uint8_t)IT_TREAT);  // las de expedicion
}

TEST(newyear, expedicion_completa) {
  Pet p;
  freshPet(p);
  Collection c;
  c.begin();
  Town t;
  t.begin();
  CHECK(!t.startExplore(0, 0, T0, c));  // cerrado
  t.checkUnlock(2027);
  PetRecord r;
  newbornRecord(25, false, 10, r);
  strcpy(r.nick, "Sparky");
  c.addToSanctuary(r);
  CHECK(t.startExplore(0, 1, T0, c));
  CHECK_EQ(c.sanctN, (uint8_t)0);  // se ha ido de viaje
  CHECK(!t.startExplore(0, 0, T0, c));  // solo una a la vez
  CHECK_EQ(t.exploreMinutesLeft(T0 + 30 * 60), (uint32_t)30);
  ExploreResult res;
  CHECK(!t.finishExplore(T0 + 59 * 60, 11, c, p, res));
  uint32_t before = t.coins;
  CHECK(t.finishExplore(T0 + 60 * 60, 11, c, p, res));
  CHECK(!t.exploring());
  CHECK_EQ(c.sanctN, (uint8_t)1);
  CHECK(c.sanct[0].flags & PR_NEW);
  CHECK(c.sanct[0].xpBonus >= 30);
  CHECK(res.coins >= PLACES[1].coinsMin);
  CHECK_EQ(t.coins, before + res.coins);
  CHECK(strstr(res.story[0], "Sparky") != nullptr);
  for (int i = 0; i < 3; i++) CHECK(strlen(res.story[i]) > 10);
}

TEST(newyear, expedicion_persiste_al_reiniciar) {
  mockNvsReset();
  Collection c;
  c.begin();
  Town t;
  t.begin();
  t.checkUnlock(2027);
  PetRecord r;
  newbornRecord(1, true, 10, r);
  c.addToSanctuary(r);
  CHECK(t.startExplore(0, 4, T0, c));
  Town u;
  u.begin();
  CHECK(u.exploring());
  CHECK_EQ(u.exp.who.species, (int16_t)1);
  CHECK_EQ(u.exploreMinutesLeft(T0), (uint32_t)480);
  u.reset();
  CHECK(!u.exploring());
  CHECK(!u.open());
}

TEST(newyear, golosina_guardada) {
  Pet p;
  freshPet(p);
  Town t;
  t.begin();
  t.treats[2] = 1;
  p.energy = 10;
  CHECK(t.useTreat(2, p));
  CHECK_EQ(p.energy, (uint8_t)45);
  CHECK(!t.useTreat(2, p));
}

TEST(newyear, despensa_mercado_cesta_y_rescate) {
  mockNvsReset();
  Town t;
  t.begin();
  CHECK_EQ(t.food[0], (uint8_t)10);  // se empieza con comida
  CHECK(t.useFood(0));
  CHECK_EQ(t.food[0], (uint8_t)9);
  t.coins = 0;
  CHECK(!t.buyFood(0));  // sin monedas no se compra
  t.coins = 20;
  CHECK(t.buyFood(1));
  CHECK_EQ(t.coins, (uint32_t)(20 - FOOD_PRICE[1]));
  // la cesta diaria: una vez al dia y gratis
  uint8_t before = t.food[0];
  CHECK(t.dailyBasket(100));
  CHECK(!t.dailyBasket(100));
  CHECK_EQ(t.food[0], (uint8_t)(before + BASKET_RED));
  CHECK(t.dailyBasket(101));
  // sin bayas y con hambre: rescate, pero no mas de una vez cada 4 h
  t.food[0] = t.food[1] = t.food[2] = 0;
  CHECK(!t.rescueFood(1000000, 60));  // no tiene hambre
  CHECK(t.rescueFood(1000000, 10));
  CHECK_EQ(t.food[0], (uint8_t)3);
  t.food[0] = 0;
  CHECK(!t.rescueFood(1000000 + 3600, 10));
  CHECK(t.rescueFood(1000000 + RESCUE_SECS, 10));
  Town u;
  u.begin();
  CHECK_EQ(u.food[0], (uint8_t)3);  // la despensa se guarda
}

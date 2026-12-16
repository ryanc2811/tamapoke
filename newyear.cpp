#include "newyear.h"
#include "dex.h"
#include "pet.h"
#include <string.h>

// clang-format off
const ShopItem SHOP[SHOP_COUNT] = {
  // golosinas (se dan al compañero al comprarlas)
  { "Poffin",        "+25 joy",               30,  IT_TREAT, 0,        0, 25,  0,   0, 0 },
  { "Berry Cake",    "+30 food, +10 joy",     40,  IT_TREAT, 0,       30, 10,  0,   0, 0 },
  { "Cosy Tea",      "+35 energy",            40,  IT_TREAT, 0,        0,  0, 35,   0, 0 },
  { "Bubble Bath",   "Squeaky clean",         30,  IT_TREAT, 0,        0,  5,  0, 100, 0 },
  { "Rare Candy",    "+1 level",             300,  IT_TREAT, 0,        5,  5,  0,   0, 60 },
  { "Lucky Egg",     "An egg for the Nursery", 200, IT_EGG,  0,        0,  0,  0,   0, 0 },
  // decoracion para la casa (se ve en la pantalla principal)
  { "Xmas Tree",     "Twinkly corner tree",  150,  IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  { "Snowman",       "Never melts",          120,  IT_DECOR, DS_RIGHT, 0, 0, 0, 0, 0 },
  { "Potted Plant",  "A leafy friend",        80,  IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  { "Floor Lamp",    "Warm evening glow",    100,  IT_DECOR, DS_RIGHT, 0, 0, 0, 0, 0 },
  { "Fairy Lights",  "Strung across the top", 100, IT_DECOR, DS_WALL,  0, 0, 0, 0, 0 },
  { "New Year Banner", "Happy 2027!",        60,  IT_DECOR, DS_WALL,  0, 0, 0, 0, 0 },
  { "Love Rug",      "Heart rug to nap on",  120,  IT_DECOR, DS_FLOOR, 0, 0, 0, 0, 0 },
  { "Snow Rug",      "Fluffy and white",      90,  IT_DECOR, DS_FLOOR, 0, 0, 0, 0, 0 },
  { "Bookshelf",     "Full of picture books", 140, IT_DECOR, DS_RIGHT, 0, 0, 0, 0, 0 },
  { "Gift Pile",     "Presents for everyone", 110, IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  // muebles
  { "Armchair",      "Big and squishy",      130,  IT_DECOR, DS_RIGHT, 0, 0, 0, 0, 0 },
  { "Pet Bed",       "Round and cosy",       100,  IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  { "Toy Chest",     "Full of surprises",     90,  IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  { "Fireplace",     "Crackling and warm",   180,  IT_DECOR, DS_RIGHT, 0, 0, 0, 0, 0 },
  { "Fish Tank",     "Bubbles all day",      160,  IT_DECOR, DS_LEFT,  0, 0, 0, 0, 0 },
  // fondos (sustituyen el paisaje)
  { "Cosy Room",     "A room of your own",   150,  IT_PAPER, DS_PAPER, 0, 0, 0, 0, 0 },
  { "Starry Night",  "Stars all day long",   170,  IT_PAPER, DS_PAPER, 0, 0, 0, 0, 0 },
  { "Candy Land",    "Sweet pink hills",     170,  IT_PAPER, DS_PAPER, 0, 0, 0, 0, 0 },
  { "Snow Globe",    "Always snowing",       160,  IT_PAPER, DS_PAPER, 0, 0, 0, 0, 0 },
  { "Sunset Beach",  "Waves and palm trees", 160,  IT_PAPER, DS_PAPER, 0, 0, 0, 0, 0 },
  // accesorios (se los pone el compañero)
  { "Santa Hat",     "Ho ho ho!",             90,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  { "Party Hat",     "Every day's a party",   70,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  { "Pink Bow",      "Cute as a button",      60,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  { "Flower Crown",  "Fresh from the garden", 80,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  { "Gold Crown",    "Royalty",              250,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  { "Bobble Hat",    "Warm ears",             70,  IT_ACC,   0,        0, 0, 0, 0, 0 },
  // juguetes (modo jugar)
  { "Squeaky Duck",  "A new toy to play with", 60, IT_TOY,   2,        0, 0, 0, 0, 0 },
  { "Yarn Ball",     "A new toy to play with", 60, IT_TOY,   3,        0, 0, 0, 0, 0 },
};

const char *const WEATHER_NAMES[W_COUNT] = { "Sunny", "Cloudy", "Rainy", "Snowy" };
const uint8_t SEED_PRICE[SEED_KINDS] = { 10, 15, 15 };
const char *const CONTEST_NAMES[CT_COUNT] = { "Cuteness", "Cleverness", "Speed", "Strength", "Style" };
const uint8_t CONTEST_PRIZE[4] = { 50, 25, 12, 5 };

const char *const FOOD_NAMES[FOOD_KINDS] = { "Red berry", "Blue berry", "Green berry", "Candy", "Donut" };
const uint8_t FOOD_PRICE[FOOD_KINDS] = { 5, 8, 8, 12, 20 };

const Place PLACES[PLACE_COUNT] = {
  { "Berry Meadow",   30,  5,  10,  25 },
  { "Sandy Beach",    60, 10,  20,  45 },
  { "Snowy Hill",    120, 15,  40,  80 },
  { "Crystal Cave",  240, 25,  80, 150 },
  { "Starlit Peak",  480, 40, 160, 300 },
};
// clang-format on

void Town::begin() {
  prefs.begin("tpny", false);
  coins = prefs.getUInt("coin", 0);
  totalEarned = prefs.getUInt("tot", 0);
  careDay = prefs.getUInt("cday", 0);
  careToday = prefs.getUChar("ctod", 0);
  loginDay = prefs.getUInt("lday", 0);
  ownedDecor = prefs.getUInt("own", 0);
  prefs.getBytes("plc", placed, sizeof(placed));  // 4 huecos antes de los fondos: el 5o queda vacio
  wear = prefs.getUChar("wear", DECOR_NONE);
  stockDay = prefs.getUInt("stkd", 0);
  stockN = prefs.getUChar("stkn", 0);
  prefs.getBytes("stk", stock, sizeof(stock));
  if (prefs.isKey("plot")) prefs.getBytes("plot", plots, sizeof(plots));
  if (prefs.isKey("seed")) prefs.getBytes("seed", seeds, sizeof(seeds));
  contestDay = prefs.getUInt("ctd", 0);
  prefs.getBytes("rib", ribbons, sizeof(ribbons));
  prefs.getBytes("trt", treats, sizeof(treats));
  toys = prefs.getUChar("toys", 0x03);
  if (prefs.isKey("food")) prefs.getBytes("food", food, sizeof(food));
  basketDay = prefs.getUInt("bskt", 0);
  lastRescue = prefs.getUInt("resc", 0);
  unlocked = prefs.getBool("open", false);
  forced = prefs.getBool("forc", false);
  Expedition tmp;
  if (prefs.isKey("exp") && prefs.getBytes("exp", &tmp, sizeof(tmp)) == sizeof(tmp)) exp = tmp;
}

void Town::save() {
  prefs.putUInt("coin", coins);
  prefs.putUInt("tot", totalEarned);
  prefs.putUInt("cday", careDay);
  prefs.putUChar("ctod", careToday);
  prefs.putUInt("lday", loginDay);
  prefs.putUInt("own", ownedDecor);
  prefs.putBytes("plc", placed, sizeof(placed));
  prefs.putUChar("wear", wear);
  prefs.putUInt("stkd", stockDay);
  prefs.putUChar("stkn", stockN);
  prefs.putBytes("stk", stock, sizeof(stock));
  prefs.putBytes("plot", plots, sizeof(plots));
  prefs.putBytes("seed", seeds, sizeof(seeds));
  prefs.putUInt("ctd", contestDay);
  prefs.putBytes("rib", ribbons, sizeof(ribbons));
  prefs.putBytes("trt", treats, sizeof(treats));
  prefs.putUChar("toys", toys);
  prefs.putBytes("food", food, sizeof(food));
  prefs.putUInt("bskt", basketDay);
  prefs.putUInt("resc", lastRescue);
  prefs.putBool("open", unlocked);
  prefs.putBool("forc", forced);
  prefs.putBytes("exp", &exp, sizeof(exp));
}

void Town::reset() {
  prefs.clear();
  coins = totalEarned = 0;
  careDay = loginDay = 0;
  careToday = 0;
  ownedDecor = 0;
  memset(placed, DECOR_NONE, sizeof(placed));
  wear = DECOR_NONE;
  stockDay = 0;
  stockN = 0;
  memset(stock, DECOR_NONE, sizeof(stock));
  for (auto &p : plots) p = Plot();
  seeds[0] = 3; seeds[1] = 1; seeds[2] = 1;
  contestDay = 0;
  memset(ribbons, 0, sizeof(ribbons));
  memset(treats, 0, sizeof(treats));
  unlocked = forced = false;
  toys = 0x03;
  static const uint8_t START[FOOD_KINDS] = { 10, 3, 3, 2, 2 };
  memcpy(food, START, sizeof(food));
  basketDay = 0;
  lastRescue = 0;
  exp = Expedition();
}

bool Town::checkUnlock(uint16_t year) {
  if (unlocked) return false;
  if (year < NY_YEAR && !forced) return false;
  unlocked = true;
  coins += NY_GIFT_COINS;
  save();
  return true;
}

uint16_t Town::earn(uint8_t source, uint16_t amount, uint32_t today) {
  if (!amount) return 0;  // las monedas se ganan desde Navidad; la Tienda abre en Año Nuevo
  if (source == CO_CARE) {
    if (careDay != today) { careDay = today; careToday = 0; }
    if (careToday >= CARE_COIN_CAP) return 0;
    if (careToday + amount > CARE_COIN_CAP) amount = CARE_COIN_CAP - careToday;
    careToday += amount;
  }
  if (source == CO_LOGIN) {
    if (loginDay == today) return 0;
    loginDay = today;
  }
  if (coins + amount > COIN_MAX) amount = coins >= COIN_MAX ? 0 : COIN_MAX - coins;
  coins += amount;
  totalEarned += amount;
  save();
  return amount;
}

bool Town::spend(uint16_t amount) {
  if (coins < amount) return false;
  coins -= amount;
  save();
  return true;
}

uint8_t Town::buy(uint8_t item, Pet &pet, Collection &col) {
  if (item >= SHOP_COUNT) return 4;
  const ShopItem &it = SHOP[item];
  if (item >= SHOP_FIRST_COLLECT && !inStock(item)) return 4;  // solo lo del escaparate de hoy
  if (it.kind != IT_TREAT && it.kind != IT_EGG && owns(item)) return 2;
  if (it.kind == IT_EGG && col.nurseryFull()) return 3;
  if (it.kind == IT_TREAT && (pet.isEgg() || pet.ceremony != CER_NONE)) return 4;
  uint16_t price = priceOf(item);
  if (coins < price) return 1;
  coins -= price;
  if (it.kind == IT_TOY) {
    toys |= 1 << it.slot;
  } else if (it.kind == IT_ACC) {
    ownedDecor |= 1UL << item;
    wear = item;  // se lo pone enseguida
  } else if (it.kind == IT_DECOR || it.kind == IT_PAPER) {
    ownedDecor |= 1UL << item;
    if (placed[it.slot] == DECOR_NONE || it.kind == IT_PAPER) placed[it.slot] = item;  // se coloca solo
  } else if (it.kind == IT_EGG) {
    uint8_t tier = random(100) < 70 ? EGG_COMMON : EGG_UNCOMMON;
    col.addEgg(pickEggSpeciesForTier(tier, pet), rollShiny(col.shinyCharm()), tier);
  } else {
    pet.applyBoost(it.full, it.joy, it.ene, it.hyg);
    if (it.xpMin) pet.addXp(it.xpMin);
  }
  save();
  return 0;
}

bool Town::useTreat(uint8_t item, Pet &pet) {
  if (item >= SHOP_COUNT || !treats[item] || SHOP[item].kind != IT_TREAT) return false;
  if (pet.isEgg() || pet.ceremony != CER_NONE) return false;
  const ShopItem &it = SHOP[item];
  treats[item]--;
  pet.applyBoost(it.full, it.joy, it.ene, it.hyg);
  if (it.xpMin) pet.addXp(it.xpMin);
  save();
  return true;
}

void Town::place(uint8_t item) {
  if (item >= SHOP_COUNT || !owns(item) || (SHOP[item].kind != IT_DECOR && SHOP[item].kind != IT_PAPER)) return;
  uint8_t s = SHOP[item].slot;
  placed[s] = placed[s] == item ? DECOR_NONE : item;
  save();
}

uint32_t Town::exploreMinutesLeft(uint32_t nowEpoch) const {
  if (!exploring()) return 0;
  uint32_t need = PLACES[exp.place < PLACE_COUNT ? exp.place : 0].minutes;
  uint32_t done = nowEpoch > exp.startEpoch ? (nowEpoch - exp.startEpoch) / 60 : 0;
  return done >= need ? 0 : need - done;
}

bool Town::startExplore(uint8_t sanctIdx, uint8_t pl, uint32_t nowEpoch, Collection &col) {
  if (!unlocked || exploring() || pl >= PLACE_COUNT || !nowEpoch) return false;
  PetRecord r;
  if (!col.takeFromSanctuary(sanctIdx, r)) return false;
  exp = Expedition();
  exp.who = r;
  exp.place = pl;
  exp.startEpoch = nowEpoch;
  save();
  return true;
}

bool Town::finishExplore(uint32_t nowEpoch, uint32_t today, Collection &col, Pet &pet, ExploreResult &out) {
  if (!exploreDone(nowEpoch) || col.sanctuaryFull()) return false;
  const Place &p = PLACES[exp.place < PLACE_COUNT ? exp.place : 0];
  out = ExploreResult();
  out.coins = (uint16_t)(p.coinsMin + random(p.coinsMax - p.coinsMin + 1));
  // personalidades: los valientes traen mas, los curiosos encuentran cosas
  const char *t = traitName(exp.who.trait);
  if (!strcmp(t, "Brave")) out.coins += out.coins / 5;
  uint8_t findChance = !strcmp(t, "Curious") ? 70 : 45;
  if ((uint8_t)random(100) < findChance) out.treat = (int8_t)random(5);  // golosinas 0-4
  if ((uint8_t)random(100) < p.eggChance && !col.nurseryFull()) {
    out.egg = true;
    uint8_t tier = rollEggTier();
    col.addEgg(pickEggSpeciesForTier(tier, pet), rollShiny(col.shinyCharm()), tier);
  }
  if (out.treat >= 0 && treats[out.treat] < 99) treats[out.treat]++;
  exploreStory(exp.who, exp.place, out, out.story);
  // vuelve con experiencia y mas vinculo
  PetRecord who = exp.who;
  who.xpBonus += p.minutes / 2;
  if (who.bond < 245) who.bond += 10;
  who.flags |= PR_NEW;
  (void)today;
  exp = Expedition();
  coins += out.coins;
  if (coins > COIN_MAX) coins = COIN_MAX;
  totalEarned += out.coins;
  save();
  col.addToSanctuary(who);
  return true;
}

// ---------- historias ----------
static const char *const OPENERS[PLACE_COUNT][2] = {
  { "%s skipped through the Berry Meadow.", "%s rolled down a grassy hill." },
  { "%s built a sandcastle on the beach.", "%s chased the waves at Sandy Beach." },
  { "%s slid down Snowy Hill on its tummy.", "%s made a tiny snow-friend." },
  { "%s tiptoed into the Crystal Cave.", "%s followed a glow deep in the cave." },
  { "%s climbed all the way up Starlit Peak.", "%s counted shooting stars on the peak." },
};

// una frase por personalidad (mismo orden que TRAITS en collection.cpp)
static const char *const MIDDLES[TRAIT_COUNT] = {
  "It shared its snack with a shy Pidgey.",      // Gentle
  "It played tag until it was dizzy.",           // Playful
  "It stood up to a grumpy wild Pokemon!",       // Brave
  "It took a long nap in a sunny spot.",         // Sleepy
  "It poked its nose into every corner.",        // Curious
  "It pinched a berry and ran off giggling.",    // Cheeky
  "It hid at first, then made a new friend.",    // Shy
  "It sang the whole way there and back.",       // Cheerful
};

void exploreStory(const PetRecord &who, uint8_t place, const ExploreResult &r, char out[3][72]) {
  const char *name = who.nick[0] ? who.nick : dexName(who.species);
  if (place >= PLACE_COUNT) place = 0;
  snprintf(out[0], 72, OPENERS[place][random(2)], name);
  snprintf(out[1], 72, "%s", MIDDLES[who.trait % TRAIT_COUNT]);
  if (r.egg) snprintf(out[2], 72, "It came home with an egg and %u coins!", r.coins);
  else if (r.treat >= 0) snprintf(out[2], 72, "It found a %s and %u coins!", SHOP[r.treat].name, r.coins);
  else snprintf(out[2], 72, "It came home with %u coins.", r.coins);
}

// ---------- despensa ----------
bool Town::useFood(uint8_t k) {
  if (!hasFood(k)) return false;
  food[k]--;
  save();
  return true;
}

bool Town::buyFood(uint8_t k) {
  if (k >= FOOD_KINDS || food[k] >= FOOD_MAX || coins < FOOD_PRICE[k]) return false;
  coins -= FOOD_PRICE[k];
  food[k]++;
  save();
  return true;
}

void Town::addFood(uint8_t k, uint8_t n) {
  if (k >= FOOD_KINDS) return;
  food[k] = food[k] + n > FOOD_MAX ? FOOD_MAX : food[k] + n;
  save();
}

bool Town::pantryEmpty() const {
  for (uint8_t k = 0; k < FOOD_KINDS; k++)
    if (food[k]) return false;
  return true;
}

// cada dia llega una cesta gratis: lo basico nunca depende de las monedas
bool Town::dailyBasket(uint32_t today) {
  if (!today || basketDay == today) return false;
  basketDay = today;
  addFood(0, BASKET_RED);
  addFood(1 + random(2), 2);
  return true;
}

// sin comida y con hambre: Nurse El deja unas bayas (como mucho cada 4 h)
bool Town::rescueFood(uint32_t nowEpoch, uint8_t fullness) {
  if (!nowEpoch || fullness >= 25) return false;
  if (food[0] || food[1] || food[2]) return false;
  if (lastRescue && nowEpoch - lastRescue < RESCUE_SECS) return false;
  lastRescue = nowEpoch;
  addFood(0, 3);
  return true;
}

// ---------- escaparate del dia, accesorios ----------
static uint32_t mix32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dUL;
  x ^= x >> 15;
  x *= 0x846ca68bUL;
  x ^= x >> 16;
  return x;
}

bool Town::owns(uint8_t item) const {
  if (item >= SHOP_COUNT) return false;
  if (SHOP[item].kind == IT_TOY) return (toys >> SHOP[item].slot) & 1;
  return item < 32 && ((ownedDecor >> item) & 1);
}

// cada dia, hasta 6 coleccionables que aun no tiene (orden barajado por el dia)
void Town::refreshStock(uint32_t today) {
  if (!today || stockDay == today) return;
  stockDay = today;
  uint8_t pool[SHOP_COUNT], n = 0;
  for (uint8_t i = SHOP_FIRST_COLLECT; i < SHOP_COUNT; i++)
    if (!owns(i)) pool[n++] = i;
  uint32_t h = mix32(today * 2654435761UL + 17);
  for (int i = n - 1; i > 0; i--) {  // Fisher-Yates determinista
    h = mix32(h + i);
    uint8_t j = h % (i + 1), t = pool[i];
    pool[i] = pool[j];
    pool[j] = t;
  }
  stockN = n < STOCK_N ? n : STOCK_N;
  memset(stock, DECOR_NONE, sizeof(stock));
  memcpy(stock, pool, stockN);
  save();
}

bool Town::inStock(uint8_t item) const {
  for (uint8_t k = 0; k < stockN; k++)
    if (stock[k] == item) return true;
  return false;
}

uint16_t Town::priceOf(uint8_t item) const {
  if (item >= SHOP_COUNT) return 0;
  uint16_t p = SHOP[item].price;
  if (stockN && stock[0] == item) p = (uint16_t)(p * DEAL_PCT / 100);
  return p;
}

void Town::toggleWear(uint8_t item) {
  if (item >= SHOP_COUNT || SHOP[item].kind != IT_ACC || !owns(item)) return;
  wear = wear == item ? DECOR_NONE : item;
  save();
}

// ---------- tiempo ----------
// invierno: nieve; verano: mas sol. Cambia cada 6 horas, igual para todos.
uint8_t weatherAt(uint32_t day, uint8_t month, uint8_t hour) {
  uint32_t r = mix32(day * 4 + hour / 6 + 0x5EED) % 100;
  bool winter = month == 12 || month <= 2, summer = month >= 6 && month <= 8;
  if (winter) return r < 30 ? W_SUN : r < 55 ? W_CLOUD : r < 75 ? W_RAIN : W_SNOW;
  if (summer) return r < 60 ? W_SUN : r < 85 ? W_CLOUD : W_RAIN;
  return r < 40 ? W_SUN : r < 70 ? W_CLOUD : W_RAIN;
}

// ---------- huerto ----------
uint8_t Town::plotStage(uint8_t i) const {
  if (i >= PLOTS || plots[i].kind == PLOT_EMPTY) return 0;
  uint32_t g = plots[i].grow;
  if (g >= GROW_SECS) return 4;
  return (uint8_t)(1 + g * 3 / GROW_SECS);  // 1..3
}

bool Town::plant(uint8_t i, uint8_t seed, uint32_t nowEpoch) {
  if (i >= PLOTS || seed >= SEED_KINDS || plots[i].kind != PLOT_EMPTY || !seeds[seed] || !nowEpoch) return false;
  seeds[seed]--;
  plots[i] = Plot();
  plots[i].kind = seed;
  plots[i].last = nowEpoch;
  save();
  return true;
}

bool Town::water(uint8_t i, uint32_t nowEpoch) {
  if (i >= PLOTS || plots[i].kind == PLOT_EMPTY || plotStage(i) >= 4 || watered(i, nowEpoch)) return false;
  gardenUpdate(nowEpoch, W_CLOUD);  // asienta lo crecido hasta ahora
  plots[i].waterUntil = nowEpoch + WATER_SECS;
  save();
  return true;
}

// crece solo mientras esta regada (el sol acelera); nunca se seca ni se muere
bool Town::gardenUpdate(uint32_t nowEpoch, uint8_t weather) {
  if (!nowEpoch) return false;
  bool changed = false;
  for (uint8_t i = 0; i < PLOTS; i++) {
    Plot &p = plots[i];
    if (p.kind == PLOT_EMPTY) continue;
    uint8_t before = plotStage(i);
    if (!p.last || p.last > nowEpoch) p.last = nowEpoch;
    uint32_t end = p.waterUntil < nowEpoch ? p.waterUntil : nowEpoch;
    if (end > p.last) {
      uint32_t g = end - p.last;
      if (weather == W_SUN) g = g * 3 / 2;
      p.grow = p.grow + g > GROW_SECS ? GROW_SECS : p.grow + g;
    }
    p.last = nowEpoch;
    if ((weather == W_RAIN || weather == W_SNOW) && plotStage(i) < 4 && p.waterUntil < nowEpoch + WATER_SECS / 2) {
      p.waterUntil = nowEpoch + WATER_SECS;  // la lluvia riega
      changed = true;
    }
    if (plotStage(i) != before) changed = true;
  }
  if (changed) save();
  return changed;
}

uint8_t Town::harvest(uint8_t i, bool &golden) {
  golden = false;
  if (plotStage(i) < 4) return 0;
  uint8_t k = plots[i].kind, n = 4 + random(3);
  golden = random(10) == 0;
  if (golden) {
    n += 2;
    coins = coins + 20 > COIN_MAX ? COIN_MAX : coins + 20;
  }
  if (random(3) == 0 && seeds[k] < 99) seeds[k]++;  // a veces deja una semilla
  plots[i] = Plot();
  addFood(k, n);  // guarda
  return n;
}

bool Town::buySeed(uint8_t k) {
  if (k >= SEED_KINDS || seeds[k] >= 99 || coins < SEED_PRICE[k]) return false;
  coins -= SEED_PRICE[k];
  seeds[k]++;
  save();
  return true;
}

// ---------- concursos ----------
uint8_t contestCategory(uint32_t today, bool withStyle) { return (uint8_t)(today % (withStyle ? CT_COUNT : CT_COUNT - 1)); }

static uint16_t cap70(uint32_t v) { return v > 70 ? 70 : (uint16_t)v; }

uint16_t contestBase(const Pet &p, const Town &t, uint8_t cat) {
  switch (cat) {
    case CT_CUTE: return cap70((p.joy + p.hygiene) * 25 / 200 + p.friendLv * 6 + p.bond / 6 + (t.wear != DECOR_NONE ? 8 : 0));
    case CT_CLEVER: {
      uint8_t n = 0;
      for (uint8_t b = 0; b < 8; b++) n += (p.tricks >> b) & 1;
      return cap70(n * 11 + p.friendLv * 4 + p.level() / 4);
    }
    case CT_SPEED: return cap70(p.speStat() / 3 + p.energy / 10);
    case CT_STRENGTH: return cap70(p.atkStat() / 3 + p.fullness / 10);
    default: {
      uint8_t n = 0;
      for (uint8_t s = 0; s < DS_COUNT; s++) n += t.placed[s] != DECOR_NONE;
      return cap70(n * 9 + (t.wear != DECOR_NONE ? 18 : 0) + p.hygiene / 8);
    }
  }
}

// tres rivales del dia: de 30 a 85 puntos (el campeon suele rondar 70-85)
void contestRivals(uint32_t today, uint16_t out[CONTEST_RIVALS], int16_t species[CONTEST_RIVALS]) {
  for (uint8_t k = 0; k < CONTEST_RIVALS; k++) {
    uint32_t h = mix32(today * 31 + k * 7919 + 3);
    static const uint8_t LO[CONTEST_RIVALS] = { 60, 45, 30 }, SP[CONTEST_RIVALS] = { 26, 25, 25 };
    out[k] = LO[k] + h % SP[k];
    species[k] = (int16_t)(1 + (h >> 8) % 251);
  }
}

uint8_t Town::finishContest(uint32_t today, uint8_t cat, uint16_t score, const uint16_t rivals[CONTEST_RIVALS]) {
  if (contestDay == today || cat >= CT_COUNT) return 0xFF;
  contestDay = today;
  uint8_t place = 0;
  for (uint8_t k = 0; k < CONTEST_RIVALS; k++)
    if (rivals[k] > score) place++;
  coins = coins + CONTEST_PRIZE[place] > COIN_MAX ? COIN_MAX : coins + CONTEST_PRIZE[place];
  totalEarned += CONTEST_PRIZE[place];
  if (place == 0 && ribbons[cat] < 255) ribbons[cat]++;
  save();
  return place;
}

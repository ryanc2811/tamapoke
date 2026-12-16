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
};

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
  prefs.getBytes("plc", placed, sizeof(placed));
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
  if (it.kind == IT_DECOR && owns(item)) return 2;
  if (it.kind == IT_EGG && col.nurseryFull()) return 3;
  if (it.kind == IT_TREAT && (pet.isEgg() || pet.ceremony != CER_NONE)) return 4;
  if (coins < it.price) return 1;
  coins -= it.price;
  if (it.kind == IT_DECOR) {
    ownedDecor |= 1UL << item;
    if (placed[it.slot] == DECOR_NONE) placed[it.slot] = item;  // se coloca solo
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
  if (item >= SHOP_COUNT || !owns(item) || SHOP[item].kind != IT_DECOR) return;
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

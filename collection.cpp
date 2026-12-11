#include "collection.h"
#include "dex.h"
#include "pet.h"
#include <string.h>
#include <stdlib.h>

static const char *const TRAITS[TRAIT_COUNT] = {
  "Gentle", "Playful", "Brave", "Sleepy", "Curious", "Cheeky", "Shy", "Cheerful",
};
const char *traitName(uint8_t t) { return TRAITS[t % TRAIT_COUNT]; }

uint16_t eggHatchMinutes(uint8_t tier) {
  static const uint16_t M[EGG_TIERS] = { 6 * 60, 12 * 60, 24 * 60, 48 * 60 };
  return M[tier < EGG_TIERS ? tier : 0];
}
const char *eggTierName(uint8_t tier) {
  static const char *const N[EGG_TIERS] = { "Common egg", "Uncommon egg", "Rare egg", "Legendary egg" };
  return N[tier < EGG_TIERS ? tier : 0];
}

void Collection::begin() {
  prefs.begin("tpcol", false);
  sanctN = prefs.getUChar("sn", 0);
  if (sanctN > SANCT_MAX) sanctN = SANCT_MAX;
  if (sanctN) loadRecords();
  eggN = prefs.getUChar("en", 0);
  if (eggN > NURSERY_MAX) eggN = NURSERY_MAX;
  if (eggN) prefs.getBytes("eggs", eggs, sizeof(EggSlot) * eggN);
  mailN = prefs.getUChar("mn", 0);
  if (mailN > MAIL_MAX) mailN = MAIL_MAX;
  if (mailN) prefs.getBytes("mail", mail, sizeof(Mail) * mailN);
  hatched = prefs.getUShort("hat", 0);
  dailyPity = prefs.getUChar("pity", 0);
  firstDay = prefs.getUInt("fday", 0);
  events = prefs.getUInt("ev", 0);
  lastRandomLetterDay = prefs.getUInt("rld", 0);
  clockOk = prefs.getBool("clk", false);
}

// el tamaño de PetRecord puede cambiar entre versiones: se lee el blob tal
// cual y cada registro copia lo que tenga en comun (lo nuevo queda por defecto)
void Collection::loadRecords() {
  size_t len = prefs.getBytesLength("sanct");
  if (!len || !sanctN) { sanctN = 0; return; }
  size_t old = len / sanctN;
  if (old == sizeof(PetRecord)) {
    prefs.getBytes("sanct", sanct, sizeof(PetRecord) * sanctN);
    return;
  }
  uint8_t *raw = (uint8_t *)malloc(len);
  if (!raw) { sanctN = 0; return; }
  prefs.getBytes("sanct", raw, len);
  size_t n = old < sizeof(PetRecord) ? old : sizeof(PetRecord);
  for (uint8_t i = 0; i < sanctN; i++) {
    sanct[i] = PetRecord();
    memcpy((void *)&sanct[i], raw + i * old, n);
  }
  free(raw);
}

void Collection::save() {
  prefs.putUChar("sn", sanctN);
  if (sanctN) prefs.putBytes("sanct", sanct, sizeof(PetRecord) * sanctN);
  else prefs.remove("sanct");
  prefs.putUChar("en", eggN);
  if (eggN) prefs.putBytes("eggs", eggs, sizeof(EggSlot) * eggN);
  else prefs.remove("eggs");
  prefs.putUChar("mn", mailN);
  if (mailN) prefs.putBytes("mail", mail, sizeof(Mail) * mailN);
  else prefs.remove("mail");
  prefs.putUShort("hat", hatched);
  prefs.putUChar("pity", dailyPity);
  prefs.putUInt("fday", firstDay);
  prefs.putUInt("ev", events);
  prefs.putUInt("rld", lastRandomLetterDay);
  prefs.putBool("clk", clockOk);
}

void Collection::reset() {
  prefs.clear();
  sanctN = eggN = mailN = 0;
  hatched = 0;
  dailyPity = 0;
  firstDay = 0;
  events = 0;
  lastRandomLetterDay = 0;
  clockOk = false;
}

bool Collection::addToSanctuary(const PetRecord &r) {
  if (sanctN >= SANCT_MAX) return false;
  sanct[sanctN++] = r;
  events |= EV_FIRST_SANCT;
  save();
  return true;
}

bool Collection::takeFromSanctuary(uint8_t i, PetRecord &out) {
  if (i >= sanctN) return false;
  out = sanct[i];
  for (uint8_t k = i; k + 1 < sanctN; k++) sanct[k] = sanct[k + 1];
  sanctN--;
  save();
  return true;
}

uint8_t Collection::homeCount() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < sanctN; i++)
    if (sanct[i].flags & PR_HOME) n++;
  return n;
}

uint8_t Collection::newInSanctuary() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < sanctN; i++)
    if (sanct[i].flags & PR_NEW) n++;
  return n;
}

bool Collection::addEgg(int16_t species, bool shiny, uint8_t tier) {
  if (eggN >= NURSERY_MAX || species < 1) return false;
  EggSlot &e = eggs[eggN++];
  e = EggSlot();
  e.species = species;
  e.shiny = shiny;
  e.tier = tier < EGG_TIERS ? tier : (uint8_t)EGG_COMMON;
  save();
  return true;
}

uint8_t Collection::incubatingCount() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < eggN; i++)
    if (eggs[i].startEpoch) n++;
  return n;
}

int8_t Collection::incubatorSlot(uint8_t n) const {
  uint8_t k = 0;
  for (uint8_t i = 0; i < eggN; i++) {
    if (!eggs[i].startEpoch) continue;
    if (k++ == n) return (int8_t)i;
  }
  return -1;
}

int8_t Collection::firstStoredEgg() const {
  for (uint8_t i = 0; i < eggN; i++)
    if (!eggs[i].startEpoch) return (int8_t)i;
  return -1;
}

bool Collection::incubate(uint8_t idx, uint32_t nowEpoch) {
  if (idx >= eggN || eggs[idx].startEpoch || !nowEpoch) return false;
  if (incubatingCount() >= INCUBATORS) return false;
  eggs[idx].startEpoch = nowEpoch;
  save();
  return true;
}

uint32_t Collection::eggMinutesLeft(uint8_t idx, uint32_t nowEpoch) const {
  if (idx >= eggN || !eggs[idx].startEpoch) return 0xFFFFFFFF;
  const EggSlot &e = eggs[idx];
  uint32_t need = eggHatchMinutes(e.tier);
  need = need > e.bonusMin ? need - e.bonusMin : 0;
  // reloj hacia atras (pila del RTC agotada...): no adelanta ni atrasa nada
  uint32_t done = nowEpoch > e.startEpoch ? (nowEpoch - e.startEpoch) / 60 : 0;
  return done >= need ? 0 : need - done;
}

bool Collection::eggReady(uint8_t idx, uint32_t nowEpoch) const {
  return idx < eggN && eggs[idx].startEpoch && eggMinutesLeft(idx, nowEpoch) == 0;
}

uint8_t Collection::readyCount(uint32_t nowEpoch) const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < eggN; i++)
    if (eggReady(i, nowEpoch)) n++;
  return n;
}

bool Collection::warmEgg(uint8_t idx, uint32_t nowEpoch) {
  if (idx >= eggN || !eggs[idx].startEpoch || !nowEpoch) return false;
  EggSlot &e = eggs[idx];
  if (e.bonusMin >= WARM_CAP_MIN) return false;
  if (e.lastWarm && nowEpoch < e.lastWarm + WARM_COOLDOWN_S) return false;
  e.lastWarm = nowEpoch;
  e.bonusMin += WARM_MINUTES;
  save();
  return true;
}

void newbornRecord(int16_t species, bool shiny, uint32_t today, PetRecord &r) {
  r = PetRecord();
  r.species = species;
  r.flags = (shiny ? PR_SHINY : 0) | PR_NEW;
  r.trait = (uint8_t)random(TRAIT_COUNT);
  r.geneAtk = 90 + random(21);
  r.geneDef = 90 + random(21);
  r.geneSpe = 90 + random(21);
  r.bornDay = today;
  r.uid = (uint16_t)(1 + random(65535));
  r.interest[random(6)] = 1;
  r.favFood = (uint8_t)random(8);
  r.like = (uint8_t)random(10);
  r.dislike = (uint8_t)random(8);
  r.favSpot = (uint8_t)random(3);
  r.favToy = (uint8_t)random(4);
}

bool Collection::hatchEgg(uint8_t idx, uint32_t nowEpoch, uint32_t today, PetRecord &out) {
  if (!eggReady(idx, nowEpoch) || sanctN >= SANCT_MAX) return false;
  newbornRecord(eggs[idx].species, eggs[idx].shiny, today, out);
  for (uint8_t k = idx; k + 1 < eggN; k++) eggs[k] = eggs[k + 1];
  eggN--;
  hatched++;
  events |= EV_NURSERY_HATCH | EV_FIRST_HATCH;
  if (out.flags & PR_SHINY) events |= EV_FIRST_SHINY;
  if (!firstDay) firstDay = today;
  sanct[sanctN++] = out;
  save();
  return true;
}

bool Collection::hasMail(uint16_t hash) const {
  for (uint8_t i = 0; i < mailN; i++)
    if (mail[i].hash == hash) return true;
  return false;
}

bool Collection::deliver(uint16_t hash, uint32_t day) {
  if (hasMail(hash)) return false;
  if (mailN >= MAIL_MAX) {  // buzon lleno: se va la carta leida mas antigua
    int8_t drop = -1;
    for (uint8_t i = 0; i < mailN; i++)
      if (mail[i].read) { drop = (int8_t)i; break; }
    if (drop < 0) return false;
    for (uint8_t k = drop; k + 1 < mailN; k++) mail[k] = mail[k + 1];
    mailN--;
  }
  Mail &m = mail[mailN++];
  m = Mail();
  m.hash = hash;
  m.day = day;
  save();
  return true;
}

uint8_t Collection::unreadCount() const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < mailN; i++)
    if (!mail[i].read) n++;
  return n;
}

// ---------- recompensas ----------
uint8_t rollEggTier() {
  int r = random(100);
  if (r < 1) return EGG_LEGEND;
  if (r < 10) return EGG_RARE;
  if (r < 35) return EGG_UNCOMMON;
  return EGG_COMMON;
}

bool rollShiny(bool charm) { return random(charm ? 64 : 128) == 0; }

bool dailyEggDrop(uint8_t &pity) {
  int chance = 25 + pity * 10;
  if (chance > 75) chance = 75;
  if (random(100) < chance) { pity = 0; return true; }
  if (pity < 10) pity++;
  return false;
}

uint8_t bossEggChance(uint16_t w) {
  if (w < 10 || w % 10) return 0;
  if (w >= 50) return 50;
  return (uint8_t)(15 + (w / 10 - 1) * 10);  // 10:15 20:25 30:35 40:45
}

static uint16_t bst(int16_t d) {
  const DexEntry &e = DEX_TBL[d];
  return (uint16_t)e.bHp + e.bAtk + e.bDef + e.bSpe;
}

int16_t pickEggSpeciesForTier(uint8_t tier, const Pet &pet) {
  // comun / poco comun: formas base comunes partidas por fuerza; rara: las
  // raras (Bumpy incluido, con el doble de peso); legendaria: las legendarias.
  // Preferencia por lineas que aun no estan completas en la Pokedex.
  int16_t cand[DEX_COUNT * 2];
  for (int pass = 0; pass < 2; pass++) {
    int n = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      uint8_t r = DEX_TBL[d].rarity;
      bool ok = false;
      if (tier == EGG_LEGEND) ok = r == R_LEGENDARIO;
      else if (tier == EGG_RARE) ok = r == R_RARO;
      else if (r == R_COMUN) ok = (tier == EGG_UNCOMMON) == (bst(d) >= 300);
      if (!ok) continue;
      if (pass == 0 && !pet.lineHasUnregistered(d)) continue;
      cand[n++] = d;
#ifdef DEX_FIRST_EGG
      if (d == DEX_FIRST_EGG && tier == EGG_RARE) cand[n++] = d;
#endif
    }
    if (n) return cand[random(n)];
  }
  return 1;
}

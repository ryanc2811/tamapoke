#include "finch.h"
#include "pet.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>

const char *const FOODS[FOOD_COUNT] = {
  "donuts", "berries", "pancakes", "honey", "apples", "cake", "cookies", "soup",
};
const char *const LIKES[LIKE_COUNT] = {
  "sunny spots", "rainy days", "snow", "flowers", "bubbles",
  "stargazing", "puddles", "cosy blankets", "naps", "music",
};
const char *const DISLIKES[DISLIKE_COUNT] = {
  "thunder", "early mornings", "spicy food", "being rushed",
  "cold feet", "loud noises", "the dark", "baths",
};
const char *const INTERESTS[INT_COUNT] = { "Nature", "Cooking", "Art", "Exploring", "Friends", "Music" };

uint8_t topInterest(const uint8_t *interest) {
  uint8_t best = 0;
  for (uint8_t i = 1; i < INT_COUNT; i++)
    if (interest[i] > interest[best]) best = i;
  return best;
}

const char *const MOOD_NAMES[MOOD_COUNT] = { "", "Great", "Good", "Okay", "Low", "Rough" };

const uint8_t FRIEND_BOND[FRIEND_LEVELS + 1] = { 0, 10, 25, 50, 75, 100 };
const char *const FRIEND_NAMES[FRIEND_LEVELS + 1] = {
  "New friends", "Friends", "Good friends", "Close friends", "Best friends", "Soulmates",
};
uint8_t friendLevelFor(uint8_t bond) {
  uint8_t lv = 0;
  for (uint8_t i = 1; i <= FRIEND_LEVELS; i++)
    if (bond >= FRIEND_BOND[i]) lv = i;
  return lv;
}

// clang-format off
const Story STORIES[STORY_COUNT] = {
  { "Berry Woods", "%s found a bush full of berries, and a shy Caterpie looking at them.",
    "Share them", "Pick a basket",
    "They munched berries together and became friends.", "It brought a whole basket home for you.",
    INT_FRIENDS, INT_FOOD },
  { "Puddle Lane", "It started to rain! %s spotted a giant puddle.",
    "Jump in!", "Make paper boats",
    "SPLASH! It came home soggy and very happy.", "Its little boat sailed all the way across.",
    INT_EXPLORE, INT_ART },
  { "Old Lighthouse", "%s heard music drifting from the top of the old lighthouse.",
    "Climb up", "Hum along",
    "A Kricketot was practising. They played a duet!", "It hummed the tune all the way home.",
    INT_EXPLORE, INT_MUSIC },
  { "Flower Hill", "The flowers on the hill were in full bloom.",
    "Make a crown", "Paint them",
    "It made a flower crown, one for you too.", "It painted a little picture of the hill.",
    INT_NATURE, INT_ART },
  { "Bakery Street", "A warm smell came from the bakery window. %s peeked in.",
    "Help the baker", "Sniff and wave",
    "It learned to make tiny buns!", "The baker waved back and gave it a crumb.",
    INT_FOOD, INT_FRIENDS },
  { "Starry Field", "At dusk the first stars came out over the field.",
    "Count the stars", "Make a wish",
    "It counted 47 before it fell asleep.", "It made a wish for you. It's a secret!",
    INT_NATURE, INT_FRIENDS },
  { "Snowy Path", "Fresh snow! %s left the first footprints of the day.",
    "Build a snow-Bumpy", "Snow angels",
    "The snow-Bumpy has a carrot nose.", "It made a whole row of snow angels.",
    INT_ART, INT_EXPLORE },
  { "Riverbank", "A family of Psyduck were paddling down the river.",
    "Join the parade", "Draw them",
    "It paddled at the back and quacked along.", "Its drawing has five very confused ducks.",
    INT_FRIENDS, INT_ART },
  { "Mossy Cave", "%s found a cave glowing with soft blue moss.",
    "Explore inside", "Listen at the door",
    "Deep inside, a pebble sparkled like a star.", "The cave hummed a low, sleepy song.",
    INT_EXPLORE, INT_MUSIC },
  { "Picnic Meadow", "Someone left a picnic blanket in the meadow.",
    "Have a picnic", "Find the owner",
    "It had a tiny tea party for one.", "It found a Pikachu who'd lost it. Hooray!",
    INT_FOOD, INT_FRIENDS },
  { "Windy Cliffs", "The wind was strong on the cliffs. A kite was stuck in a tree.",
    "Free the kite", "Watch the clouds",
    "The kite flew again, higher than ever.", "One cloud looked just like you.",
    INT_EXPLORE, INT_NATURE },
  { "Garden Patch", "%s found a little garden that needed some love.",
    "Water the plants", "Plant a seed",
    "The flowers perked right up.", "Something will grow there soon.",
    INT_NATURE, INT_NATURE },
  { "Town Square", "There was a busker in the square, playing a cheerful song.",
    "Dance!", "Clap along",
    "It danced until its feet were tired.", "Everyone clapped. It felt like a star.",
    INT_MUSIC, INT_FRIENDS },
  { "Kitchen Corner", "%s wondered what it would be like to cook a meal for you.",
    "Make soup", "Bake cookies",
    "It made soup. It's mostly carrots.", "The cookies are lumpy but full of love.",
    INT_FOOD, INT_FOOD },
};

static const char *const FINDS[] = {
  "a shiny pebble", "a heart-shaped leaf", "a lucky clover", "a tiny shell",
  "a smooth blue stone", "a feather", "a pine cone", "a sparkly button",
};
// clang-format on

// ---------- objetivos ----------
static const char *const DAY_KEYS[7] = { "mon", "tue", "wed", "thu", "fri", "sat", "sun" };

uint8_t parseGoalDays(const char *s) {
  if (!s || !*s) return 0x7F;
  char low[64];
  size_t n = 0;
  for (; *s && n < sizeof(low) - 1; s++) low[n++] = (char)tolower((unsigned char)*s);
  low[n] = 0;
  if (strstr(low, "daily") || strstr(low, "every")) return 0x7F;
  uint8_t d = 0;
  if (strstr(low, "weekday")) d |= 0x1F;
  if (strstr(low, "weekend")) d |= 0x60;
  for (int i = 0; i < 7; i++)
    if (strstr(low, DAY_KEYS[i])) d |= 1 << i;
  return d ? d : 0x7F;
}

void goalDaysText(uint8_t days, char *out, size_t cap) {
  days &= 0x7F;
  if (days == 0x7F) { snprintf(out, cap, "Every day"); return; }
  if (days == 0x1F) { snprintf(out, cap, "Weekdays"); return; }
  if (days == 0x60) { snprintf(out, cap, "Weekends"); return; }
  static const char *const S[7] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };
  size_t o = 0;
  out[0] = 0;
  for (int i = 0; i < 7 && o + 4 < cap; i++)
    if (days & (1 << i)) o += snprintf(out + o, cap - o, o ? " %s" : "%s", S[i]);
}

static const char *const DEFAULT_GOALS[] = {
  "Drink a glass of water | daily", "Step outside for a bit | daily", "Have a stretch | daily",
  "Eat something yummy | daily", "Do something just for you | daily", "Tidy one small thing | weekdays",
};

static uint16_t hash16(const char *s) {
  uint16_t h = 0xFFFF;
  for (; s && *s; s++) {
    h ^= (uint8_t)*s << 8;
    for (int i = 0; i < 8; i++) h = h & 0x8000 ? (h << 1) ^ 0x1021 : h << 1;
  }
  return h;
}

static void addParsed(Companion &c, const char *line) {
  char buf[96];
  size_t n = strlen(line);
  if (n >= sizeof(buf)) n = sizeof(buf) - 1;
  memcpy(buf, line, n);
  buf[n] = 0;
  char *bar = strchr(buf, '|');
  uint8_t days = 0x7F;
  if (bar) {
    days = parseGoalDays(bar + 1);
    *bar = 0;
  }
  char *t = buf;
  while (*t == ' ' || *t == '\t' || *t == '-' || *t == '*') t++;
  char *e = t + strlen(t);
  while (e > t && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) *--e = 0;
  if (*t) c.addGoal(t, days);
}

void Companion::importGoals(const char *text) {
  uint16_t h = text ? hash16(text) : 0;
  if (goalsEdited) return;                 // los de ella mandan
  if (goalN && h == goalsHash) return;     // ya importado
  goalN = 0;
  doneMask = 0;
  if (text) {
    const char *p = text;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t len = nl ? (size_t)(nl - p) : strlen(p);
      char line[96];
      if (len >= sizeof(line)) len = sizeof(line) - 1;
      memcpy(line, p, len);
      line[len] = 0;
      char *q = line;
      while (*q == ' ' || *q == '\t') q++;
      if (*q && *q != '#') addParsed(*this, q);
      if (!nl) break;
      p = nl + 1;
    }
  }
  if (!goalN)  // sin fichero (o vacio): los de serie
    for (const char *g : DEFAULT_GOALS) addParsed(*this, g);
  goalsHash = h;
  save();
}

bool Companion::addGoal(const char *text, uint8_t days) {
  if (goalN >= GOAL_MAX || !text || !*text) return false;
  Goal &g = goals[goalN++];
  g = Goal();
  strncpy(g.text, text, GOAL_TEXT - 1);
  g.text[GOAL_TEXT - 1] = 0;
  g.days = days & 0x7F ? days & 0x7F : 0x7F;
  return true;
}

void Companion::removeGoal(uint8_t i) {
  if (i >= goalN) return;
  // los bits de "hecho hoy" se desplazan con la lista
  uint16_t low = doneMask & ((1u << i) - 1);
  uint16_t high = (doneMask >> (i + 1)) << i;
  doneMask = low | high;
  for (uint8_t k = i; k + 1 < goalN; k++) goals[k] = goals[k + 1];
  goalN--;
}

void Companion::markEdited() {
  goalsEdited = true;
  save();
}

bool Companion::goalToday(uint8_t i, uint8_t wd) const {
  return i < goalN && goals[i].on && (goals[i].days >> (wd % 7)) & 1;
}

uint8_t Companion::todayList(uint8_t wd, uint8_t *out) const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < goalN; i++)
    if (goalToday(i, wd)) out[n++] = i;
  return n;
}

void Companion::rollDay(uint32_t today) {
  if (doneDay != today) {
    doneDay = today;
    doneMask = 0;
  }
  if (energyDay != today) {
    energyDay = today;
    careEnergy = gameEnergy = 0;
    breatheBonus = false;
  }
}

bool Companion::isDone(uint8_t i, uint32_t today) const {
  return doneDay == today && i < 16 && (doneMask >> i) & 1;
}

uint8_t Companion::toggleGoal(uint8_t i, uint32_t today) {
  if (i >= goalN) return 0;
  rollDay(today);
  if ((doneMask >> i) & 1) {  // desmarcar (sin quitar la energia ya ganada)
    doneMask &= ~(1u << i);
    save();
    return 0;
  }
  doneMask |= 1u << i;
  goalsDoneTotal++;
  uint8_t e = addEnergy(EN_GOAL, GOAL_ENERGY, today);
  save();
  return e ? e : 1;
}

uint8_t Companion::remainingToday(uint8_t wd, uint32_t today) const {
  uint8_t n = 0;
  for (uint8_t i = 0; i < goalN; i++)
    if (goalToday(i, wd) && !isDone(i, today)) n++;
  return n;
}

uint8_t Companion::addEnergy(uint8_t src, uint8_t amount, uint32_t today) {
  rollDay(today);
  if (src == EN_CARE) {
    if (careEnergy >= CARE_ENERGY_CAP) return 0;
    if (careEnergy + amount > CARE_ENERGY_CAP) amount = CARE_ENERGY_CAP - careEnergy;
    careEnergy += amount;
  } else if (src == EN_GAME) {
    if (gameEnergy >= GAME_ENERGY_CAP) return 0;
    if (gameEnergy + amount > GAME_ENERGY_CAP) amount = GAME_ENERGY_CAP - gameEnergy;
    gameEnergy += amount;
  } else if (src == EN_BREATHE) {
    if (breatheBonus) return 0;
    breatheBonus = true;
  }
  uint8_t before = energy;
  energy = energy + amount > ENERGY_FULL ? ENERGY_FULL : energy + amount;
  return energy - before;
}

void Companion::setMood(uint32_t day, bool pm, uint8_t mood) {
  MoodDay &m = moods[day % MOOD_DAYS];
  if (m.day != (uint16_t)day) m = MoodDay();
  m.day = (uint16_t)day;
  (pm ? m.pm : m.am) = mood < MOOD_COUNT ? mood : 0;
  prefs.putBytes("mood", moods, sizeof(moods));
}

uint8_t Companion::moodOf(uint32_t day, bool pm) const {
  const MoodDay &m = moods[day % MOOD_DAYS];
  if (m.day != (uint16_t)day) return MOOD_NONE;
  return pm ? m.pm : m.am;
}

void Companion::remember(uint32_t day, uint8_t kind, int16_t species, uint16_t uid, const char *text) {
  if (memN >= MEM_MAX) {  // lleno: se va el mas antiguo
    for (uint8_t i = 0; i + 1 < memN; i++) mem[i] = mem[i + 1];
    memN--;
  }
  Memory &m = mem[memN++];
  m = Memory();
  m.day = day;
  m.kind = kind;
  m.species = species;
  m.uid = uid;
  strncpy(m.text, text, sizeof(m.text) - 1);
  m.text[sizeof(m.text) - 1] = 0;
  prefs.putUChar("mn", memN);
  prefs.putBytes("mem", mem, sizeof(Memory) * memN);
}

uint8_t Companion::pickStory() {
  uint8_t s = (uint8_t)random(STORY_COUNT);
  if (s == lastAdvStory) s = (s + 1) % STORY_COUNT;
  return s;
}

void Companion::finishAdventure(uint8_t story, bool choseB, Pet &pet, uint32_t today, AdventureResult &out) {
  if (story >= STORY_COUNT) story = 0;
  const Story &st = STORIES[story];
  out = AdventureResult();
  out.story = story;
  out.choseB = choseB;
  uint8_t in = choseB ? st.intB : st.intA;
  if (pet.interest[in] < 250) pet.interest[in] += 2;
  // las aventuras de su tema favorito le gustan aun mas
  pet.gainBond(in == topInterest(pet.interest) ? 3 : 2);
  pet.adventures++;
  out.coins = (uint16_t)(15 + random(26));
  if (random(100) < 35) snprintf(out.find, sizeof(out.find), "%s", FINDS[random(sizeof(FINDS) / sizeof(FINDS[0]))]);
  out.egg = random(100) < 8;
  char t[44];
  const char *name = pet.nick[0] ? pet.nick : "";
  if (out.find[0]) snprintf(t, sizeof(t), "Found %s at %s", out.find, st.place);
  else snprintf(t, sizeof(t), "An adventure at %s", st.place);
  (void)name;
  remember(today, out.find[0] ? MEM_DISCOVERY : MEM_ADVENTURE, pet.speciesId, pet.uid, t);
  lastAdvStory = story;
  energy = 0;
  save();
}

bool Companion::quietAt(int h) const {
  switch (quiet) {
    case 1: return h >= 22 || h < 8;
    case 2: return h >= 21 || h < 7;
    case 3: return h >= 23 || h < 9;
    default: return false;
  }
}

// ---------- persistencia ----------
void Companion::begin() {
  prefs.begin("tpfn", false);
  goalN = prefs.getUChar("gn", 0);
  if (goalN > GOAL_MAX) goalN = GOAL_MAX;
  if (goalN) prefs.getBytes("goals", goals, sizeof(Goal) * goalN);
  goalsEdited = prefs.getBool("ged", false);
  goalsHash = prefs.getUShort("gh", 0);
  doneDay = prefs.getUInt("dday", 0);
  doneMask = prefs.getUShort("dmask", 0);
  energy = prefs.getUChar("en", 0);
  energyDay = prefs.getUInt("eday", 0);
  careEnergy = prefs.getUChar("ecar", 0);
  gameEnergy = prefs.getUChar("egam", 0);
  breatheBonus = prefs.getBool("ebr", false);
  if (prefs.getBytesLength("mood") == sizeof(moods)) prefs.getBytes("mood", moods, sizeof(moods));
  memN = prefs.getUChar("mn", 0);
  if (memN > MEM_MAX) memN = MEM_MAX;
  if (memN) prefs.getBytes("mem", mem, sizeof(Memory) * memN);
  moodOn = prefs.getBool("mon", true);
  remindOn = prefs.getBool("rem", false);
  quiet = prefs.getUChar("qh", 1);
  holiday = prefs.getBool("hol", false);
  lastGreetDay = prefs.getUInt("gday", 0);
  lastRemind = prefs.getUShort("lrem", 0);
  goalsDoneTotal = prefs.getUShort("gtot", 0);
  lastAdvStory = prefs.getUShort("lst", 0xFFFF);
}

void Companion::save() {
  prefs.putUChar("gn", goalN);
  if (goalN) prefs.putBytes("goals", goals, sizeof(Goal) * goalN);
  else prefs.remove("goals");
  prefs.putBool("ged", goalsEdited);
  prefs.putUShort("gh", goalsHash);
  prefs.putUInt("dday", doneDay);
  prefs.putUShort("dmask", doneMask);
  prefs.putUChar("en", energy);
  prefs.putUInt("eday", energyDay);
  prefs.putUChar("ecar", careEnergy);
  prefs.putUChar("egam", gameEnergy);
  prefs.putBool("ebr", breatheBonus);
  prefs.putBool("mon", moodOn);
  prefs.putBool("rem", remindOn);
  prefs.putUChar("qh", quiet);
  prefs.putBool("hol", holiday);
  prefs.putUInt("gday", lastGreetDay);
  prefs.putUShort("lrem", lastRemind);
  prefs.putUShort("gtot", goalsDoneTotal);
  prefs.putUShort("lst", lastAdvStory);
}

void Companion::reset() {
  prefs.clear();
  goalN = 0;
  goalsEdited = false;
  goalsHash = 0;
  doneDay = 0;
  doneMask = 0;
  energy = 0;
  energyDay = 0;
  careEnergy = gameEnergy = 0;
  breatheBonus = false;
  for (auto &m : moods) m = MoodDay();
  memN = 0;
  moodOn = true;
  remindOn = false;
  quiet = 1;
  holiday = false;
  lastGreetDay = 0;
  lastRemind = 0;
  goalsDoneTotal = 0;
  lastAdvStory = 0xFFFF;
}

// ---------- frases ----------
const char *moodReply(uint8_t mood) {
  switch (mood) {
    case MOOD_GREAT: return "Yay! Your happy days are my favourite.";
    case MOOD_GOOD: return "I'm so glad. Let's keep it cosy.";
    case MOOD_OKAY: return "Okay is okay. I'm right here with you.";
    case MOOD_LOW: return "I'm sorry it's a low day. Want to breathe with me?";
    case MOOD_ROUGH: return "That sounds hard. Be gentle with yourself today.";
    default: return "Thanks for telling me.";
  }
}

const char *encouragement(uint8_t mood, int hour, uint8_t friendLv, uint32_t seed) {
  static const char *const MORNING[] = { "Good morning! I'm happy you're here.", "A brand new day, just for us.",
                                         "Morning! Did you sleep okay?" };
  static const char *const DAY[] = { "Little steps still count.", "You're doing better than you think.",
                                     "Remember to drink some water!" };
  static const char *const EVENING[] = { "You made it through today. I'm proud of you.",
                                         "Time to get cosy soon.", "Thanks for spending today with me." };
  static const char *const SOFT[] = { "No rush. We can take it slow.", "You don't have to do everything today.",
                                      "I'm just happy you're here." };
  static const char *const CLOSE[] = { "You're my favourite person.", "I'm so lucky to have you.",
                                       "Being with you is the best part of my day." };
  if (mood == MOOD_LOW || mood == MOOD_ROUGH) return SOFT[seed % 3];
  if (friendLv >= 4 && seed % 3 == 0) return CLOSE[(seed / 3) % 3];
  if (hour >= 5 && hour < 12) return MORNING[seed % 3];
  if (hour >= 18 || hour < 5) return EVENING[seed % 3];
  return DAY[seed % 3];
}

const char *welcomeBack(uint32_t awayDays, bool holiday, uint32_t seed) {
  if (holiday) return "Welcome home! I hope your holiday was lovely.";
  static const char *const SHORT[] = { "You're back! I missed you.", "Yay, it's you! Welcome back." };
  static const char *const LONG[] = { "You're back! I kept your spot warm.", "I missed you lots. Welcome home!" };
  return awayDays >= 3 ? LONG[seed % 2] : SHORT[seed % 2];
}

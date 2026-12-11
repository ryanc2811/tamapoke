#pragma once
// Compañia estilo Finch (edicion Love Ball): objetivos de autocuidado, estado
// de animo, energia para aventuras con elecciones, respiracion, album de
// recuerdos e hitos de amistad. Principio: premiar la compañia, nunca obligar
// ni castigar. Contenido solo en ingles. Logica pura + NVS; la UI vive en
// village_today.ino. Se prueba en el PC.
#include <Arduino.h>
#include <Preferences.h>

class Pet;

// ---- gustos de cada Pokemon (indices guardados en Pet/PetRecord) ----
#define FOOD_COUNT 8
#define LIKE_COUNT 10
#define DISLIKE_COUNT 8
extern const char *const FOODS[FOOD_COUNT];
extern const char *const LIKES[LIKE_COUNT];
extern const char *const DISLIKES[DISLIKE_COUNT];
enum : uint8_t { INT_NATURE = 0, INT_FOOD, INT_ART, INT_EXPLORE, INT_FRIENDS, INT_MUSIC, INT_COUNT };
extern const char *const INTERESTS[INT_COUNT];   // "Nature", "Cooking"...
uint8_t topInterest(const uint8_t *interest);

// ---- objetivos ----
#define GOAL_MAX 12
#define GOAL_TEXT 28
struct Goal {
  char text[GOAL_TEXT] = "";
  uint8_t days = 0x7F;   // bit 0 = lunes ... bit 6 = domingo
  uint8_t on = 1;        // desactivado: no aparece hoy
  uint8_t pad[2] = { 0, 0 };
};
// "Drink water | daily", "Stretch | mon wed fri", "Go outside | weekends"
uint8_t parseGoalDays(const char *s);
void goalDaysText(uint8_t days, char *out, size_t cap);

// ---- animo ----
enum : uint8_t { MOOD_NONE = 0, MOOD_GREAT, MOOD_GOOD, MOOD_OKAY, MOOD_LOW, MOOD_ROUGH, MOOD_COUNT };
extern const char *const MOOD_NAMES[MOOD_COUNT];
struct MoodDay {
  uint16_t day = 0;   // dia local (16 bits bajos)
  uint8_t am = 0, pm = 0;
};
#define MOOD_DAYS 372

// ---- album de recuerdos ----
enum : uint8_t { MEM_HATCH = 0, MEM_EVOLVE, MEM_ADVENTURE, MEM_FRIEND, MEM_GOALS, MEM_DISCOVERY, MEM_OTHER };
struct Memory {
  uint32_t day = 0;
  int16_t species = 0;
  uint16_t uid = 0;     // individuo
  uint8_t kind = 0;
  uint8_t pad[3] = { 0, 0, 0 };
  char text[44] = "";
};
#define MEM_MAX 60

// ---- aventuras (historias con eleccion) ----
struct Story {
  const char *place;
  const char *intro;     // "%s" = nombre
  const char *choiceA, *choiceB;
  const char *outA, *outB;
  uint8_t intA, intB;    // interes que crece con cada eleccion
};
#define STORY_COUNT 14
extern const Story STORIES[STORY_COUNT];

// energia para la siguiente aventura (0-100)
enum : uint8_t { EN_GOAL = 0, EN_CARE, EN_GAME, EN_MOOD, EN_BREATHE };
#define ENERGY_FULL 100
#define GOAL_ENERGY 25
#define CARE_ENERGY_CAP 30   // energia por cuidados al dia
#define GAME_ENERGY_CAP 30   // energia por minijuegos/combates al dia

// hitos de amistad (vinculo 0-100)
#define FRIEND_LEVELS 5
extern const uint8_t FRIEND_BOND[FRIEND_LEVELS + 1];   // 0, 10, 25, 50, 75, 100
extern const char *const FRIEND_NAMES[FRIEND_LEVELS + 1];
uint8_t friendLevelFor(uint8_t bond);

struct AdventureResult {
  uint8_t story = 0;
  bool choseB = false;
  uint16_t coins = 0;
  bool egg = false;
  char find[32] = "";   // recuerdo/descubrimiento
};

class Companion {
public:
  Goal goals[GOAL_MAX];
  uint8_t goalN = 0;
  bool goalsEdited = false;   // ella los ha cambiado: el goals.txt ya no los pisa
  uint16_t goalsHash = 0;     // hash del goals.txt importado
  uint32_t doneDay = 0;
  uint16_t doneMask = 0;      // objetivos hechos hoy (bit por indice)
  uint8_t energy = 0;
  uint32_t energyDay = 0;
  uint8_t careEnergy = 0, gameEnergy = 0;  // topes diarios
  bool breatheBonus = false;  // la respiracion da energia una vez al dia
  MoodDay moods[MOOD_DAYS];
  Memory mem[MEM_MAX];
  uint8_t memN = 0;
  // ajustes
  bool moodOn = true;
  bool remindOn = false;
  uint8_t quiet = 1;          // horas de silencio: 0 no, 1 22-08, 2 21-07, 3 23-09
  bool holiday = false;
  uint32_t lastGreetDay = 0;  // saludo y regalo diario
  uint16_t lastRemind = 0;    // dia*4+franja del ultimo recordatorio
  uint16_t goalsDoneTotal = 0;
  uint16_t lastAdvStory = 0xFFFF;

  void begin();
  void save();
  void reset();

  // objetivos: importa goals.txt (o los de serie) si ella no los ha editado
  void importGoals(const char *text);     // nullptr = los de serie
  bool addGoal(const char *text, uint8_t days);
  void removeGoal(uint8_t i);
  void markEdited();
  bool goalToday(uint8_t i, uint8_t weekday) const;   // weekday 0 = lunes
  uint8_t todayList(uint8_t weekday, uint8_t *out) const;
  bool isDone(uint8_t i, uint32_t today) const;
  // marcar/desmarcar; devuelve la energia ganada (0 si se desmarca)
  uint8_t toggleGoal(uint8_t i, uint32_t today);
  uint8_t remainingToday(uint8_t weekday, uint32_t today) const;

  // energia
  uint8_t addEnergy(uint8_t src, uint8_t amount, uint32_t today);
  bool adventureReady() const { return energy >= ENERGY_FULL; }

  // animo
  void setMood(uint32_t day, bool pm, uint8_t mood);
  uint8_t moodOf(uint32_t day, bool pm) const;

  // album
  void remember(uint32_t day, uint8_t kind, int16_t species, uint16_t uid, const char *text);

  // aventura: elige historia (no repite la ultima)
  uint8_t pickStory();
  // aplica la eleccion: intereses, recompensas, recuerdo; energia a 0
  void finishAdventure(uint8_t story, bool choseB, Pet &pet, uint32_t today, AdventureResult &out);

  // horas de silencio
  bool quietAt(int hour) const;

private:
  Preferences prefs;
  void rollDay(uint32_t today);
};

// frases del compañero (sin culpa; segun animo, hora y amistad)
const char *encouragement(uint8_t mood, int hour, uint8_t friendLv, uint32_t seed);
const char *moodReply(uint8_t mood);
const char *welcomeBack(uint32_t awayDays, bool holiday, uint32_t seed);

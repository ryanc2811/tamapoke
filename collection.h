#pragma once
// Coleccion (edicion Love Ball, version de Navidad): el Santuario con los
// Pokemon criados, la Guarderia con huevos que se incuban en tiempo real, las
// recompensas de huevos de los combates y el buzon de cartas.
// Logica pura + NVS; la UI vive en TamaPoke.ino. Se prueba en el PC.
#include <Arduino.h>
#include <Preferences.h>

class Pet;

// un Pokemon guardado en el Santuario (o el activo, al intercambiarlo)
struct PetRecord {
  int16_t species = 0;
  uint8_t flags = 0;      // PR_*
  uint8_t trait = 0;      // personalidad (traitName)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  uint8_t bond = 0, weight = 0, careMistakes = 0, pad = 0;
  uint16_t medals = 0, petBestWave = 0;
  uint32_t ageMinutes = 0, xpBonus = 0, bornDay = 0;
  char nick[12] = "";
  // --- compañia estilo Finch (cada individuo guarda lo suyo) ---
  uint16_t uid = 0;          // identidad del individuo (recuerdos del album)
  uint16_t adventures = 0;   // aventuras con energia completadas
  uint8_t interest[6] = { 0, 0, 0, 0, 0, 0 };  // INT_* (crecen con las elecciones)
  uint8_t favFood = 0, like = 0, dislike = 0;  // indices de las listas de finch.h
  uint8_t friendLv = 0;      // hito de amistad alcanzado (0-5)
  // --- mascota viva (estilo Nintendogs) ---
  uint8_t favSpot = 0;       // sitio favorito para las caricias (SPOT_*)
  uint8_t favToy = 0;        // juguete favorito (TOY_*)
  uint8_t tricks = 0;        // trucos aprendidos (bit por TRICK_*)
  uint8_t trickXp[5] = { 0, 0, 0, 0, 0 };
  uint16_t bdayYear = 0;     // ultimo cumpleaños celebrado
  uint8_t found = 0;         // bit 0: favorito de caricias descubierto; bit 1: juguete
  uint16_t palUid = 0;       // su mejor amigo de casa (otro individuo)
  uint8_t palPts = 0;        // amistad con el (0-100)
  uint8_t reserved[2] = { 0 };  // para futuras actualizaciones sin migrar
  uint32_t growth = 0xFFFFFFFFUL;  // nivel por cuidados (0xFFFFFFFF: registro antiguo, usa la edad)
  uint32_t growthFloor = 0;
};
inline uint32_t recGrowth(const PetRecord &r) { return r.growth == 0xFFFFFFFFUL ? r.ageMinutes : r.growth; }
enum : uint8_t { PR_SHINY = 1, PR_FOUNDER = 2, PR_BERRY = 4, PR_NEW = 8, PR_HOME = 16 };
#define HOME_MATES 2   // ademas del compañero, hasta 2 viven en casa

#define TRAIT_COUNT 8
const char *traitName(uint8_t t);  // ingles (contenido nuevo solo en ingles)

// huevos de la Guarderia: guardados o en una incubadora (startEpoch != 0)
struct EggSlot {
  int16_t species = 0;
  uint8_t shiny = 0;
  uint8_t tier = 0;        // EGG_*
  uint32_t startEpoch = 0; // 0 = guardado, sin incubar
  uint32_t lastWarm = 0;   // ultimo "abrigar" (epoch)
  uint16_t bonusMin = 0;   // minutos ahorrados abrigandolo
  uint16_t pad = 0;
};
enum : uint8_t { EGG_COMMON = 0, EGG_UNCOMMON, EGG_RARE, EGG_LEGEND, EGG_TIERS };
uint16_t eggHatchMinutes(uint8_t tier);  // 6 h, 12 h, 24 h, 48 h
const char *eggTierName(uint8_t tier);

// sucesos que pueden disparar cartas (bitmask persistente)
enum : uint32_t {
  EV_FIRST_HATCH = 1u << 0, EV_FIRST_EVO = 1u << 1, EV_FIRST_SHINY = 1u << 2,
  EV_FIRST_WIN = 1u << 3, EV_WAVE10 = 1u << 4, EV_NURSERY_HATCH = 1u << 5,
  EV_FIRST_SANCT = 1u << 6,
};

#define SANCT_MAX 60
#define NURSERY_MAX 8
#define INCUBATORS 2
#define MAIL_MAX 64
#define WARM_COOLDOWN_S 1800   // abrigar un huevo: cada 30 min
#define WARM_MINUTES 10        // ... ahorra 10 min
#define WARM_CAP_MIN 120       // ... hasta 2 h por huevo

struct Mail {
  uint16_t hash = 0;
  uint8_t read = 0;
  uint8_t pad = 0;
  uint32_t day = 0;  // dia local en que llego
};

class Collection {
public:
  PetRecord sanct[SANCT_MAX];
  uint8_t sanctN = 0;
  EggSlot eggs[NURSERY_MAX];
  uint8_t eggN = 0;
  Mail mail[MAIL_MAX];
  uint8_t mailN = 0;
  uint16_t hatched = 0;       // Pokemon nacidos en total (amuleto shiny a los 50)
  uint8_t dailyPity = 0;      // victorias diarias seguidas sin huevo
  uint32_t firstDay = 0;      // dia de la primera eclosion (cartas "dias juntos")
  uint32_t events = 0;        // EV_*
  uint32_t lastRandomLetterDay = 0;
  // la fecha viene de una sincronizacion de verdad (Wi-Fi, Bluetooth, TIME) y
  // no de la fecha de reserva que se pone al RTC sin hora: solo entonces cuentan
  // las cartas por fecha/dias y la apertura del Año Nuevo
  bool clockOk = false;

  void begin();
  void save();
  void reset();               // borrado de fabrica (WIPE)

  // Santuario
  bool addToSanctuary(const PetRecord &r);
  bool takeFromSanctuary(uint8_t i, PetRecord &out);
  bool sanctuaryFull() const { return sanctN >= SANCT_MAX; }
  uint8_t newInSanctuary() const;
  uint8_t homeCount() const;

  // Guarderia
  bool nurseryFull() const { return eggN >= NURSERY_MAX; }
  bool addEgg(int16_t species, bool shiny, uint8_t tier);
  uint8_t incubatingCount() const;
  int8_t incubatorSlot(uint8_t n) const;  // indice del huevo en la incubadora n (-1 vacia)
  int8_t firstStoredEgg() const;          // primer huevo sin incubar (-1 ninguno)
  bool incubate(uint8_t idx, uint32_t nowEpoch);
  uint32_t eggMinutesLeft(uint8_t idx, uint32_t nowEpoch) const;
  bool eggReady(uint8_t idx, uint32_t nowEpoch) const;
  uint8_t readyCount(uint32_t nowEpoch) const;
  bool warmEgg(uint8_t idx, uint32_t nowEpoch);
  // eclosiona un huevo listo: crea el recien nacido y lo manda al Santuario
  bool hatchEgg(uint8_t idx, uint32_t nowEpoch, uint32_t today, PetRecord &out);

  // buzon
  bool hasMail(uint16_t hash) const;
  bool deliver(uint16_t hash, uint32_t day);
  uint8_t unreadCount() const;
  bool shinyCharm() const { return hatched >= 50; }

private:
  Preferences prefs;
  void loadRecords();
};

// recompensas de huevos
uint8_t rollEggTier();                        // 65 / 25 / 9 / 1
bool rollShiny(bool charm);                   // 1/128, con amuleto 1/64
bool dailyEggDrop(uint8_t &pity);             // 25% +10% por victoria sin huevo (max 75%)
uint8_t bossEggChance(uint16_t bossWave);     // oleada 10: 15%, 20: 25%, 30: 35%, 40: 45%, 50+: 50%
int16_t pickEggSpeciesForTier(uint8_t tier, const Pet &pet);
// recien nacido a partir de un huevo (genes y personalidad al azar)
void newbornRecord(int16_t species, bool shiny, uint32_t today, PetRecord &r);

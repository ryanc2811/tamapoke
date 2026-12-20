#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "clockzone.h"
#include "dex.h"  // DEX_COUNT

struct PetRecord;  // collection.h

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Minutos de juego por nivel. Con 60, CHARMANDER evoluciona a las ~16 h
// de juego con cuidado perfecto. Baja a 1 para ver evoluciones al momento.
#define MINUTES_PER_LEVEL 60
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN (3UL * 24 * 60)   // se despide a los 3 dias de juego (en forma final)
#define RUNAWAY_TICKS (12U * 60)           // 12 h despierta en rojo: se va con Nurse El al Santuario

// milisegundos que faltan hasta `deadline` (0 si ya paso, o si deadline==0:
// "temporizador inactivo"). Todos los temporizadores del juego (dialogos,
// animaciones) se guardan como un instante absoluto "deadline = millis() +
// duracion" y se comparaban con millis() < deadline / millis() > deadline;
// eso se rompe cuando millis() da la vuelta a los ~49,7 dias de uptime. La
// resta sin signo, reinterpretada como con signo, es segura frente a esa
// vuelta mientras el intervalo real sea muy inferior a ~24,8 dias (aqui el
// temporizador mas largo son ~12 s), sin cambiar como se guarda el deadline.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// ceremonias de fin de ciclo
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE };

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };

// medallas del individuo (bitmask)
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV25 = 1 << 1, MED_LV50 = 1 << 2,
  MED_BERRY = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
  MED_BATTLE = 1 << 8,     // racha de 3 victorias en el desafio diario
  MED_ADVENTURE = 1 << 9,  // llegar a la oleada 10 en Aventura
};
#define MED_COUNT 10

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, el minijuego quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool berryKnown = false;  // ya descubrio su baya favorita
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  // crecimiento: solo sube despierto y bien cuidado; con descuido BAJA (hasta el
  // inicio de su forma actual, nunca des-evoluciona). Antes el nivel era la edad.
  uint32_t growth = 0;
  uint32_t growthFloor = 0;     // crecimiento al evolucionar (suelo)
  uint32_t levelLostAt = 0;     // millis del ultimo nivel perdido (aviso en pantalla)
  int16_t ranAwaySpecies = 0;   // se fue con Nurse El: avisar al volver
  int16_t speciesId = -1;      // numero de Pokedex (1-DEX_COUNT), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: cada uno retrasa la evolucion 1 nivel
  bool sleeping = false;
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  uint8_t dexReg[(DEX_COUNT + 7) / 8] = { 0 };       // pokedex de criados (bitmap)
  uint8_t dexShinyReg[(DEX_COUNT + 7) / 8] = { 0 };  // criados en version shiny
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[12] = "";    // apodo (vacio = nombre de especie)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // recien conseguida(s), para celebrar
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado
  uint16_t gameHi = 0;     // record del minijuego (del jugador)
  uint16_t strHi = 0;      // record de golpes al saco
  // --- edicion Love Ball: memoria, combates y XP extra ---
  uint16_t memHi = 0;          // record del juego de memoria (del jugador)
  uint32_t xpBonus = 0;        // minutos de XP ganados combatiendo (del individuo; no acorta su vida)
  uint16_t winStreak = 0, bestWinStreak = 0;  // dias seguidos ganando el desafio diario (del jugador)
  uint16_t battleWins = 0;     // victorias totales (del jugador)
  uint32_t lastBattleDay = 0;  // dia local del ultimo desafio diario
  uint16_t advBest = 0;        // mejor oleada de Aventura (del jugador)
  uint16_t petBestWave = 0;    // mejor oleada de este individuo (medalla)
  int16_t learnedMove = -1;    // ultimo movimiento aprendido (banner)
  // --- edicion de Navidad: coleccion ---
  uint8_t trait = 0;           // personalidad (traitName)
  uint8_t recFlags = 0;        // PR_FOUNDER... (collection.h)
  uint32_t bornDay = 0;        // dia local en que nacio
  // --- compañia estilo Finch (del individuo; viaja con el en PetRecord) ---
  uint16_t uid = 0;
  uint16_t adventures = 0;
  uint8_t interest[6] = { 0, 0, 0, 0, 0, 0 };
  uint8_t favFood = 0, like = 0, dislike = 0;
  uint8_t friendLv = 0;
  // mascota viva: sitio favorito de caricias, juguete favorito, trucos,
  // cumpleaños y enfermedad (siempre se cura)
  uint8_t favSpot = 0, favToy = 0, tricks = 0;
  uint8_t trickXp[5] = { 0, 0, 0, 0, 0 };
  uint16_t bdayYear = 0;
  uint8_t found = 0;
  bool sick = false;
  void giveMedicine();
  void scoopPoop();                    // recoger una caca con la pala
  void brushCoat();                    // cepillado rapido (sin baño)
  void strokePet(bool favourite);      // caricia con el dedo (rinde menos si abusas)
  uint32_t strokeWinAt = 0;            // ventana de 10 min de las caricias
  uint8_t strokeWinN = 0;
  bool strokeWinOn = false;
  // sin perdidas permanentes: nunca se escapa (las necesidades y los descuidos
  // siguen contando, como un Tamagotchi, pero todo se recupera; apagada, las
  // barras no bajan de 15). En vacaciones se congelan. Lo activa el sketch.
  bool gentle = false;
  bool holiday = false;
  void rollPersonality();      // gustos al nacer
  void gainBond(uint8_t amt) { addBond(amt); }  // compañia (con el tope diario)
  // se llama al acabar una despedida (no escapada/liberacion): va al Santuario
  void (*onRetire)(const PetRecord &r) = nullptr;
  void toRecord(PetRecord &r) const;
  void fromRecord(const PetRecord &r);  // nuevo compañero desde el Santuario
  void registerHatched(int16_t dex, bool sh);  // nacido en la Guarderia
  // Año Nuevo: premio de la tienda (suma con tope 0-100, corazones y guarda)
  void applyBoost(int8_t dFull, int8_t dJoy, int8_t dEne, int8_t dHyg);
  bool canSwapAny() const { return ceremony == CER_NONE; }
  bool canSwap() const { return !isEgg() && ceremony == CER_NONE && !evolving(); }
  // huevo activo -> Guarderia (especie y shiny ocultos)
  int16_t eggSpecies() const { return eggTarget; }
  bool eggIsShiny() const { return eggShiny; }

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  void feed();              // baya roja (compatibilidad)
  void feedBerry(uint8_t color);  // 0 roja, 1 azul, 2 verde
  void feedCandy();
  // donut: la comida favorita de la linea de Bumpy
  bool lovesDonuts() const {
#ifdef DEX_CUSTOM_FIRST
    return !isEgg() && speciesId >= DEX_CUSTOM_FIRST;
#else
    return false;
#endif
  }
  void feedDonut();
  bool showDonutLove() const { return timeLeft(donutUntil) > 0; }
  // juego de memoria: entrena la DEF
  uint8_t memoryResult(uint16_t rounds);
  // combates
  bool canDailyBattle() const;      // no lo ha hecho hoy y tiene fuerzas
  bool tooTiredToBattle() const { return energy < 20; }
  void dailyBattleResult(bool won); // aplica premio, racha y XP
  void startAdventure();            // gasta energia
  void adventureResult(uint16_t wavesCleared);
  void addXp(uint32_t minutes);     // XP extra: sube de nivel antes (no envejece)
  bool showLearned() const { return learnedMove >= 0 && timeLeft(learnedUntil) > 0; }
  bool lovesBerry(uint8_t color) const {
    return !isEgg() && (speciesId % 3) == color;  // gusto oculto por especie
  }
  void playResult(uint16_t fullScore);  // recompensa del minijuego (entrena VEL)
  uint8_t trainStrength(uint16_t hits);  // saco de entrenamiento (entrena FUE)

  // stats de combate: base real de gen 1 x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  void play();
  void toggleLight();  // dormir / despertar
  void clean();
  void caress();  // tocar al bicho
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg();   // empezar de cero con un inicial aleatorio
  void release();  // soltar (pulsacion larga + confirmar)
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)

  bool isEgg() const { return speciesId < 0; }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  void evolve();              // dispara la transformacion (la llama un toque del usuario)
  bool canFarewellNow() const;  // forma final + 7 dias: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); }              // re-ofrece al subir de nivel
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; } // re-ofrece dentro de 1 dia
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void clearRanAway() { ranAwaySpecies = 0; pendingSave = true; }  // aviso ya mostrado
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  // uint16_t, no uint8_t: con MINUTES_PER_LEVEL=60 el nivel son las horas, asi
  // que un uint8_t da la vuelta a 0 en el nivel 256, a los ~10,6 dias. Y eso se
  // alcanza jugando normal, porque "quedaros juntos" permite posponer la
  // despedida indefinidamente. Se topa en 999 en vez de desbordar.
  uint16_t level() const {
    uint32_t lv = 1 + (growth + xpBonus) / MINUTES_PER_LEVEL;
    return lv > 999 ? 999 : (uint16_t)lv;
  }
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t pickEggSpecies();        // publica para poder simular tiradas (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return timeLeft(medalUntil) > 0; }
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  // ultima hora real persistida; sirve para resembrar un RTC que perdio la hora
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t syncAnchorEpoch = 0, syncAnchorMs = 0;
  bool syncAnchorReady = false;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  uint16_t evoDeclinedLv = 0;   // "mantener forma": no ofrecer evolucion hasta subir de nivel
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  uint16_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // tope diario de subida de vinculo
  uint32_t medalUntil = 0;     // celebracion de medalla en pantalla
  uint32_t milestoneUntil = 0; // celebracion de hito de racha
  uint32_t donutUntil = 0;     // "le encantan los donuts!"
  uint32_t learnedUntil = 0;   // banner de movimiento nuevo
  uint16_t movesLv = 0;        // nivel hasta el que ya se anunciaron movimientos
  void checkNewMove();

  uint32_t today() const { return clockLocalDay(lastSeenEpoch); }
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void addBond(uint8_t amt);
  void checkMedals();
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};

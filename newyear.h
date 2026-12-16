#pragma once
// Actualizacion de Año Nuevo (edicion Love Ball): monedas, Tienda, decoracion
// de casa y Expediciones con los Pokemon del Santuario. Todo se desbloquea el
// 1 de enero (o con el comando serie XNY). Contenido solo en ingles.
// Logica pura + NVS; la UI vive en village.ino. Se prueba en el PC.
#include <Arduino.h>
#include <Preferences.h>
#include "collection.h"

class Pet;

#define NY_YEAR 2027          // se abre el 1 de enero de este año (hora local)
#define NY_GIFT_COINS 250     // regalo al abrirse
#define COIN_MAX 99999

// fuentes de monedas
enum : uint8_t {
  CO_DAILY_WIN = 0, CO_DAILY_LOSS, CO_WAVE, CO_BOSS, CO_BALL, CO_MEMORY,
  CO_CARE, CO_LOGIN, CO_HATCH, CO_EXPLORE, CO_SOURCES,
};
#define CARE_COIN_CAP 30      // monedas por cuidados al dia (tope)

// ---- comida: se gasta al dar de comer y se compra en el Mercado ----
#define FOOD_KINDS 5
extern const char *const FOOD_NAMES[FOOD_KINDS];
extern const uint8_t FOOD_PRICE[FOOD_KINDS];
#define FOOD_MAX 99
#define BASKET_RED 6          // la cesta diaria trae 6 rojas + 2 de otra
#define RESCUE_SECS (4UL * 3600)

// ---- catalogo de la tienda ----
enum : uint8_t { IT_TREAT = 0, IT_DECOR, IT_EGG, IT_PAPER, IT_ACC, IT_TOY };
enum : uint8_t { DS_LEFT = 0, DS_RIGHT, DS_WALL, DS_FLOOR, DS_PAPER, DS_COUNT };  // huecos de decoracion
struct ShopItem {
  const char *name;
  const char *blurb;
  uint16_t price;
  uint8_t kind;   // IT_*
  uint8_t slot;   // DS_* (decoracion)
  int8_t full, joy, ene, hyg;  // golosinas
  uint8_t xpMin;               // golosinas: minutos de XP extra
};
#define SHOP_COUNT 34
#define SHOP_FIRST_COLLECT 6   // desde aqui: coleccionables (rotan en el escaparate del dia)
#define STOCK_N 6              // articulos del dia
#define DEAL_PCT 75            // el primero del dia, rebajado
extern const ShopItem SHOP[SHOP_COUNT];
#define DECOR_NONE 0xFF

// ---- tiempo (cambia cada 6 h, segun la estacion) ----
enum : uint8_t { W_SUN = 0, W_CLOUD, W_RAIN, W_SNOW, W_COUNT };
extern const char *const WEATHER_NAMES[W_COUNT];
uint8_t weatherAt(uint32_t day, uint8_t month, uint8_t hour);

// ---- huerto ----
#define PLOTS 3
#define SEED_KINDS 3           // semillas de baya roja, azul y verde
extern const uint8_t SEED_PRICE[SEED_KINDS];
#define GROW_SECS (6UL * 3600)   // 6 h regadas hasta dar fruto
#define WATER_SECS (3UL * 3600)  // un riego dura 3 h (la lluvia riega sola)
#define PLOT_EMPTY 0xFF
struct Plot {
  uint8_t kind = PLOT_EMPTY;
  uint8_t pad[3] = { 0, 0, 0 };
  uint32_t grow = 0;       // segundos de crecimiento acumulados
  uint32_t waterUntil = 0; // epoch hasta el que esta regada
  uint32_t last = 0;       // ultima actualizacion (epoch)
};

// ---- concursos (uno al dia, la categoria rota) ----
enum : uint8_t { CT_CUTE = 0, CT_CLEVER, CT_SPEED, CT_STRENGTH, CT_STYLE, CT_COUNT };
extern const char *const CONTEST_NAMES[CT_COUNT];
#define CONTEST_RIVALS 3
extern const uint8_t CONTEST_PRIZE[4];

// ---- expediciones ----
#define PLACE_COUNT 5
struct Place {
  const char *name;
  uint16_t minutes;
  uint8_t eggChance;   // %
  uint16_t coinsMin, coinsMax;
};
extern const Place PLACES[PLACE_COUNT];

struct Expedition {
  PetRecord who;          // el Pokemon fuera de casa (sale del Santuario)
  uint32_t startEpoch = 0;  // 0 = no hay expedicion
  uint8_t place = 0;
  uint8_t pad[3] = { 0, 0, 0 };
};

struct ExploreResult {
  uint16_t coins = 0;
  int8_t treat = -1;      // golosina encontrada (indice de SHOP) o -1
  bool egg = false;
  char story[3][72];
};

class Town {
public:
  uint32_t coins = 0;
  uint32_t totalEarned = 0;
  uint32_t careDay = 0;       // dia de las monedas por cuidados
  uint8_t careToday = 0;
  uint32_t loginDay = 0;
  uint32_t ownedDecor = 0;    // bit por indice de SHOP
  uint8_t placed[DS_COUNT] = { DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE };
  uint8_t wear = DECOR_NONE;  // accesorio puesto (indice de SHOP)
  uint32_t stockDay = 0;      // escaparate del dia
  uint8_t stock[STOCK_N] = { DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE };
  uint8_t stockN = 0;
  // huerto
  Plot plots[PLOTS];
  uint8_t seeds[SEED_KINDS] = { 3, 1, 1 };
  // concursos
  uint32_t contestDay = 0;
  uint8_t ribbons[CT_COUNT] = { 0 };
  uint8_t treats[SHOP_COUNT] = { 0 };  // golosinas guardadas (de expediciones)
  uint8_t toys = 0x03;        // juguetes que tiene (bit por TOY_*): pelota y peluche de serie
  // despensa (desde Navidad): baya roja, azul, verde, chuche, donut
  uint8_t food[FOOD_KINDS] = { 10, 3, 3, 2, 2 };
  uint32_t basketDay = 0;     // cesta de comida diaria (gratis)
  uint32_t lastRescue = 0;    // ultimo "rescate" de bayas (epoch) si se queda sin nada
  bool unlocked = false;      // Año Nuevo ya abierto (con regalo dado)
  bool forced = false;        // abierto antes de tiempo (XNY)
  Expedition exp;

  void begin();
  void save();
  void reset();

  // devuelve true justo cuando se abre (regalo de monedas incluido)
  bool checkUnlock(uint16_t year);
  bool open() const { return unlocked; }

  uint16_t earn(uint8_t source, uint16_t amount, uint32_t today);  // monedas reales ganadas
  bool spend(uint16_t amount);

  // tienda
  bool owns(uint8_t item) const;
  void refreshStock(uint32_t today);       // nuevo escaparate si cambio el dia
  uint16_t priceOf(uint8_t item) const;    // con la rebaja del dia
  bool inStock(uint8_t item) const;
  void toggleWear(uint8_t item);
  // 0 ok, 1 sin dinero, 2 ya lo tiene, 3 Guarderia llena, 4 no se puede ahora
  uint8_t buy(uint8_t item, Pet &pet, Collection &col);
  bool useTreat(uint8_t item, Pet &pet);   // golosina guardada
  void place(uint8_t item);                // pone/quita un adorno en su hueco

  // despensa
  bool hasFood(uint8_t k) const { return k < FOOD_KINDS && food[k] > 0; }
  bool useFood(uint8_t k);
  bool buyFood(uint8_t k);     // gasta monedas
  void addFood(uint8_t k, uint8_t n);
  bool dailyBasket(uint32_t today);              // true si llego la cesta de hoy
  bool rescueFood(uint32_t nowEpoch, uint8_t fullness);  // nunca pasa hambre sin salida
  bool pantryEmpty() const;

  // huerto
  uint8_t plotStage(uint8_t i) const;      // 0 vacio, 1 semilla, 2 brote, 3 flor, 4 listo
  bool plant(uint8_t i, uint8_t seed, uint32_t nowEpoch);
  bool water(uint8_t i, uint32_t nowEpoch);
  bool watered(uint8_t i, uint32_t nowEpoch) const { return i < PLOTS && plots[i].waterUntil > nowEpoch; }
  bool gardenUpdate(uint32_t nowEpoch, uint8_t weather);  // true si algo cambio de fase
  uint8_t harvest(uint8_t i, bool &golden);  // bayas recogidas (0 si no estaba listo)
  bool buySeed(uint8_t k);

  // concursos
  bool contestDone(uint32_t today) const { return contestDay == today; }
  // 0..4: puesto (0 = primero); da premio y lazo
  uint8_t finishContest(uint32_t today, uint8_t cat, uint16_t score, const uint16_t rivals[CONTEST_RIVALS]);

  // expediciones
  bool exploring() const { return exp.startEpoch != 0; }
  uint32_t exploreMinutesLeft(uint32_t nowEpoch) const;
  bool exploreDone(uint32_t nowEpoch) const { return exploring() && exploreMinutesLeft(nowEpoch) == 0; }
  bool startExplore(uint8_t sanctIdx, uint8_t place, uint32_t nowEpoch, Collection &col);
  // vuelve a casa: premios + historia; el Pokemon regresa al Santuario
  bool finishExplore(uint32_t nowEpoch, uint32_t today, Collection &col, Pet &pet, ExploreResult &out);

private:
  Preferences prefs;
};

// historia de la expedicion (plantillas segun lugar y personalidad)
void exploreStory(const PetRecord &who, uint8_t place, const ExploreResult &r, char out[3][72]);

// concursos: puntos de la mascota (sin la actuacion) y de los rivales del dia
uint8_t contestCategory(uint32_t today, bool withStyle = true);  // Estilo solo con la Tienda abierta
uint16_t contestBase(const Pet &p, const Town &t, uint8_t cat);  // 0..70
void contestRivals(uint32_t today, uint16_t out[CONTEST_RIVALS], int16_t species[CONTEST_RIVALS]);

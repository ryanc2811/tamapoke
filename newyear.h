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

// ---- catalogo de la tienda ----
enum : uint8_t { IT_TREAT = 0, IT_DECOR, IT_EGG };
enum : uint8_t { DS_LEFT = 0, DS_RIGHT, DS_WALL, DS_FLOOR, DS_COUNT };  // huecos de decoracion
struct ShopItem {
  const char *name;
  const char *blurb;
  uint16_t price;
  uint8_t kind;   // IT_*
  uint8_t slot;   // DS_* (decoracion)
  int8_t full, joy, ene, hyg;  // golosinas
  uint8_t xpMin;               // golosinas: minutos de XP extra
};
#define SHOP_COUNT 16
extern const ShopItem SHOP[SHOP_COUNT];
#define DECOR_NONE 0xFF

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
  uint8_t placed[DS_COUNT] = { DECOR_NONE, DECOR_NONE, DECOR_NONE, DECOR_NONE };
  uint8_t treats[SHOP_COUNT] = { 0 };  // golosinas guardadas (de expediciones)
  uint8_t toys = 0x03;        // juguetes que tiene (bit por TOY_*): pelota y peluche de serie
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
  bool owns(uint8_t item) const { return item < 32 && (ownedDecor >> item) & 1; }
  // 0 ok, 1 sin dinero, 2 ya lo tiene, 3 Guarderia llena, 4 no se puede ahora
  uint8_t buy(uint8_t item, Pet &pet, Collection &col);
  bool useTreat(uint8_t item, Pet &pet);   // golosina guardada
  void place(uint8_t item);                // pone/quita un adorno en su hueco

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

#pragma once
// Cartas de la Oficina de Correos (edicion de Navidad).
// El texto vive en la SD (/mons/letters.txt o /letters.txt) para que la
// persona que regala la consola pueda escribirlas sin recompilar. Formato:
//
//   caretaker: Nurse El            <- nombre de la cuidadora de la Guarderia
//   # comentario
//   [start]                     <- disparador (ver LetterTrigger)
//   subject: Welcome home!
//   from: Nurse El
//   Texto de la carta. {pet} se cambia por el nombre del compañero.
//   Una linea en blanco = parrafo nuevo.
//
//   [nursery]                   <- frases sueltas de la cuidadora, una por linea
//   [nursery_empty]             <- frases para cuando no hay ningun huevo
//   The eggs are cosy today!
//
// Solo logica sobre un buffer en memoria: se prueba en el PC.
#include <stdint.h>
#include <stddef.h>

enum LetterTrigger : uint8_t {
  LT_NONE = 0, LT_START, LT_FIRST_HATCH, LT_FIRST_EVO, LT_FIRST_SHINY,
  LT_FIRST_WIN, LT_WAVE10, LT_NURSERY_HATCH, LT_FIRST_SANCT,
  LT_DAYS, LT_DATE, LT_COMEBACK, LT_DEX, LT_SANCT, LT_RANDOM,
  LT_FRIEND, LT_GOALS, LT_ADVENTURES,
};

struct Letter {
  uint8_t trig = LT_NONE;
  uint16_t arg = 0;       // dias, MMDD, numero...
  uint16_t hash = 0;      // identidad estable (disparador + asunto)
  const char *subject = "";  // apuntan dentro del buffer (terminadas en 0)
  const char *from = "";
  const char *body = "";
};

#define LETTERS_MAX 64
#define NURSERY_LINES_MAX 24

struct LetterBook {
  char caretaker[20] = "Nurse El";
  Letter letters[LETTERS_MAX];
  uint8_t count = 0;
  const char *nursery[NURSERY_LINES_MAX];
  uint8_t nurseryN = 0;
  const char *nurseryEmpty[NURSERY_LINES_MAX];  // [nursery_empty]: sin huevos
  uint8_t nurseryEmptyN = 0;
  // el buffer se modifica (len bytes de texto + 1 libre al final) (se cortan cadenas): debe vivir mientras se use
  void parse(char *buf, size_t len);
  const Letter *find(uint16_t hash) const;
  const Letter *findMail(uint16_t mailHash, uint16_t year) const;  // por id del buzon
};

// estado del juego para decidir que cartas tocan
struct LetterCtx {
  uint32_t daysTogether = 0;  // dias desde el primer arranque
  uint16_t monthDay = 0;      // MMDD de hoy
  uint16_t year = 0;
  uint32_t awayDays = 0;      // dias que estuvo sin encender antes de hoy
  uint32_t events = 0;        // EV_* (collection.h)
  uint16_t dexCount = 0;
  uint16_t sanctCount = 0;
  bool newDay = false;        // primera comprobacion de hoy (cartas al azar)
  bool clockOk = true;        // fecha real: sin ella no cuentan fechas ni dias
  uint8_t friendLv = 0;       // hito de amistad del compañero actual
  uint16_t goalsDone = 0;     // objetivos de autocuidado cumplidos (total)
  uint16_t adventures = 0;    // aventuras del compañero actual
};

// identidad con la que se guarda en el buzon (las de fecha cambian cada año)
uint16_t letterMailHash(const Letter &l, uint16_t year);
bool letterDue(const Letter &l, const LetterCtx &c);
class Collection;
// entrega al buzon las cartas que tocan; devuelve cuantas llegaron
uint8_t deliverLetters(const LetterBook &b, Collection &col, const LetterCtx &c,
                       uint32_t today, uint16_t year);
// sustituye {pet} y deja el texto listo para pintar
size_t letterFormat(const char *src, const char *petName, char *out, size_t cap);

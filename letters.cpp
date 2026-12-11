#include "letters.h"
#include "collection.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <Arduino.h>  // random()

static char *trim(char *s) {
  while (*s == ' ' || *s == '\t') s++;
  char *e = s + strlen(s);
  while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) *--e = 0;
  return s;
}

static bool startsWithCI(const char *s, const char *p) {
  for (; *p; s++, p++)
    if (tolower((unsigned char)*s) != *p) return false;
  return true;
}

static uint16_t crc16(const char *s, uint16_t crc) {
  for (; *s; s++) {
    crc ^= (uint8_t)*s << 8;
    for (int i = 0; i < 8; i++) crc = crc & 0x8000 ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}

static uint8_t parseTrigger(const char *t, uint16_t &arg) {
  static const struct { const char *name; uint8_t trig; } SIMPLE[] = {
    { "start", LT_START }, { "first_hatch", LT_FIRST_HATCH },
    { "first_evolution", LT_FIRST_EVO }, { "first_shiny", LT_FIRST_SHINY },
    { "first_battle_win", LT_FIRST_WIN }, { "wave_10", LT_WAVE10 },
    { "nursery_hatch", LT_NURSERY_HATCH }, { "first_sanctuary", LT_FIRST_SANCT },
    { "random", LT_RANDOM },
  };
  arg = 0;
  for (auto &s : SIMPLE)
    if (!strcmp(t, s.name)) return s.trig;
  const char *colon = strchr(t, ':');
  if (!colon) return LT_NONE;
  const char *v = colon + 1;
  size_t k = colon - t;
  if (k == 4 && !strncmp(t, "date", 4)) {
    int m = atoi(v);
    const char *d = strchr(v, '-');
    if (!d) return LT_NONE;
    int dd = atoi(d + 1);
    if (m < 1 || m > 12 || dd < 1 || dd > 31) return LT_NONE;
    arg = (uint16_t)(m * 100 + dd);
    return LT_DATE;
  }
  int n = atoi(v);
  if (n < 0 || n > 65535 || !isdigit((unsigned char)*v)) return LT_NONE;
  arg = (uint16_t)n;
  if (k == 4 && !strncmp(t, "days", 4)) return LT_DAYS;
  if (k == 8 && !strncmp(t, "comeback", 8)) return arg ? LT_COMEBACK : LT_NONE;
  if (k == 3 && !strncmp(t, "dex", 3)) return LT_DEX;
  if (k == 9 && !strncmp(t, "sanctuary", 9)) return LT_SANCT;
  if (k == 10 && !strncmp(t, "friendship", 10)) return arg && arg <= 5 ? LT_FRIEND : LT_NONE;
  if (k == 5 && !strncmp(t, "goals", 5)) return LT_GOALS;
  if (k == 10 && !strncmp(t, "adventures", 10)) return LT_ADVENTURES;
  return LT_NONE;
}

void LetterBook::parse(char *buf, size_t len) {
  count = 0;
  nurseryN = 0;
  nurseryEmptyN = 0;
  enum { NONE, LETTER, NURSERY, NURSERY_EMPTY } sec = NONE;
  Letter *cur = nullptr;
  char *bodyStart = nullptr, *bodyEnd = nullptr;
  auto finish = [&]() {
    if (cur) {
      if (bodyEnd) *bodyEnd = 0;
      cur->body = bodyStart ? bodyStart : "";
      // sin texto no hay carta
      if (!*cur->body && !*cur->subject) count--;
    }
    cur = nullptr;
    bodyStart = bodyEnd = nullptr;
  };
  char *p = buf, *end = buf + len;
  // BOM de UTF-8
  if (len >= 3 && (uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB && (uint8_t)p[2] == 0xBF) p += 3;
  while (p < end) {
    char *nl = (char *)memchr(p, '\n', end - p);
    char *lineEnd = nl ? nl : end;
    char *raw = p;
    p = nl ? nl + 1 : end;
    // la linea se termina en 0 sobre el '\n' (o el final del buffer)
    *lineEnd = 0;  // en la ultima linea escribe buf[len]: el buffer trae 1 byte extra
    char *line = trim(raw);
    if (*line == '#') continue;  // comentario (tambien dentro de una carta)
    if (*line == '[') {
      finish();
      char *close = strchr(line, ']');
      if (!close) { sec = NONE; continue; }
      *close = 0;
      char *tag = trim(line + 1);
      for (char *c = tag; *c; c++) *c = (char)tolower((unsigned char)*c);
      if (!strcmp(tag, "nursery")) { sec = NURSERY; continue; }
      if (!strcmp(tag, "nursery_empty")) { sec = NURSERY_EMPTY; continue; }
      uint16_t arg;
      uint8_t t = parseTrigger(tag, arg);
      if (t == LT_NONE || count >= LETTERS_MAX) { sec = NONE; continue; }
      sec = LETTER;
      cur = &letters[count++];
      *cur = Letter();
      cur->trig = t;
      cur->arg = arg;
      continue;
    }
    if (sec == NONE) {
      if (startsWithCI(line, "caretaker:")) {
        char *v = trim(line + 10);
        strncpy(caretaker, v, sizeof(caretaker) - 1);
        caretaker[sizeof(caretaker) - 1] = 0;
      }
      continue;
    }
    if (sec == NURSERY) {
      if (*line && *line != '#' && nurseryN < NURSERY_LINES_MAX) nursery[nurseryN++] = line;
      continue;
    }
    if (sec == NURSERY_EMPTY) {
      if (*line && *line != '#' && nurseryEmptyN < NURSERY_LINES_MAX) nurseryEmpty[nurseryEmptyN++] = line;
      continue;
    }
    // carta: cabeceras antes del cuerpo
    if (!bodyStart) {
      if (startsWithCI(line, "subject:")) { cur->subject = trim(line + 8); continue; }
      if (startsWithCI(line, "from:")) { cur->from = trim(line + 5); continue; }
      if (!*line) continue;  // lineas en blanco antes del texto
    }
    // cuerpo: se recompone en el sitio uniendo lineas con '\n'
    if (!bodyStart) {
      bodyStart = raw;
      bodyEnd = raw;
    } else {
      *bodyEnd++ = '\n';
    }
    size_t n = strlen(line);
    memmove(bodyEnd, line, n);
    bodyEnd += n;
  }
  finish();
  // quita saltos de linea finales y calcula identidades
  for (uint8_t i = 0; i < count; i++) {
    Letter &l = letters[i];
    char *b = (char *)l.body;
    size_t n = strlen(b);
    while (n && b[n - 1] == '\n') b[--n] = 0;
    char key[16];
    key[0] = (char)l.trig;
    key[1] = (char)(l.arg >> 8 | 1);
    key[2] = (char)(l.arg | 1);
    key[3] = 0;
    uint16_t h = crc16(key, 0xFFFF);
    h = crc16(l.subject, h);
    if (!*l.subject) h = crc16(l.body, h);
    l.hash = h ? h : 1;
  }
}

const Letter *LetterBook::find(uint16_t hash) const {
  for (uint8_t i = 0; i < count; i++)
    if (letters[i].hash == hash) return &letters[i];
  return nullptr;
}

const Letter *LetterBook::findMail(uint16_t mailHash, uint16_t year) const {
  for (uint8_t i = 0; i < count; i++) {
    if (letters[i].hash == mailHash) return &letters[i];
    // las de fecha llevan el año mezclado: prueba este y los anteriores
    if (letters[i].trig == LT_DATE)
      for (uint16_t y = year; y + 10 > year && y > 2000; y--)
        if (letterMailHash(letters[i], y) == mailHash) return &letters[i];
  }
  return nullptr;
}

uint8_t deliverLetters(const LetterBook &b, Collection &col, const LetterCtx &c,
                       uint32_t today, uint16_t year) {
  uint8_t n = 0;
  for (uint8_t i = 0; i < b.count; i++) {
    const Letter &l = b.letters[i];
    if (l.trig == LT_RANDOM || !letterDue(l, c)) continue;
    if (col.deliver(letterMailHash(l, year), today)) n++;
  }
  // como mucho una carta al azar al dia, con 1 de 4 de probabilidad
  if (c.newDay && col.lastRandomLetterDay != today) {
    col.lastRandomLetterDay = today;
    if (random(4) == 0) {
      uint8_t cand[LETTERS_MAX], k = 0;
      for (uint8_t i = 0; i < b.count; i++)
        if (b.letters[i].trig == LT_RANDOM && !col.hasMail(b.letters[i].hash)) cand[k++] = i;
      if (k && col.deliver(b.letters[cand[random(k)]].hash, today)) n++;
    }
    col.save();
  }
  return n;
}

uint16_t letterMailHash(const Letter &l, uint16_t year) {
  if (l.trig != LT_DATE) return l.hash;
  uint16_t h = (uint16_t)(l.hash ^ (year * 2654435761u >> 16));
  return h ? h : 1;
}

bool letterDue(const Letter &l, const LetterCtx &c) {
  switch (l.trig) {
    case LT_START: return true;
    case LT_FIRST_HATCH: return c.events & EV_FIRST_HATCH;
    case LT_FIRST_EVO: return c.events & EV_FIRST_EVO;
    case LT_FIRST_SHINY: return c.events & EV_FIRST_SHINY;
    case LT_FIRST_WIN: return c.events & EV_FIRST_WIN;
    case LT_WAVE10: return c.events & EV_WAVE10;
    case LT_NURSERY_HATCH: return c.events & EV_NURSERY_HATCH;
    case LT_FIRST_SANCT: return c.events & EV_FIRST_SANCT;
    case LT_DAYS: return c.clockOk && c.daysTogether >= l.arg;
    case LT_DATE: return c.clockOk && c.monthDay == l.arg;
    case LT_COMEBACK: return c.clockOk && c.awayDays >= l.arg;
    case LT_DEX: return c.dexCount >= l.arg;
    case LT_SANCT: return c.sanctCount >= l.arg;
    case LT_FRIEND: return c.friendLv >= l.arg;
    case LT_GOALS: return c.goalsDone >= l.arg;
    case LT_ADVENTURES: return c.adventures >= l.arg;
    default: return false;  // LT_RANDOM se elige aparte
  }
}

size_t letterFormat(const char *src, const char *petName, char *out, size_t cap) {
  if (!cap) return 0;
  size_t o = 0;
  while (*src && o + 1 < cap) {
    if (!strncmp(src, "{pet}", 5)) {
      for (const char *q = petName; *q && o + 1 < cap; q++) out[o++] = *q;
      src += 5;
      continue;
    }
    out[o++] = *src++;
  }
  out[o] = 0;
  return o;
}

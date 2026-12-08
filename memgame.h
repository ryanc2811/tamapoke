#pragma once
// Juego de memoria (Simon con bayas): logica pura, la UI esta en TamaPoke.ino.
#include <Arduino.h>

struct MemGame {
  static const uint8_t MAX = 64;
  static const uint8_t PADS = 4;
  uint8_t seq[MAX];
  uint8_t len = 0;     // longitud de la secuencia actual (= ronda)
  uint8_t pos = 0;     // cuantos ha repetido bien en esta ronda
  bool over = false;

  void start() { len = 0; pos = 0; over = false; grow(); }
  void grow() {
    if (len < MAX) seq[len++] = (uint8_t)random(PADS);
    pos = 0;
  }
  // rondas superadas (la actual no cuenta hasta completarla)
  uint16_t rounds() const { return len ? len - 1 : 0; }
  // toque del jugador: 1 bien (sigue), 2 ronda completa (crece), 0 fallo (fin)
  uint8_t tap(uint8_t pad) {
    if (over || len == 0) return 0;
    if (pad != seq[pos]) { over = true; return 0; }
    if (++pos >= len) {
      if (len >= MAX) { over = true; return 2; }  // memoria perfecta: se acaba ganando
      grow();
      return 2;
    }
    return 1;
  }
  // ritmo de la demostracion: mas rapido en rondas altas
  uint16_t stepOnMs() const { int v = 520 - (int)len * 18; return v < 240 ? 240 : (uint16_t)v; }
  uint16_t stepOffMs() const { return stepOnMs() / 3; }
};

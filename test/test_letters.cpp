// Tests del parser de cartas y de la entrega al buzon.
#include "framework.h"
#include "shim/Arduino.h"
#include "../letters.h"
#include "../collection.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>

static char *dupBuf(const char *s) {
  size_t n = strlen(s);
  char *b = (char *)malloc(n + 1);
  memcpy(b, s, n + 1);
  return b;
}

static const char *SAMPLE =
  "caretaker: Holly\r\n"
  "# comentario\n"
  "[start]\n"
  "subject: Welcome!\n"
  "from: Holly\n"
  "\n"
  "Line one\n"
  "line two\n"
  "\n"
  "Para two {pet}\n"
  "\n"
  "[date:12-25]\n"
  "subject: Xmas\n"
  "Merry!\n"
  "[days:30]\n"
  "subject: A month\n"
  "Thirty days\n"
  "[bogus]\n"
  "ignored\n"
  "[random]\n"
  "subject: Hi\n"
  "Hello\n"
  "[nursery]\n"
  "Warm eggs.\n"
  "\n"
  "Wiggle!";  // sin salto final

TEST(letters, parsea_cabeceras_y_cuerpo) {
  char *b = dupBuf(SAMPLE);
  LetterBook lb;
  lb.parse(b, strlen(SAMPLE));
  CHECK(strcmp(lb.caretaker, "Holly") == 0);
  CHECK_EQ(lb.count, (uint8_t)4);
  CHECK_EQ(lb.letters[0].trig, (uint8_t)LT_START);
  CHECK(strcmp(lb.letters[0].subject, "Welcome!") == 0);
  CHECK(strcmp(lb.letters[0].from, "Holly") == 0);
  CHECK(strcmp(lb.letters[0].body, "Line one\nline two\n\nPara two {pet}") == 0);
  CHECK_EQ(lb.letters[1].trig, (uint8_t)LT_DATE);
  CHECK_EQ(lb.letters[1].arg, (uint16_t)1225);
  CHECK_EQ(lb.letters[2].arg, (uint16_t)30);
  CHECK_EQ(lb.nurseryN, (uint8_t)2);
  CHECK(strcmp(lb.nursery[1], "Wiggle!") == 0);
  // ids distintos y estables
  CHECK(lb.letters[0].hash != lb.letters[1].hash);
  char *b2 = dupBuf(SAMPLE);
  LetterBook lb2;
  lb2.parse(b2, strlen(SAMPLE));
  CHECK_EQ(lb2.letters[0].hash, lb.letters[0].hash);
  free(b);
  free(b2);
}

TEST(letters, plantilla_del_repo_es_valida) {
  FILE *f = fopen("../tools/sdcard/letters.txt", "rb");
  CHECK(f != nullptr);
  if (!f) return;
  std::string s;
  char tmp[512];
  size_t n;
  while ((n = fread(tmp, 1, sizeof(tmp), f)) > 0) s.append(tmp, n);
  fclose(f);
  char *b = dupBuf(s.c_str());
  LetterBook lb;
  lb.parse(b, s.size());
  CHECK(lb.count >= 5);
  CHECK(lb.nurseryN >= 3);
  for (uint8_t i = 0; i < lb.count; i++) {
    CHECK(*lb.letters[i].subject);
    CHECK(*lb.letters[i].body);
    for (uint8_t j = 0; j < i; j++) CHECK(lb.letters[i].hash != lb.letters[j].hash);
  }
  free(b);
}

TEST(letters, formato_sustituye_pet) {
  char out[64];
  letterFormat("Hi {pet}, {pet}!", "Bumpy", out, sizeof(out));
  CHECK(strcmp(out, "Hi Bumpy, Bumpy!") == 0);
  letterFormat("{pet}{pet}{pet}", "ABCDEFGH", out, 10);
  CHECK_EQ(strlen(out), (size_t)9);
}

TEST(letters, entrega_segun_disparador) {
  mockNvsReset();
  char *b = dupBuf(SAMPLE);
  LetterBook lb;
  lb.parse(b, strlen(SAMPLE));
  Collection col;
  col.begin();
  LetterCtx c;
  c.monthDay = 1201;
  c.year = 2026;
  c.daysTogether = 0;
  mockForceRandom(1);  // sin carta al azar
  c.newDay = true;
  CHECK_EQ(deliverLetters(lb, col, c, 100, 2026), (uint8_t)1);  // solo [start]
  CHECK_EQ(deliverLetters(lb, col, c, 100, 2026), (uint8_t)0);  // no se repite
  c.daysTogether = 30;
  c.monthDay = 1225;
  CHECK_EQ(deliverLetters(lb, col, c, 130, 2026), (uint8_t)2);
  // navidad del año siguiente: vuelve a llegar
  c.year = 2027;
  CHECK_EQ(deliverLetters(lb, col, c, 495, 2027), (uint8_t)1);
  CHECK(lb.findMail(col.mail[col.mailN - 1].hash, 2027) == &lb.letters[1]);
  // carta al azar: un dia nuevo con la tirada a favor
  mockForceRandom(0);
  c.monthDay = 101;
  CHECK_EQ(deliverLetters(lb, col, c, 496, 2027), (uint8_t)1);
  CHECK_EQ(deliverLetters(lb, col, c, 496, 2027), (uint8_t)0);  // una al dia
  mockClearForcedRandom();
  CHECK_EQ(col.unreadCount(), (uint8_t)5);
  free(b);
}

TEST(letters, archivo_vacio_o_raro_no_rompe) {
  char empty[1] = { 0 };
  LetterBook lb;
  lb.parse(empty, 0);
  CHECK_EQ(lb.count, (uint8_t)0);
  const char *weird = "[start\n[days:x]\nbody\n[date:13-40]\nx\n[]\n\n[start]\n";
  char *b = dupBuf(weird);
  lb.parse(b, strlen(weird));
  CHECK_EQ(lb.count, (uint8_t)0);  // [start] sin texto no cuenta
  free(b);
}

// sin fecha real (RTC con la fecha de reserva, 1 de enero) no llegan las
// cartas por fecha, dias ni vuelta: solo las de sucesos
TEST(letters, sin_fecha_real_no_hay_cartas_por_fecha) {
  mockNvsReset();
  char *b = dupBuf(SAMPLE);
  LetterBook lb;
  lb.parse(b, strlen(SAMPLE));
  Collection col;
  col.begin();
  LetterCtx c;
  c.monthDay = 1225;
  c.daysTogether = 400;
  c.year = 2026;
  c.clockOk = false;
  mockForceRandom(1);
  CHECK_EQ(deliverLetters(lb, col, c, 100, 2026), (uint8_t)1);  // solo [start]
  c.clockOk = true;
  CHECK_EQ(deliverLetters(lb, col, c, 100, 2026), (uint8_t)2);  // ahora navidad y days:30
  mockClearForcedRandom();
  free(b);
}

TEST(letters, frases_sin_huevos_y_comentarios) {
  const char *s = "[random]\nsubject: Hi\nHello\n# nota para mi\n[nursery_empty]\nQuiet!\n# otra\n[nursery]\nWarm.\n";
  char *b = dupBuf(s);
  LetterBook lb;
  lb.parse(b, strlen(s));
  CHECK_EQ(lb.count, (uint8_t)1);
  CHECK(strcmp(lb.letters[0].body, "Hello") == 0);  // el comentario no entra en la carta
  CHECK_EQ(lb.nurseryEmptyN, (uint8_t)1);
  CHECK(strcmp(lb.nurseryEmpty[0], "Quiet!") == 0);
  CHECK_EQ(lb.nurseryN, (uint8_t)1);
  free(b);
}

TEST(letters, disparadores_de_compania) {
  const char *s = "[friendship:3]\nsubject: Close\nYes\n[goals:10]\nsubject: Ten\nYay\n[adventures:5]\nsubject: Five\nGo\n[friendship:9]\nsubject: Bad\nNo\n";
  char *b = dupBuf(s);
  LetterBook lb;
  lb.parse(b, strlen(s));
  CHECK_EQ(lb.count, (uint8_t)3);
  LetterCtx c;
  c.friendLv = 2;
  CHECK(!letterDue(lb.letters[0], c));
  c.friendLv = 3;
  CHECK(letterDue(lb.letters[0], c));
  c.goalsDone = 10;
  CHECK(letterDue(lb.letters[1], c));
  c.adventures = 4;
  CHECK(!letterDue(lb.letters[2], c));
  free(b);
}

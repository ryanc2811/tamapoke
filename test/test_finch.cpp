// Tests de la compañia estilo Finch: objetivos, energia, animo, aventuras,
// album, amistad y el modo amable de la mascota.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../collection.h"
#include "../finch.h"
#include <string.h>

static void freshPet(Pet &p) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();
}

TEST(finch, dias_de_objetivo) {
  CHECK_EQ(parseGoalDays("daily"), (uint8_t)0x7F);
  CHECK_EQ(parseGoalDays(" Mon, Wed and FRI "), (uint8_t)0x15);
  CHECK_EQ(parseGoalDays("weekends"), (uint8_t)0x60);
  CHECK_EQ(parseGoalDays("weekdays"), (uint8_t)0x1F);
  CHECK_EQ(parseGoalDays("whenever"), (uint8_t)0x7F);
  char s[32];
  goalDaysText(0x15, s, sizeof(s));
  CHECK(strcmp(s, "Mo We Fr") == 0);
  goalDaysText(0x7F, s, sizeof(s));
  CHECK(strcmp(s, "Every day") == 0);
}

TEST(finch, importa_goals_txt_y_respeta_sus_cambios) {
  mockNvsReset();
  Companion c;
  c.begin();
  c.importGoals(nullptr);  // sin fichero: los de serie
  CHECK(c.goalN >= 5);
  const char *f = "# mis objetivos\nDrink water | daily\n- Yoga | mon wed\n\nRead a chapter\n";
  c.importGoals(f);
  CHECK_EQ(c.goalN, (uint8_t)3);
  CHECK(strcmp(c.goals[1].text, "Yoga") == 0);
  CHECK_EQ(c.goals[1].days, (uint8_t)0x05);
  c.addGoal("Call mum", 0x7F);
  c.markEdited();
  c.importGoals("Something else\n");  // ella ya los edito: no se pisan
  CHECK_EQ(c.goalN, (uint8_t)4);
  Companion d;
  d.begin();
  CHECK_EQ(d.goalN, (uint8_t)4);
  CHECK(strcmp(d.goals[3].text, "Call mum") == 0);
}

TEST(finch, objetivos_de_hoy_y_energia) {
  mockNvsReset();
  Companion c;
  c.begin();
  c.importGoals("A | daily\nB | sat sun\nC | daily\n");
  uint8_t l[GOAL_MAX];
  CHECK_EQ(c.todayList(0, l), (uint8_t)2);  // lunes: A y C
  CHECK_EQ(c.todayList(5, l), (uint8_t)3);  // sabado: los tres
  c.goals[2].on = 0;
  CHECK_EQ(c.todayList(0, l), (uint8_t)1);  // desactivado
  c.goals[2].on = 1;
  CHECK_EQ(c.remainingToday(0, 10), (uint8_t)2);
  CHECK(c.toggleGoal(0, 10) > 0);
  CHECK_EQ(c.energy, (uint8_t)GOAL_ENERGY);
  CHECK(c.isDone(0, 10));
  CHECK_EQ(c.remainingToday(0, 10), (uint8_t)1);
  CHECK_EQ(c.toggleGoal(0, 10), (uint8_t)0);  // desmarcar no resta energia
  CHECK_EQ(c.energy, (uint8_t)GOAL_ENERGY);
  CHECK(!c.isDone(0, 11));                    // dia nuevo: limpio
  for (int i = 0; i < 10; i++) c.toggleGoal(0, 11 + i * 0), c.toggleGoal(0, 11);
  CHECK(c.energy <= ENERGY_FULL);
}

TEST(finch, topes_de_energia_y_nunca_obliga) {
  mockNvsReset();
  Companion c;
  c.begin();
  int got = 0;
  for (int i = 0; i < 50; i++) got += c.addEnergy(EN_CARE, 2, 5);
  CHECK_EQ(got, CARE_ENERGY_CAP);
  got = 0;
  for (int i = 0; i < 50; i++) got += c.addEnergy(EN_GAME, 5, 5);
  CHECK_EQ(got, GAME_ENERGY_CAP);
  CHECK_EQ(c.addEnergy(EN_BREATHE, 10, 5), (uint8_t)10);
  CHECK_EQ(c.addEnergy(EN_BREATHE, 10, 5), (uint8_t)0);  // una vez al dia
  // sin objetivos tambien se llena (cuidados + juegos + dias): no es obligatorio
  for (uint32_t d = 6; d < 9 && !c.adventureReady(); d++) {
    c.addEnergy(EN_CARE, 30, d);
    c.addEnergy(EN_GAME, 30, d);
  }
  CHECK(c.adventureReady());
}

TEST(finch, borrar_objetivo_mueve_los_hechos) {
  mockNvsReset();
  Companion c;
  c.begin();
  c.importGoals("A\nB\nC\n");
  c.toggleGoal(2, 3);
  c.removeGoal(1);
  CHECK_EQ(c.goalN, (uint8_t)2);
  CHECK(c.isDone(1, 3));  // C sigue hecho en su nuevo sitio
  CHECK(!c.isDone(0, 3));
}

TEST(finch, animo_y_calendario) {
  mockNvsReset();
  Companion c;
  c.begin();
  c.setMood(20000, false, MOOD_GOOD);
  c.setMood(20000, true, MOOD_LOW);
  CHECK_EQ(c.moodOf(20000, false), (uint8_t)MOOD_GOOD);
  CHECK_EQ(c.moodOf(20000, true), (uint8_t)MOOD_LOW);
  CHECK_EQ(c.moodOf(20000 + MOOD_DAYS, false), (uint8_t)MOOD_NONE);  // otro dia, mismo hueco
  Companion d;
  d.begin();
  CHECK_EQ(d.moodOf(20000, true), (uint8_t)MOOD_LOW);
  for (int m = 1; m < MOOD_COUNT; m++) CHECK(strlen(moodReply(m)) > 5);
}

TEST(finch, aventura_desarrolla_intereses) {
  Pet p;
  freshPet(p);
  Companion c;
  c.begin();
  c.energy = ENERGY_FULL;
  uint8_t s = c.pickStory();
  CHECK(s < STORY_COUNT);
  uint8_t before = p.interest[STORIES[s].intB];
  AdventureResult r;
  c.finishAdventure(s, true, p, 50, r);
  CHECK_EQ(c.energy, (uint8_t)0);
  CHECK_EQ(p.interest[STORIES[s].intB], (uint8_t)(before + 2));
  CHECK_EQ(p.adventures, (uint16_t)1);
  CHECK(r.coins >= 15 && r.coins <= 40);
  CHECK_EQ(c.memN, (uint8_t)1);
  CHECK_EQ(c.mem[0].uid, p.uid);
  CHECK(c.pickStory() != s || STORY_COUNT == 1);
}

TEST(finch, historias_caben_en_pantalla) {
  for (int i = 0; i < STORY_COUNT; i++) {
    CHECK(strlen(STORIES[i].intro) <= 96);
    CHECK(strlen(STORIES[i].choiceA) <= 20);
    CHECK(strlen(STORIES[i].choiceB) <= 20);
    CHECK(strlen(STORIES[i].outA) <= 60);
    CHECK(strlen(STORIES[i].outB) <= 60);
    CHECK(STORIES[i].intA < INT_COUNT && STORIES[i].intB < INT_COUNT);
  }
}

TEST(finch, album_lleno_descarta_el_mas_antiguo) {
  mockNvsReset();
  Companion c;
  c.begin();
  for (int i = 0; i < MEM_MAX + 5; i++) c.remember(i, MEM_OTHER, 1, 7, "x");
  CHECK_EQ(c.memN, (uint8_t)MEM_MAX);
  CHECK_EQ(c.mem[0].day, (uint32_t)5);
}

TEST(finch, niveles_de_amistad) {
  CHECK_EQ(friendLevelFor(0), (uint8_t)0);
  CHECK_EQ(friendLevelFor(10), (uint8_t)1);
  CHECK_EQ(friendLevelFor(74), (uint8_t)3);
  CHECK_EQ(friendLevelFor(100), (uint8_t)5);
}

TEST(finch, cada_pokemon_guarda_su_personalidad) {
  Pet p;
  freshPet(p);
  CHECK(p.uid != 0);
  p.interest[INT_MUSIC] = 9;
  p.favFood = 3;
  p.friendLv = 2;
  p.adventures = 4;
  PetRecord r;
  p.toRecord(r);
  Pet q;
  freshPet(q);
  q.fromRecord(r);
  CHECK_EQ(q.uid, p.uid);
  CHECK_EQ(q.interest[INT_MUSIC], (uint8_t)9);
  CHECK_EQ(topInterest(q.interest), (uint8_t)INT_MUSIC);
  CHECK_EQ(q.favFood, (uint8_t)3);
  CHECK_EQ(q.friendLv, (uint8_t)2);
  CHECK_EQ(q.adventures, (uint16_t)4);
}

TEST(finch, santuario_viejo_se_migra) {
  // un blob guardado con registros mas cortos (version anterior) se lee igual
  mockNvsReset();
  Collection c;
  c.begin();
  PetRecord r;
  newbornRecord(25, false, 9, r);
  strcpy(r.nick, "Old");
  const size_t OLD = 44;
  uint8_t raw[OLD * 2];
  memcpy(raw, &r, OLD);
  memcpy(raw + OLD, &r, OLD);
  Preferences pr;
  pr.begin("tpcol", false);
  pr.putUChar("sn", 2);
  pr.putBytes("sanct", raw, sizeof(raw));
  pr.end();
  Collection d;
  d.begin();
  CHECK_EQ(d.sanctN, (uint8_t)2);
  CHECK_EQ(d.sanct[1].species, (int16_t)25);
  CHECK(strcmp(d.sanct[1].nick, "Old") == 0);
  CHECK_EQ(d.sanct[1].uid, (uint16_t)0);  // lo nuevo, por defecto
}

TEST(finch, modo_amable_sin_castigos) {
  Pet p;
  freshPet(p);
  p.gentle = true;
  uint32_t t = millis();
  for (int i = 0; i < 24 * 60; i++) {  // un dia entero sin cuidarla
    t += 60000;
    mockSetMillis(t);
    p.update(t);
    p.sleeping = false;
  }
  CHECK(p.fullness >= 20 && p.joy >= 20 && p.energy >= 20 && p.hygiene >= 20);
  CHECK_EQ(p.careMistakes, (uint8_t)0);
  CHECK(!p.canRunawayNow());
}

TEST(finch, vacaciones_congelan_las_necesidades) {
  Pet p;
  freshPet(p);
  p.holiday = true;
  uint8_t f = p.fullness, j = p.joy;
  uint32_t t = millis();
  for (int i = 0; i < 600; i++) {
    t += 60000;
    mockSetMillis(t);
    p.update(t);
  }
  CHECK_EQ(p.fullness, f);
  CHECK_EQ(p.joy, j);
}

TEST(finch, frases_sin_culpa) {
  for (uint32_t s = 0; s < 12; s++) {
    CHECK(strlen(encouragement(MOOD_NONE, 9, 0, s)) > 5);
    CHECK(strlen(encouragement(MOOD_LOW, 20, 5, s)) > 5);
    CHECK(strlen(welcomeBack(5, false, s)) > 5);
  }
}

// ---------- "Today": compañia estilo Finch ----------
// Objetivos de autocuidado, animo, energia y aventuras con eleccion,
// respiracion, mimos, album de recuerdos, perfil y ajustes. Se abre con el
// icono de la derecha en la pantalla principal. Nunca castiga: todo suma.
// Va despues de village.ino y village_ny.ino (orden alfabetico).

enum : uint8_t {
  TD_HOME = 0, TD_MOOD, TD_MOODREPLY, TD_CAL, TD_BREATHE, TD_CUDDLE, TD_BOOK, TD_PROFILE,
  TD_SETTINGS, TD_GOALS, TD_GOAL, TD_KB, TD_ADV, TD_ADVDONE,
};
uint8_t todayScr = TD_HOME;
uint8_t goalPage = 0, goalsEditPage = 0, bookPage = 0;
int8_t goalSel = -1;          // objetivo que se edita
char kbText[GOAL_TEXT] = "";
uint8_t kbLen = 0;
bool kbNewGoal = false;
uint8_t moodPicked = 0;
uint32_t scrAt = 0;           // inicio de la pantalla actual (animaciones)
uint8_t advStory = 0;
AdventureResult advRes;
uint16_t calMonthOff = 0;     // meses hacia atras en el calendario
uint32_t lastMoodPrompt = 0;  // dia*2+franja ya preguntada en esta sesion
uint8_t cuddlesToday = 0;
uint32_t cuddleDay = 0, cuddleAt = 0;
uint32_t heartsAt[6] = { 0 };
int16_t heartsX[6] = { 0 };
uint32_t lastWorldSpecies = 0xFFFF;
uint16_t lastWorldUid = 0;

#define TD_PINK 0xF2D2
#define TD_GREY 0x8410
#define TD_PAPER 0xFFDB
static const uint16_t MOOD_COL[MOOD_COUNT] = { 0xC618, 0x5DCD, 0x4E3F, 0xFEA0, 0xFC60, 0xA254 };

// ---------- utilidades ----------
static uint32_t tdToday() {
  uint32_t e = villageEpoch();
  return e ? clockLocalDay(e) : 0;
}
static struct tm tdNowTm() {
  struct tm t = {};
  uint32_t e = villageEpoch();
  if (e) clockLocalTime(e, t);
  return t;
}
static uint8_t tdWeekday() {  // 0 = lunes
  struct tm t = tdNowTm();
  return (uint8_t)((t.tm_wday + 6) % 7);
}
static const char *buddyName() { return petDisplayNameSafe(); }

static void tdTitle(const char *t) {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(TD_PAPER);
  drawFitTitle(t, 30, TD_PINK);
}

static void tdBack(int y) {
  gfx->setTextColor(TD_GREY);
  setSize(2);
  setCur(centerX("< back", 2), y);
  printT("< back");
}

static void pill(int cx, int y, int w, const char *label, uint16_t bg, uint16_t fg) {
  gfx->fillRoundRect(cx - w / 2, y, w, 40, 14, bg);
  gfx->setTextColor(fg);
  setSize(2);
  setCur(cx - textW(label, 2) / 2, y + 13);
  printT(label);
}
static bool inPill(int16_t x, int16_t y, int cx, int py, int w) {
  return x >= cx - w / 2 && x <= cx + w / 2 && y >= py - 4 && y <= py + 44;
}

// cara de animo dibujada (1 genial ... 5 dificil)
static void drawFace(int cx, int cy, int r, uint8_t mood, bool sel) {
  uint16_t c = MOOD_COL[mood < MOOD_COUNT ? mood : 0];
  gfx->fillCircle(cx, cy, r, c);
  if (sel) gfx->drawCircle(cx, cy, r + 4, UI_INK);
  gfx->fillCircle(cx - r / 3, cy - r / 5, r / 8 + 1, UI_INK);
  gfx->fillCircle(cx + r / 3, cy - r / 5, r / 8 + 1, UI_INK);
  int my = cy + r / 3;
  int w = r / 2;
  switch (mood) {
    case MOOD_GREAT:
      gfx->fillCircle(cx, my - 2, w, UI_INK);
      gfx->fillRect(cx - w, my - 2 - w, 2 * w + 1, w, c);
      break;
    case MOOD_GOOD:
      for (int i = -w; i <= w; i++) gfx->drawPixel(cx + i, my + (w * w - i * i) / (2 * w) - w / 2, UI_INK),
                                    gfx->drawPixel(cx + i, my + 1 + (w * w - i * i) / (2 * w) - w / 2, UI_INK);
      break;
    case MOOD_OKAY:
      gfx->fillRect(cx - w, my, 2 * w, 3, UI_INK);
      break;
    case MOOD_LOW:
      for (int i = -w; i <= w; i++) gfx->drawPixel(cx + i, my + (i * i) / (2 * w) - w / 4, UI_INK),
                                    gfx->drawPixel(cx + i, my + 1 + (i * i) / (2 * w) - w / 4, UI_INK);
      break;
    default:
      for (int i = -w; i <= w; i++) gfx->drawPixel(cx + i, my + (i * i) / w - w / 2, UI_INK),
                                    gfx->drawPixel(cx + i, my + 1 + (i * i) / w - w / 2, UI_INK);
      gfx->fillCircle(cx + r / 3 + 3, cy + 4, 3, 0x7DFF);  // lagrimita
      break;
  }
}

static void drawBuddy(int cx, int ground, uint8_t act, uint32_t t, uint8_t maxS) {
  if (pet.isEgg()) {
    drawNurseryEgg(cx, ground - 40, 34, UI_WHITE, false);
    return;
  }
  if (pmd.loaded) {
    if (!pmd.has(act)) act = PMD_IDLE;
    drawPmdActM(pmd, act, cx, ground, t, true, false, maxS);
    return;
  }
  const uint8_t *th = thumbs.get(pet.speciesId);
  if (th) drawThumb(th, cx - 40, ground - 80, 2, false);
}

static void hearts5(int cx, int y, uint8_t lv) {
  for (int i = 0; i < FRIEND_LEVELS; i++) {
    int x = cx - 48 + i * 24;
    if (i < lv) drawHeart(x, y, 6, TD_PINK);
    else {
      drawHeart(x, y, 6, UI_TRACK);
    }
  }
}

// ---------- franja de animo (mañana / tarde) ----------
static int8_t moodSlotNow() {  // 0 mañana, 1 tarde-noche, -1 fuera
  struct tm t = tdNowTm();
  if (t.tm_hour >= 5 && t.tm_hour < 15) return 0;
  if (t.tm_hour >= 17 || t.tm_hour < 2) return 1;
  return -1;
}

// ---------- abrir ----------
void openToday() {
  todayOpen = true;
  scrAt = millis();
  goalPage = 0;
  todayScr = TD_HOME;
  uint32_t today = tdToday();
  // saludo del dia y, con mucha amistad, un regalito
  if (today && comp.lastGreetDay != today) {
    comp.lastGreetDay = today;
    comp.save();
    if (!pet.isEgg() && pet.friendLv >= 3) {
      coinsEarn(CO_LOGIN, 10);
      char m[48];
      snprintf(m, sizeof(m), "%s has a gift: 10 coins!", buddyName());
      villageToast(m, 2600);
    }
  }
  // check-in de animo opcional, una vez por franja
  int8_t slot = moodSlotNow();
  if (comp.moodOn && today && slot >= 0 && !comp.moodOf(today, slot == 1)) {
    uint32_t key = today * 2 + slot;
    if (lastMoodPrompt != key) {
      lastMoodPrompt = key;
      todayScr = TD_MOOD;
      moodPicked = 0;
    }
  }
}

void closeToday() { todayOpen = false; }

// ---------- inicio ----------
#define GOAL_ROWS 4
#define GOAL_Y0 140
#define GOAL_RH 42
#define TD_BTN_Y 340

static void renderTodayHome() {
  tdTitle("Today");
  uint32_t now = millis(), today = tdToday();
  struct tm t = tdNowTm();
  // frase del compañero
  char line[64];
  const char *enc = encouragement(comp.moodOf(today, t.tm_hour >= 15), t.tm_hour, pet.friendLv,
                                  today + (now - scrAt) / 20000);
  drawCenteredWrap(enc, 58, 330, 20, 2, UI_INK);
  // energia de aventura
  if (comp.adventureReady() && !pet.isEgg()) {
    pill(CX, 98, 230, "Adventure time!", TD_PINK, UI_WHITE);
  } else {
    int bw = 220, bx = CX - bw / 2 + 20, by = 108;
    gfx->setTextColor(TD_GREY);
    setSize(1);
    setCur(CX - bw / 2 - 30, by + 2);
    printT("energy");
    gfx->fillRoundRect(bx, by, bw, 12, 6, UI_TRACK);
    gfx->fillRoundRect(bx, by, bw * comp.energy / ENERGY_FULL, 12, 6, 0xFE60);
  }
  // objetivos de hoy
  uint8_t list[GOAL_MAX];
  uint8_t n = comp.todayList(tdWeekday(), list);
  if (!n) {
    printCenteredFit("No goals today.", 160, 320, UI_INK);
    printCenteredFit("Rest counts too.", 192, 320, TD_GREY);
  }
  for (int k = 0; k < GOAL_ROWS; k++) {
    int j = goalPage * GOAL_ROWS + k;
    if (j >= n) break;
    uint8_t i = list[j];
    bool done = comp.isDone(i, today);
    int y = GOAL_Y0 + k * GOAL_RH;
    gfx->fillRoundRect(CX - 170, y, 340, GOAL_RH - 6, 12, done ? 0xDFFB : UI_WHITE);
    gfx->drawRoundRect(CX - 170, y, 340, GOAL_RH - 6, 12, done ? 0x5DCD : UI_TRACK);
    int cx = CX - 148, cy = y + (GOAL_RH - 6) / 2;
    gfx->drawCircle(cx, cy, 11, done ? 0x5DCD : TD_GREY);
    if (done) {
      gfx->fillCircle(cx, cy, 11, 0x5DCD);
      gfx->drawLine(cx - 5, cy, cx - 1, cy + 4, UI_WHITE);
      gfx->drawLine(cx - 1, cy + 4, cx + 6, cy - 4, UI_WHITE);
    }
    gfx->setTextColor(done ? TD_GREY : UI_INK);
    uint8_t sz = textW(comp.goals[i].text, 2) > 280 ? 1 : 2;
    setSize(sz);
    setCur(CX - 126, cy - (sz == 2 ? 8 : 4));
    printT(comp.goals[i].text);
  }
  uint8_t pages = (n + GOAL_ROWS - 1) / GOAL_ROWS;
  for (int i = 0; i < pages && pages > 1; i++) {
    int dx = CX - (pages - 1) * 6 + i * 12;
    if (i == goalPage) gfx->fillCircle(dx, 312, 3, UI_INK);
    else gfx->drawCircle(dx, 312, 3, UI_INK);
  }
  // botones
  static const char *const L[5] = { "Mood", "Breathe", "Cuddle", "Memories", "More" };
  for (int b = 0; b < 5; b++) {
    int bx = CX - 136 + b * 68;
    gfx->fillCircle(bx, TD_BTN_Y, 24, UI_WHITE);
    gfx->drawCircle(bx, TD_BTN_Y, 24, TD_PINK);
    switch (b) {
      case 0: {
        uint8_t md = comp.moodOf(today, t.tm_hour >= 15);
        drawFace(bx, TD_BTN_Y, 13, md ? md : (uint8_t)MOOD_GOOD, false);
        break;
      }
      case 1: gfx->drawCircle(bx, TD_BTN_Y, 12, 0x4E3F); gfx->drawCircle(bx, TD_BTN_Y, 7, 0x4E3F); break;
      case 2: drawHeart(bx, TD_BTN_Y - 4, 8, TD_PINK); break;
      case 3: gfx->fillRect(bx - 11, TD_BTN_Y - 9, 22, 18, 0xC3A6); gfx->drawLine(bx, TD_BTN_Y - 9, bx, TD_BTN_Y + 9, UI_WHITE); break;
      default: for (int d = -1; d <= 1; d++) gfx->fillCircle(bx + d * 8, TD_BTN_Y, 3, UI_INK); break;
    }
    gfx->setTextColor(UI_INK);
    setSize(1);
    setCur(bx - textW(L[b], 1) / 2, TD_BTN_Y + 30);
    printT(L[b]);
  }
  snprintf(line, sizeof(line), "%lu", (unsigned long)town.coins);
  drawCoin(CX - textW(line, 2) / 2 - 12, 392, 7);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(CX - textW(line, 2) / 2 + 2, 385);
  printT(line);
  tdBack(410);
}

static void homeTapT(int16_t x, int16_t y) {
  uint32_t today = tdToday();
  if (y < 52 || y > 402) { closeToday(); return; }
  if (comp.adventureReady() && !pet.isEgg() && y >= 94 && y <= 140 && abs(x - CX) < 120) {
    advStory = comp.pickStory();
    todayScr = TD_ADV;
    scrAt = millis();
    sfxPlay(SFX_TAP);
    return;
  }
  if (y >= TD_BTN_Y - 28 && y <= TD_BTN_Y + 40) {
    int b = (x - (CX - 136) + 34) / 68;
    if (b < 0 || b > 4) return;
    sfxPlay(SFX_TAP);
    scrAt = millis();
    switch (b) {
      case 0: todayScr = TD_MOOD; moodPicked = 0; break;
      case 1: todayScr = TD_BREATHE; break;
      case 2: todayScr = TD_CUDDLE; break;
      case 3: todayScr = TD_BOOK; bookPage = 0; break;
      default: todayScr = TD_SETTINGS; break;
    }
    return;
  }
  if (y >= GOAL_Y0 && y < GOAL_Y0 + GOAL_ROWS * GOAL_RH) {
    uint8_t list[GOAL_MAX];
    uint8_t n = comp.todayList(tdWeekday(), list);
    int j = goalPage * GOAL_ROWS + (y - GOAL_Y0) / GOAL_RH;
    if (j >= n) return;
    uint8_t i = list[j];
    if (comp.toggleGoal(i, today)) {
      sfxPlay(SFX_HEART);
      pet.gainBond(1);
      coinsEarn(CO_CARE, 2);
      if (!comp.remainingToday(tdWeekday(), today)) {
        char m[48];
        snprintf(m, sizeof(m), "All done today! %s is so proud.", buddyName());
        villageToast(m, 3000);
        comp.remember(today, MEM_GOALS, pet.speciesId, pet.uid, "Did every goal for the day");
      } else {
        villageToast("+energy for an adventure", 1400);
      }
    } else sfxPlay(SFX_TAP);
  }
}

// ---------- animo ----------
#define FACE_Y 210
static int faceX(int i) { return CX - 152 + i * 76; }

static void renderMood() {
  int8_t slot = moodSlotNow();
  tdTitle(slot == 0 ? "Good morning" : slot == 1 ? "Evening check-in" : "Check-in");
  drawCenteredWrap("How are you feeling?", 66, 330, 22, 2, UI_INK);
  drawBuddy(CX, 196, PMD_IDLE, millis(), 2);
  for (int i = 0; i < 5; i++) {
    drawFace(faceX(i), FACE_Y + 36, 28, i + 1, moodPicked == i + 1);
    gfx->setTextColor(UI_INK);
    setSize(1);
    setCur(faceX(i) - textW(MOOD_NAMES[i + 1], 1) / 2, FACE_Y + 72);
    printT(MOOD_NAMES[i + 1]);
  }
  printCenteredFit("Not now", 340, 200, TD_GREY);
  printCenteredFit("Just for you - nobody else sees this", 380, 330, TD_GREY);
}

static void moodTap(int16_t x, int16_t y) {
  if (y >= FACE_Y && y <= FACE_Y + 84) {
    for (int i = 0; i < 5; i++) {
      if (abs(x - faceX(i)) > 34) continue;
      uint32_t today = tdToday();
      struct tm t = tdNowTm();
      moodPicked = i + 1;
      if (today) comp.setMood(today, t.tm_hour >= 15 || t.tm_hour < 2, moodPicked);
      comp.addEnergy(EN_MOOD, 5, today);
      comp.save();
      todayScr = TD_MOODREPLY;
      scrAt = millis();
      sfxPlay(SFX_HEART);
      return;
    }
  }
  if (y > 320) { todayScr = TD_HOME; scrAt = millis(); }
}

static void renderMoodReply() {
  tdTitle(buddyName());
  uint32_t t = millis() - scrAt;
  bool happy = moodPicked <= MOOD_GOOD;
  drawBuddy(CX, 230, happy ? PMD_POSE : PMD_NOD, t, 3);
  int lines = wrapText(moodReply(moodPicked), CX - 160, 250, 320, 2, 24, 0, 4, UI_INK, true);
  (void)lines;
  if (moodPicked >= MOOD_LOW) pill(CX, 340, 220, "Breathe together", 0x4E3F, UI_WHITE);
  else printCenteredFit("tap to continue", 360, 300, TD_GREY);
}

static void moodReplyTap(int16_t x, int16_t y) {
  if (moodPicked >= MOOD_LOW && inPill(x, y, CX, 340, 220)) {
    todayScr = TD_BREATHE;
    scrAt = millis();
    return;
  }
  todayScr = TD_HOME;
  scrAt = millis();
}

// ---------- calendario de animo (privado) ----------
static void renderCal() {
  uint32_t today = tdToday();
  struct tm now = tdNowTm();
  int y = now.tm_year + 1900, m = now.tm_mon - calMonthOff;  // m 0-11
  while (m < 0) { m += 12; y--; }
  static const char *const MN[12] = { "January", "February", "March", "April", "May", "June", "July",
                                      "August", "September", "October", "November", "December" };
  char head[24];
  snprintf(head, sizeof(head), "%s %d", MN[m], y);
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(TD_PAPER);
  drawFitTitle(head, 34, TD_PINK);
  // primer dia del mes: dia local de hoy menos los dias transcurridos
  static const uint8_t DIM[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  auto dim = [&](int yy, int mm) {
    return DIM[mm] + (mm == 1 && ((yy % 4 == 0 && yy % 100) || yy % 400 == 0) ? 1 : 0);
  };
  int32_t first = (int32_t)today - (now.tm_mday - 1);
  { int yy = now.tm_year + 1900, mm = now.tm_mon;
    for (uint16_t k = 0; k < calMonthOff; k++) { mm--; if (mm < 0) { mm = 11; yy--; } first -= dim(yy, mm); } }
  int wd0 = ((now.tm_wday + 6) % 7 - (now.tm_mday - 1) % 7 + 7) % 7;  // lunes=0 del dia 1 del mes actual
  { int yy = now.tm_year + 1900, mm = now.tm_mon;
    for (uint16_t k = 0; k < calMonthOff; k++) { mm--; if (mm < 0) { mm = 11; yy--; } wd0 = (wd0 - dim(yy, mm) % 7 + 7) % 7; } }
  static const char *const WD = "MTWTFSS";
  const int cw = 44, x0 = CX - cw * 7 / 2, y0 = 94, ch = 40;
  gfx->setTextColor(TD_GREY);
  setSize(1);
  for (int i = 0; i < 7; i++) {
    char s[2] = { WD[i], 0 };
    setCur(x0 + i * cw + cw / 2 - 3, 74);
    printT(s);
  }
  int days = dim(y, m);
  for (int d = 0; d < days; d++) {
    int cell = wd0 + d, cx = x0 + (cell % 7) * cw + cw / 2, cy = y0 + (cell / 7) * ch + ch / 2;
    uint32_t day = (uint32_t)(first + d);
    uint8_t am = comp.moodOf(day, false), pm = comp.moodOf(day, true);
    if (am || pm) {
      if (am) gfx->fillCircle(cx - 6, cy + 4, 7, MOOD_COL[am]);
      if (pm) gfx->fillCircle(cx + 6, cy + 4, 7, MOOD_COL[pm]);
    }
    char s[4];
    snprintf(s, sizeof(s), "%d", d + 1);
    gfx->setTextColor(day == today ? TD_PINK : UI_INK);
    setSize(1);
    setCur(cx - textW(s, 1) / 2, cy - 14);
    printT(s);
  }
  for (int i = 1; i < MOOD_COUNT; i++) gfx->fillCircle(CX - 100 + (i - 1) * 50, 350, 6, MOOD_COL[i]);
  gfx->setTextColor(TD_GREY);
  setSize(1);
  setCur(centerX("swipe for other months", 1), 368);
  printT("swipe for other months");
  tdBack(392);
}

// ---------- respiracion ----------
#define BR_IN 4000
#define BR_HOLD 2000
#define BR_OUT 6000
#define BR_CYCLE (BR_IN + BR_HOLD + BR_OUT)
#define BR_ROUNDS 4

static void renderBreathe() {
  uint32_t t = millis() - scrAt;
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(0xD7FF);
  if (t >= BR_CYCLE * BR_ROUNDS) {
    drawBuddy(CX, 250, PMD_POSE, t, 3);
    printCenteredFit("Well done.", 280, 300, UI_INK);
    printCenteredFit(encouragement(MOOD_OKAY, tdNowTm().tm_hour, pet.friendLv, tdToday()), 312, 360, TD_GREY);
    printCenteredFit("tap to finish", 370, 300, TD_GREY);
    return;
  }
  uint32_t c = t % BR_CYCLE;
  float k;
  const char *say;
  if (c < BR_IN) { k = c / (float)BR_IN; say = "Breathe in..."; }
  else if (c < BR_IN + BR_HOLD) { k = 1; say = "Hold..."; }
  else { k = 1 - (c - BR_IN - BR_HOLD) / (float)BR_OUT; say = "And breathe out..."; }
  k = k * k * (3 - 2 * k);  // suave
  int r = 60 + (int)(k * 90);
  gfx->fillCircle(CX, 236, r, 0x9F3F);
  gfx->drawCircle(CX, 236, r, 0x4E3F);
  drawBuddy(CX, 236 + 50, k > 0.6f ? PMD_POSE : PMD_IDLE, t / 2, 2);
  drawCenteredWrap(say, 62, 320, 22, 2, UI_INK);
  char s[16];
  snprintf(s, sizeof(s), "%lu / %d", (unsigned long)(t / BR_CYCLE + 1), BR_ROUNDS);
  printCenteredFit(s, 400, 200, TD_GREY);
}

static void breatheTap(int16_t, int16_t) {
  uint32_t t = millis() - scrAt;
  if (t >= BR_CYCLE * BR_ROUNDS) {
    uint32_t today = tdToday();
    if (comp.addEnergy(EN_BREATHE, 10, today)) villageToast("+energy for an adventure", 1600);
    pet.gainBond(1);
    comp.save();
  }
  todayScr = TD_HOME;
  scrAt = millis();
}

// ---------- mimos ----------
static void renderCuddle() {
  uint32_t now = millis();
  tdTitle("Cuddles");
  bool happy = now - cuddleAt < 900;
  drawBuddy(CX, 300, happy ? PMD_POSE : PMD_IDLE, happy ? now - cuddleAt : now, 4);
  for (int i = 0; i < 6; i++) {
    if (!heartsAt[i] || now - heartsAt[i] > 1500) continue;
    uint32_t a = now - heartsAt[i];
    drawHeart(heartsX[i], 220 - (int)(a / 10), 7 + (int)(a / 300), TD_PINK);
  }
  static const char *const SAY[] = { "I'm always happy to see you.", "This is the best.",
                                     "Can we stay like this a bit?", "You're my favourite." };
  drawCenteredWrap(cuddlesToday ? SAY[(cuddlesToday / 3) % 4] : "Tap to give a cuddle", 66, 330, 22, 2, UI_INK);
  tdBack(400);
}

static void cuddleTap(int16_t x, int16_t y) {
  if (y > 380 || y < 52) { todayScr = TD_HOME; scrAt = millis(); return; }
  uint32_t today = tdToday(), now = millis();
  if (cuddleDay != today) { cuddleDay = today; cuddlesToday = 0; }
  cuddleAt = now;
  for (int i = 0; i < 6; i++)
    if (!heartsAt[i] || now - heartsAt[i] > 1500) { heartsAt[i] = now; heartsX[i] = x; break; }
  if (cuddlesToday < 250) cuddlesToday++;
  if (cuddlesToday <= 5) pet.gainBond(1);  // el vinculo crece, con tope diario
  if (cuddlesToday == 1) pet.applyBoost(0, 10, 0, 0);
  sfxPlay(SFX_HEART);
}

// ---------- album ----------
#define BOOK_ROWS 4
#define BOOK_Y0 82
#define BOOK_RH 68

static void renderBook() {
  tdTitle("Memories");
  if (!comp.memN) {
    printCenteredFit("Your scrapbook is empty.", 170, 340, UI_INK);
    printCenteredFit("Hatches, adventures and", 210, 340, TD_GREY);
    printCenteredFit("milestones will appear here.", 240, 360, TD_GREY);
    tdBack(392);
    return;
  }
  static const char *const MN[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  for (int k = 0; k < BOOK_ROWS; k++) {
    int i = (int)comp.memN - 1 - (bookPage * BOOK_ROWS + k);
    if (i < 0) break;
    const Memory &m = comp.mem[i];
    int y = BOOK_Y0 + k * BOOK_RH;
    gfx->fillRoundRect(CX - 176, y, 352, BOOK_RH - 8, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 176, y, 352, BOOK_RH - 8, 12, TD_PINK);
    const uint8_t *th = m.species >= 1 ? thumbs.get(m.species) : nullptr;
    if (th) drawThumb(th, CX - 172, y + 4, 1, false);
    else drawHeart(CX - 150, y + 28, 8, TD_PINK);
    // el dia local es un dia civil (00:00 UTC de esa fecha): gmtime basta
    time_t et = (time_t)m.day * 86400;
    struct tm d = {};
    gmtime_r(&et, &d);
    char date[12];
    snprintf(date, sizeof(date), "%d %s", d.tm_mday, MN[d.tm_mon % 12]);
    gfx->setTextColor(TD_PINK);
    setSize(1);
    setCur(CX - 120, y + 8);
    printT(date);
    wrapText(m.text, CX - 120, y + 22, 280, 2, 20, 0, 2, UI_INK, true);
  }
  uint8_t pages = (comp.memN + BOOK_ROWS - 1) / BOOK_ROWS;
  if (pages > 1) {
    char s[16];
    snprintf(s, sizeof(s), "%u / %u", bookPage + 1, pages);
    printCenteredFit(s, 362, 200, TD_GREY);
  }
  tdBack(392);
}

// ---------- perfil del compañero ----------
static void renderProfile() {
  tdTitle(buddyName());
  uint32_t now = millis();
  drawBuddy(CX, 186, PMD_IDLE, now, 2);
  hearts5(CX, 204, pet.friendLv);
  printCenteredFit(FRIEND_NAMES[pet.friendLv], 222, 300, TD_PINK);
  char l[64];
  int y = 248;
  // lo que aun no ha descubierto sale como misterio
  const char *berry = !pet.berryKnown ? "?" : pet.lovesBerry(0) ? "red berries" : pet.lovesBerry(1) ? "blue berries"
                    : "green berries";
  snprintf(l, sizeof(l), "%s - loves %s", traitName(pet.trait), berry);
  printCenteredFit(l, y, 360, UI_INK);
  static const char *const SPOT[3] = { "head scratches", "cheek rubs", "belly rubs" };
  static const char *const TOY[4] = { "Ball", "Plushie", "Squeaky duck", "Yarn ball" };
  snprintf(l, sizeof(l), "Adores %s  -  Fav toy: %s", (pet.found & 1) ? SPOT[pet.favSpot % 3] : "?",
           (pet.found & 2) ? TOY[pet.favToy % 4] : "?");
  printCenteredFit(l, y + 26, 380, UI_INK);
  snprintf(l, sizeof(l), "Likes %s, not %s", LIKES[pet.like % LIKE_COUNT], DISLIKES[pet.dislike % DISLIKE_COUNT]);
  printCenteredFit(l, y + 52, 380, UI_INK);
  uint8_t tk = 0;
  for (int i = 0; i < 5; i++) tk += (pet.tricks >> i) & 1;
  snprintf(l, sizeof(l), "Into %s - %u tricks - %u adventures", INTERESTS[topInterest(pet.interest)], tk,
           pet.adventures);
  printCenteredFit(l, y + 78, 380, TD_GREY);
  if (pet.sick) printCenteredFit("A bit poorly - medicine helps", y + 104, 360, 0x5DCD);
  tdBack(392);
}

// ---------- ajustes ----------
#define SET_Y0 72
#define SET_RH 44
static const char *const QUIET_TXT[4] = { "Off", "10pm - 8am", "9pm - 7am", "11pm - 9am" };

static void renderSettings() {
  tdTitle("Settings");
  char rows[7][40];
  snprintf(rows[0], 40, "About %s", buddyName());
  snprintf(rows[1], 40, "My goals");
  snprintf(rows[2], 40, "Mood calendar");
  snprintf(rows[3], 40, "Mood check-ins: %s", comp.moodOn ? "On" : "Off");
  snprintf(rows[4], 40, "Reminders: %s", comp.remindOn ? "On" : "Off");
  snprintf(rows[5], 40, "Quiet hours: %s", QUIET_TXT[comp.quiet & 3]);
  snprintf(rows[6], 40, "Holiday mode: %s", comp.holiday ? "On" : "Off");
  for (int i = 0; i < 7; i++) {
    int y = SET_Y0 + i * SET_RH;
    gfx->fillRoundRect(CX - 166, y, 332, SET_RH - 6, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 166, y, 332, SET_RH - 6, 12, i == 6 && comp.holiday ? TD_PINK : UI_TRACK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - 150, y + 11);
    printT(rows[i]);
    if (i < 3) {
      gfx->setTextColor(TD_GREY);
      setCur(CX + 140, y + 11);
      printT(">");
    }
  }
  tdBack(396);
}

static void settingsTap(int16_t x, int16_t y) {
  if (y < 60 || y > 384) { todayScr = TD_HOME; return; }
  int i = (y - SET_Y0) / SET_RH;
  if (y < SET_Y0 || i > 6) return;
  sfxPlay(SFX_TAP);
  scrAt = millis();
  switch (i) {
    case 0: todayScr = TD_PROFILE; break;
    case 1: todayScr = TD_GOALS; goalsEditPage = 0; break;
    case 2: todayScr = TD_CAL; calMonthOff = 0; break;
    case 3: comp.moodOn = !comp.moodOn; comp.save(); break;
    case 4: comp.remindOn = !comp.remindOn; comp.save(); break;
    case 5: comp.quiet = (comp.quiet + 1) & 3; comp.save(); break;
    default:
      comp.holiday = !comp.holiday;
      pet.holiday = comp.holiday;
      comp.save();
      villageToast(comp.holiday ? "Have a lovely holiday!" : "Welcome back!", 2200);
      break;
  }
}

// ---------- lista de objetivos (editar) ----------
#define GE_ROWS 5
#define GE_Y0 70
#define GE_RH 52

static void renderGoals() {
  tdTitle("My goals");
  uint8_t rows = comp.goalN + (comp.goalN < GOAL_MAX ? 1 : 0);
  for (int k = 0; k < GE_ROWS; k++) {
    int i = goalsEditPage * GE_ROWS + k;
    if (i >= rows) break;
    int y = GE_Y0 + k * GE_RH;
    if (i == comp.goalN) {
      pill(CX, y + 4, 240, "+ Add a goal", TD_PINK, UI_WHITE);
      continue;
    }
    const Goal &g = comp.goals[i];
    gfx->fillRoundRect(CX - 172, y, 344, GE_RH - 6, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 172, y, 344, GE_RH - 6, 12, g.on ? 0x5DCD : UI_TRACK);
    // interruptor
    gfx->fillRoundRect(CX - 162, y + 13, 34, 20, 10, g.on ? 0x5DCD : UI_TRACK);
    gfx->fillCircle(g.on ? CX - 138 : CX - 152, y + 23, 8, UI_WHITE);
    gfx->setTextColor(g.on ? UI_INK : TD_GREY);
    uint8_t sz = textW(g.text, 2) > 260 ? 1 : 2;
    setSize(sz);
    setCur(CX - 118, y + (sz == 2 ? 8 : 10));
    printT(g.text);
    char d[24];
    goalDaysText(g.days, d, sizeof(d));
    gfx->setTextColor(TD_GREY);
    setSize(1);
    setCur(CX - 118, y + 30);
    printT(d);
  }
  uint8_t pages = (rows + GE_ROWS - 1) / GE_ROWS;
  if (pages > 1) {
    char s[16];
    snprintf(s, sizeof(s), "%u / %u", goalsEditPage + 1, pages);
    printCenteredFit(s, 336, 200, TD_GREY);
  }
  printCenteredFit("Tap the switch to pause one", 356, 330, TD_GREY);
  tdBack(392);
}

static void openKb(const char *start, bool isNew) {
  strncpy(kbText, start, GOAL_TEXT - 1);
  kbText[GOAL_TEXT - 1] = 0;
  kbLen = strlen(kbText);
  kbNewGoal = isNew;
  todayScr = TD_KB;
}

static void goalsTap(int16_t x, int16_t y) {
  if (y < 60 || y > 380) { todayScr = TD_SETTINGS; return; }
  if (y < GE_Y0) return;
  int k = (y - GE_Y0) / GE_RH;
  int i = goalsEditPage * GE_ROWS + k;
  if (k >= GE_ROWS) return;
  if (i == comp.goalN && comp.goalN < GOAL_MAX) { goalSel = -1; openKb("", true); return; }
  if (i >= comp.goalN) return;
  if (x < CX - 120) {  // interruptor
    comp.goals[i].on = !comp.goals[i].on;
    comp.markEdited();
    sfxPlay(SFX_TAP);
    return;
  }
  goalSel = (int8_t)i;
  todayScr = TD_GOAL;
  sfxPlay(SFX_TAP);
}

// ---------- un objetivo: texto, dias, borrar ----------
#define DAY_Y 190
static int dayX(int i) { return CX - 150 + i * 50; }

static void renderGoal() {
  if (goalSel < 0 || goalSel >= comp.goalN) { todayScr = TD_GOALS; return; }
  Goal &g = comp.goals[goalSel];
  tdTitle("Goal");
  gfx->fillRoundRect(CX - 170, 74, 340, 50, 12, UI_WHITE);
  gfx->drawRoundRect(CX - 170, 74, 340, 50, 12, TD_PINK);
  printCenteredFit(g.text, 90, 320, UI_INK);
  printCenteredFit("tap to change the words", 134, 300, TD_GREY);
  static const char *const D[7] = { "M", "T", "W", "T", "F", "S", "S" };
  for (int i = 0; i < 7; i++) {
    bool on = (g.days >> i) & 1;
    gfx->fillCircle(dayX(i), DAY_Y, 20, on ? TD_PINK : UI_WHITE);
    gfx->drawCircle(dayX(i), DAY_Y, 20, on ? TD_PINK : UI_TRACK);
    gfx->setTextColor(on ? UI_WHITE : UI_INK);
    setSize(2);
    setCur(dayX(i) - 5, DAY_Y - 7);
    printT(D[i]);
  }
  char d[24];
  goalDaysText(g.days, d, sizeof(d));
  printCenteredFit(d, 222, 300, TD_GREY);
  pill(CX, 262, 220, "Done", 0x5DCD, UI_WHITE);
  pill(CX, 316, 220, "Delete goal", UI_TRACK, UI_INK);
}

static void goalTap(int16_t x, int16_t y) {
  if (goalSel < 0 || goalSel >= comp.goalN) { todayScr = TD_GOALS; return; }
  Goal &g = comp.goals[goalSel];
  if (y >= 70 && y <= 150) { openKb(g.text, false); return; }
  if (y >= DAY_Y - 24 && y <= DAY_Y + 24) {
    for (int i = 0; i < 7; i++) {
      if (abs(x - dayX(i)) > 24) continue;
      uint8_t nd = g.days ^ (1 << i);
      if (nd & 0x7F) g.days = nd;  // al menos un dia
      comp.markEdited();
      sfxPlay(SFX_TAP);
      return;
    }
    return;
  }
  if (inPill(x, y, CX, 262, 220)) { todayScr = TD_GOALS; return; }
  if (inPill(x, y, CX, 316, 220)) {
    comp.removeGoal((uint8_t)goalSel);
    comp.markEdited();
    goalSel = -1;
    todayScr = TD_GOALS;
    sfxPlay(SFX_TAP);
    return;
  }
  if (y > 370) todayScr = TD_GOALS;
}

// ---------- teclado (minusculas, espacio) ----------
static const char TKB_KEYS[] = "abcdefghijklmnopqrstuvwxyz '";  // 28 + borrar + OK
#define TKB_COLS 6
#define TKB_X (40 + UI_DX)
#define TKB_Y 150
#define TKB_W 64
#define TKB_H 52

static void renderKb() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(TD_PAPER);
  drawCenteredWrap(kbNewGoal ? "New goal" : "Edit goal", 50, 300, 22, 1, TD_PINK);
  gfx->fillRoundRect(CX - 170, 84, 340, 44, 10, UI_WHITE);
  gfx->drawRoundRect(CX - 170, 84, 340, 44, 10, UI_INK);
  gfx->setTextColor(UI_INK);
  uint8_t sz = textW(kbText, 2) > 316 ? 1 : 2;
  setSize(sz);
  setCur(CX - 160, sz == 2 ? 98 : 102);
  printT(kbLen ? kbText : "_");
  for (int i = 0; i < 30; i++) {
    int x = TKB_X + (i % TKB_COLS) * TKB_W, y = TKB_Y + (i / TKB_COLS) * TKB_H;
    bool special = i >= 28;
    gfx->fillRoundRect(x, y, TKB_W - 6, TKB_H - 6, 6, special ? TD_PINK : UI_WHITE);
    gfx->drawRoundRect(x, y, TKB_W - 6, TKB_H - 6, 6, UI_INK);
    gfx->setTextColor(special ? UI_WHITE : UI_INK);
    setSize(2);
    const char *lab;
    char one[2] = { 0, 0 };
    if (i == 26) lab = "spc";
    else if (i == 28) lab = "<-";
    else if (i == 29) lab = "OK";
    else { one[0] = TKB_KEYS[i]; lab = one; }
    setCur(x + (TKB_W - 6) / 2 - textW(lab, 2) / 2, y + TKB_H / 2 - 10);
    printT(lab);
  }
}

static void kbTap(int16_t x, int16_t y) {
  if (y < 76) { todayScr = kbNewGoal ? TD_GOALS : TD_GOAL; return; }  // cancelar
  if (x < TKB_X || y < TKB_Y) return;
  int col = (x - TKB_X) / TKB_W, row = (y - TKB_Y) / TKB_H;
  if (col >= TKB_COLS || row >= 5) return;
  int i = row * TKB_COLS + col;
  sfxPlay(SFX_TAP);
  if (i == 28) {
    if (kbLen) kbText[--kbLen] = 0;
  } else if (i == 29) {
    while (kbLen && kbText[kbLen - 1] == ' ') kbText[--kbLen] = 0;
    if (!kbLen) { todayScr = kbNewGoal ? TD_GOALS : TD_GOAL; return; }
    kbText[0] = (char)toupper((unsigned char)kbText[0]);
    if (kbNewGoal) {
      comp.addGoal(kbText, 0x7F);
      goalSel = (int8_t)(comp.goalN - 1);
    } else if (goalSel >= 0 && goalSel < comp.goalN) {
      strncpy(comp.goals[goalSel].text, kbText, GOAL_TEXT - 1);
    }
    comp.markEdited();
    todayScr = TD_GOAL;
  } else if (kbLen < GOAL_TEXT - 1) {
    if (TKB_KEYS[i] == ' ' && (!kbLen || kbText[kbLen - 1] == ' ')) return;
    kbText[kbLen++] = TKB_KEYS[i];
    kbText[kbLen] = 0;
  }
}

// ---------- aventura ----------
static void renderAdv() {
  const Story &s = STORIES[advStory % STORY_COUNT];
  tdTitle(s.place);
  uint32_t t = millis() - scrAt;
  drawBuddy(CX, 176, PMD_IDLE, t, 2);
  char intro[128];
  snprintf(intro, sizeof(intro), s.intro, buddyName());
  wrapText(intro, CX - 165, 190, 330, 2, 24, 0, 4, UI_INK, true);
  pill(CX, 300, 280, s.choiceA, TD_PINK, UI_WHITE);
  pill(CX, 350, 280, s.choiceB, 0x4E3F, UI_WHITE);
}

static void advTap(int16_t x, int16_t y) {
  bool a = inPill(x, y, CX, 300, 280), b = inPill(x, y, CX, 350, 280);
  if (!a && !b) return;
  uint32_t today = tdToday();
  comp.finishAdventure(advStory, b, pet, today, advRes);
  coinsEarn(CO_EXPLORE, advRes.coins);
  if (advRes.egg) {
    if (!col.nurseryFull()) {
      uint8_t tier = rollEggTier();
      col.addEgg(pickEggSpeciesForTier(tier, pet), rollShiny(col.shinyCharm()), tier);
    } else advRes.egg = false;
  }
  if (random(100) < 50) town.addFood(random(3), 2);  // a veces trae bayas
  pet.applyBoost(0, 10, 0, 0);
  todayScr = TD_ADVDONE;
  scrAt = millis();
  sfxPlay(SFX_MEDAL);
}

static void renderAdvDone() {
  const Story &s = STORIES[advRes.story % STORY_COUNT];
  tdTitle("Home again!");
  uint32_t t = millis() - scrAt;
  drawBuddy(CX, 176, t < 2500 ? PMD_POSE : PMD_IDLE, t, 2);
  int n = wrapText(advRes.choseB ? s.outB : s.outA, CX - 165, 192, 330, 2, 24, 0, 3, UI_INK, true);
  int y = 196 + n * 24 + 8;
  char l[64];
  snprintf(l, sizeof(l), "+%u coins", advRes.coins);
  printCenteredFit(l, y, 300, 0xB400);
  y += 28;
  if (advRes.find[0]) {
    snprintf(l, sizeof(l), "Found %s!", advRes.find);
    printCenteredFit(l, y, 340, TD_PINK);
    y += 28;
  }
  if (advRes.egg) {
    printCenteredFit("...and an egg for the Nursery!", y, 360, TD_PINK);
    y += 28;
  }
  snprintf(l, sizeof(l), "%s loves %s a little more", buddyName(),
           INTERESTS[advRes.choseB ? s.intB : s.intA]);
  printCenteredFit(l, y, 360, TD_GREY);
  printCenteredFit("tap to continue", 396, 300, TD_GREY);
}

// ---------- entrada desde TamaPoke.ino ----------
void renderToday() {
  switch (todayScr) {
    case TD_HOME: renderTodayHome(); break;
    case TD_MOOD: renderMood(); break;
    case TD_MOODREPLY: renderMoodReply(); break;
    case TD_CAL: renderCal(); break;
    case TD_BREATHE: renderBreathe(); break;
    case TD_CUDDLE: renderCuddle(); break;
    case TD_BOOK: renderBook(); break;
    case TD_PROFILE: renderProfile(); break;
    case TD_SETTINGS: renderSettings(); break;
    case TD_GOALS: renderGoals(); break;
    case TD_GOAL: renderGoal(); break;
    case TD_KB: renderKb(); break;
    case TD_ADV: renderAdv(); break;
    case TD_ADVDONE: renderAdvDone(); break;
  }
  flushUI();
}

void todayTap(int16_t x, int16_t y) {
  switch (todayScr) {
    case TD_HOME: homeTapT(x, y); break;
    case TD_MOOD: moodTap(x, y); break;
    case TD_MOODREPLY: moodReplyTap(x, y); break;
    case TD_CAL: if (y > 380 || y < 52) todayScr = TD_SETTINGS; break;
    case TD_BREATHE: breatheTap(x, y); break;
    case TD_CUDDLE: cuddleTap(x, y); break;
    case TD_BOOK: if (y > 380 || y < 52) todayScr = TD_HOME; break;
    case TD_PROFILE: todayScr = TD_SETTINGS; break;
    case TD_SETTINGS: settingsTap(x, y); break;
    case TD_GOALS: goalsTap(x, y); break;
    case TD_GOAL: goalTap(x, y); break;
    case TD_KB: kbTap(x, y); break;
    case TD_ADV: advTap(x, y); break;
    case TD_ADVDONE: todayScr = TD_HOME; scrAt = millis(); break;
  }
}

void todaySwipe(int dir) {
  if (todayScr == TD_HOME) {
    uint8_t list[GOAL_MAX];
    uint8_t n = comp.todayList(tdWeekday(), list);
    uint8_t pages = n ? (n + GOAL_ROWS - 1) / GOAL_ROWS : 1;
    int np = goalPage - dir;
    if (np < 0) { closeToday(); return; }
    if (np < pages) goalPage = np;
    return;
  }
  if (todayScr == TD_CAL) {
    if (dir > 0 && calMonthOff < 12) calMonthOff++;
    else if (dir < 0 && calMonthOff > 0) calMonthOff--;
    return;
  }
  if (todayScr == TD_BOOK) {
    uint8_t pages = comp.memN ? (comp.memN + BOOK_ROWS - 1) / BOOK_ROWS : 1;
    int np = bookPage - dir;
    if (np < 0) { todayScr = TD_HOME; return; }
    if (np < pages) bookPage = np;
    return;
  }
  if (todayScr == TD_GOALS) {
    uint8_t rows = comp.goalN + (comp.goalN < GOAL_MAX ? 1 : 0);
    uint8_t pages = (rows + GE_ROWS - 1) / GE_ROWS;
    int np = goalsEditPage - dir;
    if (np < 0) { todayScr = TD_SETTINGS; return; }
    if (np < pages) goalsEditPage = np;
    return;
  }
  if (todayScr == TD_ADV || todayScr == TD_KB) return;
  todayScr = TD_HOME;
}

// ---------- icono en la pantalla principal (derecha) ----------
#define TODAY_ICON_X (LCD_WIDTH - 50 + UI_DX)
#define TODAY_ICON_Y 156

void drawTodayIcon() {
  uint32_t today = tdToday();
  int x = TODAY_ICON_X, y = TODAY_ICON_Y;
  // anillo de energia + corazon
  gfx->fillCircle(x, y, 22, UI_WHITE);
  int seg = comp.energy * 24 / ENERGY_FULL;
  for (int i = 0; i < 24; i++) {
    float a = -1.5708f + i * 0.2618f;
    uint16_t c = i < seg ? 0xFE60 : UI_TRACK;
    gfx->fillCircle(x + (int)(19 * cosf(a)), y + (int)(19 * sinf(a)), 2, c);
  }
  drawHeart(x, y - 4, 7, comp.adventureReady() ? 0xFE60 : TD_PINK);
  uint8_t left = comp.remainingToday(tdWeekday(), today);
  if (comp.adventureReady() && !pet.isEgg()) badge(x + 18, y - 18, 1);
  else if (left && !comp.holiday) {
    char s[4];
    snprintf(s, sizeof(s), "%u", left);
    gfx->fillCircle(x + 18, y - 18, 11, 0x4E3F);
    gfx->setTextColor(UI_WHITE);
    setSize(1);
    setCur(x + 18 - textW(s, 1) / 2, y - 22);
    printT(s);
  }
}

bool todayIconTap(int16_t x, int16_t y) {
  if (abs(x - TODAY_ICON_X) > 34 || abs(y - TODAY_ICON_Y) > 34) return false;
  sfxPlay(SFX_TAP);
  openToday();
  return true;
}

// ---------- cada 30 s (desde el loop) ----------
bool colDirty = false;  // cambios pequeños del Santuario pendientes de guardar
void companionTick() {
  if (colDirty) {
    colDirty = false;
    col.save();
  }
  uint32_t today = tdToday();
  struct tm t = tdNowTm();
  pet.gentle = true;
  pet.holiday = comp.holiday;
  audioSetQuiet(comp.quietAt(t.tm_hour));
  if (pet.ranAwaySpecies) {  // se fue con Nurse El por abandono: avisarlo una vez
    char m[96];
    snprintf(m, sizeof(m), "%s was so neglected it went to stay with Nurse El. Visit it in the Sanctuary.",
             dexName(pet.ranAwaySpecies));
    villageToast(m, 6000);
    pet.clearRanAway();
  }
  if (!today || pet.isEgg()) {
    lastWorldSpecies = pet.isEgg() ? 0 : lastWorldSpecies;
    return;
  }
  // recuerdos automaticos: nacer y evolucionar
  if (lastWorldSpecies == 0) {
    char m[44];
    snprintf(m, sizeof(m), "%s hatched!", dexName(pet.speciesId));
    comp.remember(today, MEM_HATCH, pet.speciesId, pet.uid, m);
  } else if (lastWorldSpecies != 0xFFFF && lastWorldSpecies != (uint32_t)pet.speciesId &&
             lastWorldUid == pet.uid) {  // mismo individuo, otra especie: evoluciono
    char m[44];
    snprintf(m, sizeof(m), "Evolved into %s!", dexName(pet.speciesId));
    comp.remember(today, MEM_EVOLVE, pet.speciesId, pet.uid, m);
  }
  lastWorldSpecies = pet.speciesId;
  lastWorldUid = pet.uid;
  lifeBirthdayCheck(today, t);
  extrasTick(today, t);  // tiempo, escaparate del dia y huerto
  // comida gratis: la cesta del dia (desde las 7) y el rescate si no queda nada
  if (t.tm_hour >= 7 && town.dailyBasket(today)) villageToast("A basket of berries arrived!", 2600);
  if (town.rescueFood(villageEpoch(), pet.fullness)) villageToast("Nurse El left some berries", 2600);
  // una hora seguida bien cuidado (todo >= 50, despierto): crece mas rapido
  static uint16_t goodHalfMins = 0;
  if (!pet.sleeping && pet.lowestStat() >= 50) {
    if (++goodHalfMins >= 120) {
      goodHalfMins = 0;
      pet.addXp(15);
      coinsEarn(CO_CARE, 5);
      char m[48];
      snprintf(m, sizeof(m), "%s feels looked after! +XP", buddyName());
      villageToast(m, 2400);
    }
  } else if (!pet.sleeping) {
    goodHalfMins = 0;
  }
  // hitos de amistad
  uint8_t lv = friendLevelFor(pet.bond);
  if (lv > pet.friendLv) {
    pet.friendLv = lv;
    char m[48];
    snprintf(m, sizeof(m), "%s & you: %s", buddyName(), FRIEND_NAMES[lv]);
    villageToast(m, 3200);
    comp.remember(today, MEM_FRIEND, pet.speciesId, pet.uid, m);
    town.earn(CO_EXPLORE, 15 * lv, today);  // regalito de amistad
    sfxPlay(SFX_MEDAL);
  }
  // recordatorio suave (opcional, nunca en silencio ni de vacaciones)
  static const uint8_t SLOT_H[3] = { 10, 15, 19 };
  if (comp.remindOn && !comp.holiday && !comp.quietAt(t.tm_hour)) {
    for (uint8_t s = 0; s < 3; s++) {
      if (t.tm_hour != SLOT_H[s] || t.tm_min > 20) continue;
      uint16_t key = (uint16_t)(today * 4 + s);
      if (comp.lastRemind == key) break;
      uint8_t list[GOAL_MAX];
      uint8_t n = comp.todayList(tdWeekday(), list);
      for (uint8_t k = 0; k < n; k++) {
        if (comp.isDone(list[k], today)) continue;
        char m[48];
        snprintf(m, sizeof(m), "Maybe: %s?", comp.goals[list[k]].text);
        villageToast(m, 3500);
        sfxPlay(SFX_TAP);
        break;
      }
      comp.lastRemind = key;
      comp.save();
      break;
    }
  }
}

// energia de los cuidados y los juegos (desde TamaPoke.ino)
void companionEnergy(uint8_t src, uint8_t amount) {
  comp.addEnergy(src, amount, tdToday());
}

// al arrancar: objetivos del SD y bienvenida sin culpa
void companionBoot() {
  size_t n = 0;
  char *g = sdReadText("/mons/goals.txt", "/goals.txt", 8 * 1024, &n);
  comp.importGoals(g);
  if (g) free(g);
  pet.gentle = true;
  pet.holiday = comp.holiday;
  if (!pet.isEgg() && (gAwayDays >= 1 || comp.holiday)) {
    char m[64];
    snprintf(m, sizeof(m), "%s: %s", buddyName(), welcomeBack(gAwayDays, comp.holiday, millis()));
    villageToast(m, 4000);
  }
}

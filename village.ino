// ---------- Love Village (edicion de Navidad) ----------
// Pokedex, Santuario, Guarderia y Oficina de Correos. Se abre deslizando de
// lado desde la pantalla principal. Contenido nuevo solo en ingles.
// El estado (villageOpen, col, letters...) se declara en TamaPoke.ino.

#define VL_PINK 0xF2D2   // #f05894
#define VL_GOLD 0xED07
#define VL_GREEN 0x5DCD
#define VL_GREY 0x8410

enum : uint8_t { VS_HUB = 0, VS_SANCT, VS_SDETAIL, VS_NURSERY, VS_HATCHED, VS_POST, VS_LETTER, VS_HATCHING,
               VS_SHOP, VS_HOME, VS_EXPLORE, VS_EXRESULT, VS_MEADOW };
uint8_t villageScr = VS_HUB;
uint8_t sanctPage = 0;
int8_t sanctSel = -1;
uint8_t postPage = 0;
int8_t letterSel = -1;     // indice en col.mail
uint8_t letterPage = 0;
uint8_t letterPages = 1;
PmdMon carePmd;            // la cuidadora (p255.bin, el pack de la regalante)
bool carePmdTried = false;
PetRecord hatchedRec;      // recien nacido para la pantalla de bienvenida
uint32_t careWaveAt = 0;   // Nurse El saluda (Pose) desde este instante
uint32_t hatchAnimAt = 0;  // inicio de la animacion de eclosion
uint8_t hatchTier = 0;
#define CARE_WAVE_MS 2200
#define HATCH_ANIM_MS 2200
uint32_t careNodAt = 0;     // asiente una vez cada vez que habla
uint32_t careLookAt = 0;    // de vez en cuando mira a su alrededor (idle completo)
uint32_t careNextChat = 0;  // proxima frase espontanea
const char *careText = nullptr;  // bocadillo actual (nullptr = callada)
uint32_t careTextAt = 0;
#define CARE_NOD_MS 1100
#define CARE_SAY_MS 7000           // el bocadillo se queda 7 s y desaparece
#define CARE_CHAT_MIN_MS 45000     // habla sola cada 45-90 s
#define CARE_CHAT_SPAN_MS 45000
#define CARE_LOOK_EVERY_MS 14000
uint32_t gEpochBase = 0, gEpochMs = 0;
uint32_t gAwayDays = 0;    // dias apagada antes de este arranque (cartas "comeback")
char *lettersBuf = nullptr;
char xmasToast[48] = "";
uint32_t xmasToastUntil = 0;

#define SANCT_PER_PAGE 12
#define MEADOW_BTN_Y 336
extern int8_t shopSel;
void careGreet();
void careSay(const char *t);
// Año Nuevo (village_ny.ino)
extern int8_t explorePick;
extern uint8_t shopPage, homePage;
void renderHubNY();
void hubTapNY(int16_t x, int16_t y);
void renderShop();
void shopTap(int16_t x, int16_t y);
void renderHome();
void homeTap(int16_t x, int16_t y);
uint8_t homePages();
void renderExplore();
void exploreTap(int16_t x, int16_t y);
void explorePickResident(uint8_t i);
void renderExResult();
void openMeadow();
void meadowUnload();
void renderMeadow();
void meadowTap(int16_t x, int16_t y);
void meadowSwipe(int dir);
void nyTick(uint16_t year);
void coinsEarn(uint8_t src, uint16_t amount);
#define POST_ROWS 5

// hora real sin tocar el I2C en cada frame
uint32_t villageEpoch() {
  if (!gEpochBase) return rtcEpoch();
  return gEpochBase + (millis() - gEpochMs) / 1000;
}
void villageClockTick(uint32_t e) {
  if (!e) return;
  gEpochBase = e;
  gEpochMs = millis();
}

void villageToast(const char *s, uint32_t ms) {
  snprintf(xmasToast, sizeof(xmasToast), "%s", s);
  xmasToastUntil = millis() + ms;
}

// se dibuja justo antes de cada volcado (todas las pantallas)
void drawXmasToast() {
  if (!xmasToastUntil) return;
  if (!timeLeft(xmasToastUntil)) { xmasToastUntil = 0; return; }
  int w = textW(xmasToast, 2) + 40;
  if (w > 420) w = 420;
  gfx->fillRoundRect(CX - w / 2, 204, w, 52, 14, VL_PINK);
  gfx->drawRoundRect(CX - w / 2, 204, w, 52, 14, UI_WHITE);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX(xmasToast, 2), 222);
  printT(xmasToast);
}

// ---------- carga de cartas y comprobacion del buzon ----------
void lettersLoad() {
  if (lettersBuf) { free(lettersBuf); lettersBuf = nullptr; }
  size_t n = 0;
  lettersBuf = sdReadText("/mons/letters.txt", "/letters.txt", 32 * 1024, &n);
  letters = LetterBook();
  if (lettersBuf) letters.parse(lettersBuf, n);
  Serial.printf("letters: %u cartas, %u frases de la guarderia\n", letters.count, letters.nurseryN);
}

void villageMarkEvents() {
  uint32_t ev = col.events;
  if (!pet.isEgg()) ev |= EV_FIRST_HATCH;
  if (!pet.isEgg() && pet.shiny) ev |= EV_FIRST_SHINY;
  if (pet.battleWins > 0) ev |= EV_FIRST_WIN;
  if (pet.advBest >= 10) ev |= EV_WAVE10;
  if (ev != col.events) {
    col.events = ev;
    col.save();
  }
}

void checkMail() {
  uint32_t e = villageEpoch();
  if (!e) return;
  uint32_t today = clockLocalDay(e);
  if (!col.firstDay && col.clockOk) {
    col.firstDay = today;
    col.save();
  }
  villageMarkEvents();
  struct tm t = {};
  clockLocalTime(e, t);
  uint16_t yearNow = col.clockOk ? (uint16_t)(t.tm_year + 1900) : 0;  // sin fecha real no abre
  if (!letters.count) { nyTick(yearNow); return; }
  LetterCtx c;
  c.daysTogether = (col.firstDay && today > col.firstDay) ? today - col.firstDay : 0;
  c.clockOk = col.clockOk;
  c.monthDay = (uint16_t)((t.tm_mon + 1) * 100 + t.tm_mday);
  c.year = (uint16_t)(t.tm_year + 1900);
  c.awayDays = gAwayDays;
  c.events = col.events;
  c.dexCount = pet.registeredCount();
  c.sanctCount = col.sanctN + (pet.isEgg() ? 0 : 1);
  c.friendLv = pet.isEgg() ? 0 : pet.friendLv;
  c.goalsDone = comp.goalsDoneTotal;
  c.adventures = pet.adventures;
  c.newDay = true;
  nyTick(yearNow);
  uint8_t before = col.unreadCount();
  if (deliverLetters(letters, col, c, today, c.year) && col.unreadCount() > before) {
    sfxPlay(SFX_MEDAL);
    villageToast("You've got mail!", 2500);
  }
}

// ---------- recompensas de huevos ----------
static void giveEgg(const char *why) {
  if (col.nurseryFull()) {
    villageToast("Nursery full - no room!", 2500);
    return;
  }
  uint8_t tier = rollEggTier();
  int16_t d = pickEggSpeciesForTier(tier, pet);
  col.addEgg(d, rollShiny(col.shinyCharm()), tier);
  char m[48];
  snprintf(m, sizeof(m), "%s %s!", why, eggTierName(tier));
  villageToast(m, 3000);
  sfxPlay(SFX_HATCH);
}

void eggRewardDaily(bool won) {
  if (!won) return;
  uint8_t pity = col.dailyPity;
  bool drop = dailyEggDrop(pity);
  col.dailyPity = pity;
  col.save();
  if (drop) giveEgg("Found a");
}

void eggRewardBoss(uint16_t wave) {
  uint8_t ch = bossEggChance(wave);
  if (ch && (uint8_t)random(100) < ch) giveEgg("Boss dropped a");
}

// el huevo activo va a la Guarderia (al cambiar de compañero)
static bool stashActiveEgg() {
  if (col.nurseryFull()) return false;
  uint8_t r = pet.eggRarity();
  uint8_t tier = r == R_LEGENDARIO ? EGG_LEGEND : r == R_RARO ? EGG_RARE : EGG_COMMON;
  return col.addEgg(pet.eggSpecies(), pet.eggIsShiny(), tier);
}

void retireToSanctuary(const PetRecord &r) {
  if (!col.addToSanctuary(r)) { villageToast("Sanctuary is full", 2500); return; }
  char m[44];
  snprintf(m, sizeof(m), "%s moved to the Sanctuary", r.nick[0] ? r.nick : dexName(r.species));
  uint32_t e = villageEpoch();
  comp.remember(e ? clockLocalDay(e) : 0, MEM_OTHER, r.species, r.uid, m);
}

// ---------- utilidades de dibujo ----------
// la pantalla es redonda: arriba cabe menos. Ancho util en la fila y
static int roundWidthAt(int y) {
  int r = LCD_WIDTH / 2, dy = r - y;
  if (dy < 0) dy = -dy;
  if (dy >= r) return 0;
  return 2 * (int)sqrtf((float)(r * r - dy * dy)) - 28;
}
// titulo centrado: grande si cabe en la curva, si no mas pequeño
void drawFitTitle(const char *t, int y, uint16_t col) {
  uint8_t s = 3;
  while (s > 1 && (int)textW(t, s) > roundWidthAt(y)) s--;
  gfx->setTextColor(col);
  setSize(s);
  setCur(centerX(t, s), y + (3 - s) * 4);
  printT(t);
}

static int fitW(int y, int w) {
  int r = roundWidthAt(y);
  return r < w ? r : w;
}

// texto centrado en hasta maxLines lineas de tamaño 2 que caben en la curva;
// si aun asi no cabe, la ultima linea pasa a tamaño 1. Devuelve las lineas.
int drawCenteredWrap(const char *s, int y, int maxW, int lineH, int maxLines, uint16_t col) {
  char line[64];
  int n = 0;
  const char *p = s;
  gfx->setTextColor(col);
  while (*p && n < maxLines) {
    while (*p == ' ') p++;
    int w = fitW(y + n * lineH, maxW);
    int len = 0, lastSpace = -1;
    const char *q = p;
    while (*q && *q != '\n' && len < 62) {
      line[len] = *q;
      line[len + 1] = 0;
      if ((int)textW(line, 2) > w) break;
      if (*q == ' ') lastSpace = len;
      len++;
      q++;
    }
    bool more = *q && *q != '\n';
    if (more && lastSpace > 0) { len = lastSpace; q = p + lastSpace; }
    line[len] = 0;
    uint8_t sz = 2;
    if (more && n == maxLines - 1) {  // ultima linea: el resto en pequeño
      snprintf(line, sizeof(line), "%s", p);
      sz = 1;
      len = strlen(line);
      q = p + len;
    }
    setSize(sz);
    setCur(centerX(line, sz), y + n * lineH + (sz == 1 ? 4 : 0));
    printT(line);
    n++;
    p = q;
    if (*p == '\n') p++;
  }
  return n;
}

static void villageHeader(const char *title) {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  drawFitTitle(title, 34, VL_PINK);
}

static void villageBack(int y) {
  gfx->setTextColor(VL_GREY);
  setSize(2);
  setCur(centerX("< back", 2), y);
  printT("< back");
}

static void drawHeart(int x, int y, int s, uint16_t c) {
  gfx->fillCircle(x - s / 2, y, s / 2 + 1, c);
  gfx->fillCircle(x + s / 2, y, s / 2 + 1, c);
  gfx->fillTriangle(x - s - 1, y + 1, x + s + 1, y + 1, x, y + s + 3, c);
}

static void drawEnvelope(int x, int y, int w, int h, uint16_t ink) {
  gfx->fillRect(x, y, w, h, UI_WHITE);
  gfx->drawRect(x, y, w, h, ink);
  gfx->drawLine(x, y, x + w / 2, y + h / 2, ink);
  gfx->drawLine(x + w - 1, y, x + w / 2, y + h / 2, ink);
}

static uint16_t tierColor(uint8_t t) {
  static const uint16_t C[EGG_TIERS] = { 0xFFFF, 0x9F3B, 0x4C98, 0xED07 };
  return C[t < EGG_TIERS ? t : 0];
}

// huevo sencillo dibujado (los de la Guarderia van tintados por rareza)
static void drawNurseryEgg(int cx, int cy, int r, uint16_t tint, bool ready) {
  gfx->fillEllipse(cx, cy, r * 4 / 5, r, tint);
  gfx->drawEllipse(cx, cy, r * 4 / 5, r, UI_INK);
  gfx->fillCircle(cx - r / 4, cy - r / 3, r / 6, UI_BG_DAY);
  gfx->fillCircle(cx + r / 3, cy + r / 4, r / 7, UI_BG_DAY);
  if (ready) {  // grietas
    gfx->drawLine(cx - r / 2, cy - 2, cx - r / 5, cy + 6, UI_INK);
    gfx->drawLine(cx - r / 5, cy + 6, cx + r / 6, cy - 4, UI_INK);
    gfx->drawLine(cx + r / 6, cy - 4, cx + r / 2, cy + 4, UI_INK);
  }
}

static void badge(int x, int y, unsigned n) {
  if (!n) return;
  char s[6];
  snprintf(s, sizeof(s), "%u", n);
  gfx->fillCircle(x, y, 14, UI_BAR_BAD);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(x - textW(s, 2) / 2, y - 7);
  printT(s);
}

// texto con salto de linea por palabras. Devuelve el numero de lineas; pinta
// solo las que van de `first` a first+maxLines-1.
static int wrapText(const char *s, int x, int y, int maxW, uint8_t size, int lineH, int first, int maxLines,
                    uint16_t col, bool paint) {
  char line[64];
  int n = 0, len = 0;
  const char *p = s;
  if (paint) {
    gfx->setTextColor(col);
    setSize(size);
  }
  auto emit = [&]() {
    line[len] = 0;
    if (paint && n >= first && n < first + maxLines) {
      setCur(x, y + (n - first) * lineH);
      printT(line);
    }
    n++;
    len = 0;
  };
  while (*p) {
    if (*p == '\n') { emit(); p++; continue; }
    if (*p == ' ' && len == 0) { p++; continue; }
    const char *we = p;
    while (*we && *we != ' ' && *we != '\n') we++;
    int wl = (int)(we - p);
    if (wl > 60) wl = 60;
    char probe[128];
    int pl = 0;
    for (int i = 0; i < len && pl < 126; i++) probe[pl++] = line[i];
    if (len && pl < 126) probe[pl++] = ' ';
    for (int i = 0; i < wl && pl < 126; i++) probe[pl++] = p[i];
    probe[pl] = 0;
    if (len && (int)textW(probe, size) > maxW) {
      emit();
      continue;  // la palabra va a la linea siguiente
    }
    if (len) line[len++] = ' ';
    for (int i = 0; i < wl && len < 62; i++) line[len++] = p[i];
    p = we;
    if (*p == ' ') p++;
  }
  if (len) emit();
  return n;
}

static void fmtLeft(char *out, size_t cap, uint32_t mins) {
  if (mins >= 60) snprintf(out, cap, "%luh %02lum", (unsigned long)(mins / 60), (unsigned long)(mins % 60));
  else snprintf(out, cap, "%lum", (unsigned long)(mins ? mins : 1));
}

static const char *recName(const PetRecord &r) {
  return r.nick[0] ? r.nick : dexName(r.species);
}

// ---------- abrir / cerrar ----------
void openVillage(uint8_t scr) {
  villageOpen = true;
  villageScr = scr;
  sanctSel = -1;
  letterSel = -1;
  galleryPmd.unload();
  if (scr == VS_NURSERY && !carePmdTried) {
    carePmdTried = true;
    carePmd.load(255, false);
  }
  if (scr == VS_NURSERY) {  // saluda y dice algo al llegar
    careWaveAt = millis();
    careGreet();
  }
}

void closeVillage() {
  villageOpen = false;
  meadowUnload();
  explorePick = -1;
  galleryPmd.unload();
  carePmd.unload();
  carePmdTried = false;
}

static void villageUp() {  // un nivel atras
  switch (villageScr) {
    case VS_HUB: closeVillage(); break;
    case VS_SDETAIL: villageScr = VS_SANCT; galleryPmd.unload(); break;
    case VS_HATCHED:
      villageScr = VS_NURSERY;
      galleryPmd.unload();
      careWaveAt = millis();
      careSay("Welcome to the world, little one!");
      break;
    case VS_HATCHING: break;
    case VS_EXRESULT: villageScr = VS_EXPLORE; galleryPmd.unload(); break;
    case VS_MEADOW: meadowUnload(); villageScr = VS_SANCT; break;
    case VS_SANCT:
      if (explorePick >= 0) { explorePick = -1; villageScr = VS_EXPLORE; break; }
      villageScr = VS_HUB;
      break;
    case VS_LETTER: villageScr = VS_POST; break;
    default: villageScr = VS_HUB; carePmd.unload(); carePmdTried = false; break;
  }
}

// ---------- hub ----------
#define HUB_W 150
#define HUB_H 118
#define HUB_X(i) (CX - HUB_W - 8 + ((i) % 2) * (HUB_W + 16))
#define HUB_Y(i) (96 + ((i) / 2) * (HUB_H + 14))

static void renderHub() {
  if (town.open()) { renderHubNY(); return; }
  villageHeader("Love Village");
  static const char *const LBL[4] = { "Pokedex", "Sanctuary", "Nursery", "Post Office" };
  uint32_t e = villageEpoch();
  for (int i = 0; i < 4; i++) {
    int x = HUB_X(i), y = HUB_Y(i), cx = x + HUB_W / 2;
    gfx->fillRoundRect(x, y, HUB_W, HUB_H, 16, UI_WHITE);
    gfx->drawRoundRect(x, y, HUB_W, HUB_H, 16, VL_PINK);
    gfx->drawRoundRect(x + 1, y + 1, HUB_W - 2, HUB_H - 2, 15, VL_PINK);
    char sub[24] = "";
    if (i == 0) {  // pokeball
      gfx->fillCircle(cx, y + 40, 24, VL_PINK);
      gfx->fillRect(cx - 25, y + 41, 51, 25, UI_WHITE);
      gfx->fillCircle(cx, y + 40, 24, UI_WHITE);
      gfx->fillCircle(cx, y + 40, 24, VL_PINK);
      gfx->fillRect(cx - 25, y + 41, 51, 25, UI_WHITE);
      gfx->drawCircle(cx, y + 40, 24, UI_INK);
      gfx->drawLine(cx - 24, y + 40, cx + 24, y + 40, UI_INK);
      gfx->fillCircle(cx, y + 40, 6, UI_WHITE);
      gfx->drawCircle(cx, y + 40, 6, UI_INK);
      snprintf(sub, sizeof(sub), "%u/%u", pet.registeredCount(), (unsigned)DEX_COUNT);
    } else if (i == 1) {  // casita con corazon
      gfx->fillTriangle(cx - 30, y + 38, cx + 30, y + 38, cx, y + 12, VL_PINK);
      gfx->fillRect(cx - 22, y + 38, 44, 28, UI_BG_DAY);
      gfx->drawRect(cx - 22, y + 38, 44, 28, UI_INK);
      drawHeart(cx, y + 48, 8, VL_PINK);
      snprintf(sub, sizeof(sub), "%u friends", col.sanctN);
      badge(x + HUB_W - 12, y + 12, col.newInSanctuary());
    } else if (i == 2) {
      drawNurseryEgg(cx - 16, y + 42, 20, UI_BG_DAY, false);
      drawNurseryEgg(cx + 18, y + 46, 16, 0x9F3B, false);
      snprintf(sub, sizeof(sub), "%u eggs", col.eggN);
      badge(x + HUB_W - 12, y + 12, col.readyCount(e));
    } else {
      drawEnvelope(cx - 28, y + 20, 56, 38, UI_INK);
      drawHeart(cx, y + 40, 6, VL_PINK);
      unsigned u = col.unreadCount();
      if (u) snprintf(sub, sizeof(sub), "%u new", u);
      else snprintf(sub, sizeof(sub), "%u letters", col.mailN);
      badge(x + HUB_W - 12, y + 12, u);
    }
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(cx - textW(LBL[i], 2) / 2, y + 74);
    printT(LBL[i]);
    gfx->setTextColor(VL_GREY);
    setSize(1);
    setCur(cx - textW(sub, 1) / 2, y + 98);
    printT(sub);
  }
  villageBack(392);
}

static void hubTap(int16_t x, int16_t y) {
  if (town.open()) { hubTapNY(x, y); return; }
  for (int i = 0; i < 4; i++) {
    if (x < HUB_X(i) || x > HUB_X(i) + HUB_W || y < HUB_Y(i) || y > HUB_Y(i) + HUB_H) continue;
    sfxPlay(SFX_TAP);
    if (i == 0) {  // la Pokedex de siempre, encima del pueblo
      galleryOpen = true;
      galleryPage = 0;
      galleryDetail = 0;
      galleryDirty = true;
    } else if (i == 1) {
      villageScr = VS_SANCT;
      sanctPage = 0;
    } else if (i == 2) {
      openVillage(VS_NURSERY);
    } else {
      villageScr = VS_POST;
      postPage = 0;
    }
    return;
  }
  if (y > 370) closeVillage();
}

// ---------- Santuario ----------
static uint8_t sanctPages() { return col.sanctN ? (col.sanctN + SANCT_PER_PAGE - 1) / SANCT_PER_PAGE : 1; }

static void renderSanctuary() {
  char head[24];
  snprintf(head, sizeof(head), "Sanctuary %u", col.sanctN);
  villageHeader(head);
  if (explorePick >= 0) drawCenteredWrap("Who's going on the trip?", 66, 300, 22, 1, VL_PINK);
  if (!col.sanctN) {
    printCenteredFit("Nobody lives here yet.", 170, 360, UI_INK);
    printCenteredFit("Hatch eggs in the Nursery,", 214, 360, VL_GREY);
    printCenteredFit("or say a proper farewell.", 244, 360, VL_GREY);
    villageBack(392);
    return;
  }
  for (int k = 0; k < SANCT_PER_PAGE; k++) {
    int i = sanctPage * SANCT_PER_PAGE + k;
    if (i >= col.sanctN) break;
    const PetRecord &r = col.sanct[i];
    int x = GAL_X + (k % 4) * GAL_CELL, y = GAL_Y + (k / 4) * GAL_CELL;
    const uint8_t *t = thumbs.get(r.species);
    if (t) drawThumb(t, x, y, 2, false);
    else {
      char num[8];
      snprintf(num, sizeof(num), "%d", r.species);
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(x + 24, y + 32);
      printT(num);
    }
    if (r.flags & PR_SHINY) {
      gfx->setTextColor(VL_GOLD);
      setSize(2);
      setCur(x + 62, y + 4);
      printT("*");
    }
    if (r.flags & PR_FOUNDER) drawHeart(x + 12, y + 10, 6, VL_PINK);
    if (r.flags & PR_HOME) {  // casita: vive en casa
      gfx->fillTriangle(x + 4, y + 70, x + 20, y + 70, x + 12, y + 60, 0x5DCD);
      gfx->fillRect(x + 6, y + 70, 12, 8, 0x5DCD);
    }
    if (r.flags & PR_NEW) gfx->fillCircle(x + 68, y + 66, 6, UI_BAR_BAD);
  }
  uint8_t np = sanctPages();
  for (int i = 0; i < np && np > 1; i++) {
    int dx = CX - (np - 1) * 6 + i * 12;
    if (i == sanctPage) gfx->fillCircle(dx, 330, 4, UI_INK);
    else gfx->drawCircle(dx, 330, 3, UI_INK);
  }
  if (town.open() && explorePick < 0) {
    gfx->fillRoundRect(CX - 100, MEADOW_BTN_Y + 4, 200, 36, 12, VL_GREEN);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(centerX("Visit the Meadow", 2), MEADOW_BTN_Y + 15);
    printT("Visit the Meadow");
  }
  villageBack(396);
}

static void sanctuaryTap(int16_t x, int16_t y) {
  if (y < 72 || y > 384) { explorePick = -1; villageUp(); return; }
  if (y >= MEADOW_BTN_Y && y <= MEADOW_BTN_Y + 40) {
    if (town.open() && col.sanctN && explorePick < 0) { sfxPlay(SFX_TAP); openMeadow(); }
    return;
  }
  if (x < GAL_X || y < GAL_Y) return;
  int c = (x - GAL_X) / GAL_CELL, r = (y - GAL_Y) / GAL_CELL;
  if (c > 3 || r > 2) return;
  int i = sanctPage * SANCT_PER_PAGE + r * 4 + c;
  if (i >= col.sanctN) return;
  if (explorePick >= 0) { explorePickResident((uint8_t)i); return; }
  sanctSel = (int8_t)i;
  villageScr = VS_SDETAIL;
  PetRecord &rec = col.sanct[i];
  if (rec.flags & PR_NEW) { rec.flags &= ~PR_NEW; col.save(); }
  galleryPmd.load((uint8_t)rec.species, rec.flags & PR_SHINY);
  sfxPlay(SFX_TAP);
}

#define SWAP_BTN_Y 352

static void renderSanctDetail() {
  if (sanctSel < 0 || sanctSel >= col.sanctN) { villageScr = VS_SANCT; return; }
  const PetRecord &r = col.sanct[sanctSel];
  char head[32];
  snprintf(head, sizeof(head), "%s%s", (r.flags & PR_SHINY) ? "*" : "", recName(r));
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  drawFitTitle(head, 40, DEX_TBL[r.species].accent);
  char l[48];
  uint32_t lv = 1 + (r.ageMinutes + r.xpBonus) / MINUTES_PER_LEVEL;
  if (r.nick[0]) snprintf(l, sizeof(l), "%s  Lv.%lu", dexName(r.species), (unsigned long)lv);
  else snprintf(l, sizeof(l), "Lv.%lu  %s", (unsigned long)lv, traitName(r.trait));
  printCenteredFit(l, 80, 340, UI_INK);
  if (r.nick[0]) printCenteredFit(traitName(r.trait), 104, 340, VL_GREY);
  if (galleryPmd.loaded) drawPmdActM(galleryPmd, PMD_IDLE, CX, 270, millis(), true, false, 5);
  else {
    const uint8_t *t = thumbs.get(r.species);
    if (t) drawThumb(t, CX - GAL_CELL, 130, 4, false);
  }
  if (r.flags & PR_FOUNDER) {
    drawHeart(CX - 70, 296, 7, VL_PINK);
    printCenteredFit("Founder", 290, 200, VL_PINK);
  }
  if (r.bornDay && villageEpoch()) {
    uint32_t today = clockLocalDay(villageEpoch());
    uint32_t d = today > r.bornDay ? today - r.bornDay : 0;
    snprintf(l, sizeof(l), d == 1 ? "Friends for %lu day" : "Friends for %lu days", (unsigned long)d);
    printCenteredFit(l, 318, 340, VL_GREY);
  }
  bool can = pet.isEgg() ? !col.nurseryFull() : pet.canSwap();
  gfx->fillRoundRect(CX - 156, SWAP_BTN_Y, 150, 46, 14, can ? VL_PINK : UI_TRACK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(CX - 81 - textW("Buddy!", 2) / 2, SWAP_BTN_Y + 15);
  printT("Buddy!");
  bool home = r.flags & PR_HOME;
  bool canHome = home || col.homeCount() < HOME_MATES;
  gfx->fillRoundRect(CX + 6, SWAP_BTN_Y, 150, 46, 14, canHome ? 0x5DCD : UI_TRACK);
  const char *hb = home ? "Sanctuary" : "Live home";
  setCur(CX + 81 - textW(hb, 2) / 2, SWAP_BTN_Y + 15);
  printT(hb);
  if (home) printCenteredFit("Lives at home with you", 340, 300, 0x5DCD);
  villageBack(414);
}

static void sanctDetailTap(int16_t x, int16_t y) {
  if (y >= SWAP_BTN_Y && y <= SWAP_BTN_Y + 46 && x > CX) {  // vivir en casa / volver
    if (sanctSel < 0 || sanctSel >= col.sanctN) return;
    PetRecord &r = col.sanct[sanctSel];
    if (r.flags & PR_HOME) r.flags &= ~PR_HOME;
    else if (col.homeCount() < HOME_MATES) r.flags |= PR_HOME;
    else { sfxPlay(SFX_DENY); villageToast("Home is full (3 is cosy)", 2000); return; }
    col.save();
    sfxPlay(SFX_HEART);
    char m[48];
    snprintf(m, sizeof(m), (r.flags & PR_HOME) ? "%s moved in!" : "%s went to the Sanctuary", recName(r));
    villageToast(m, 2000);
    return;
  }
  if (y >= SWAP_BTN_Y && y <= SWAP_BTN_Y + 46 && x >= CX - 160 && x <= CX) {
    if (sanctSel < 0 || sanctSel >= col.sanctN) return;
    if (pet.isEgg()) {
      if (!stashActiveEgg()) { sfxPlay(SFX_DENY); villageToast("Nursery full", 1800); return; }
    } else if (!pet.canSwap()) {
      sfxPlay(SFX_DENY);
      return;
    }
    PetRecord out, cur;
    bool hadPet = !pet.isEgg();
    if (hadPet) pet.toRecord(cur);
    col.takeFromSanctuary((uint8_t)sanctSel, out);
    if (out.flags & PR_HOME) {  // cambian de sitio: el anterior se queda en casa
      out.flags &= ~PR_HOME;
      cur.flags |= PR_HOME;
    }
    if (hadPet) col.addToSanctuary(cur);
    pet.fromRecord(out);
    sfxPlay(SFX_HEART);
    char m[48];
    snprintf(m, sizeof(m), "%s is your buddy!", recName(out));
    villageToast(m, 2200);
    closeVillage();
    return;
  }
  villageUp();
}

// ---------- Guarderia ----------
#define INC_Y 254
#define INC_X(n) (CX - 86 + (n) * 172)
#define STORE_Y 340

// ---------- Nurse El: habla por sucesos, como un NPC ----------
// Dice algo al llegar, al tocarla, al meter/abrigar un huevo y tras una
// eclosion; si no pasa nada, solo una frase suelta cada minuto mas o menos.
// Cada frase: el bocadillo dura CARE_SAY_MS y asiente una vez.
static uint8_t nurserySituation(uint32_t e) {
  uint8_t stored = col.eggN - col.incubatingCount();
  if (col.readyCount(e)) return 0;                                  // hay uno listo
  if (stored && col.incubatingCount() < INCUBATORS) return 1;       // uno esperando
  if (col.incubatingCount()) return 2;                              // incubando
  return 3;                                                         // vacia
}

void careSay(const char *t) {
  uint32_t now = millis();
  careText = t;
  careTextAt = now;
  careNodAt = now;
  careNextChat = now + CARE_CHAT_MIN_MS + random(CARE_CHAT_SPAN_MS);
}

// frase de ambiente segun la situacion (sin repetir la anterior)
static const char *careChatLine(uint32_t e) {
  static const char *const EMPTY[] = {
    "No eggs right now.",
    "Battles can turn up eggs!",
    "Bosses sometimes drop eggs.",
    "I'll keep it warm in here.",
  };
  static const char *const WARM[] = { "Tap an egg to keep it cosy!", "They're growing nicely." };
  uint8_t sit = nurserySituation(e);
  if (sit == 0) return "One's ready! Tap it!";
  if (sit == 1) return "Tap below to warm an egg.";
  const char *const *pool;
  uint8_t n;
  if (sit == 2) {
    pool = letters.nurseryN ? letters.nursery : WARM;
    n = letters.nurseryN ? letters.nurseryN : 2;
  } else {
    pool = letters.nurseryEmptyN ? letters.nurseryEmpty : EMPTY;
    n = letters.nurseryEmptyN ? letters.nurseryEmptyN : 4;
    if (!letters.nurseryEmptyN && town.open() && random(3) == 0) return "Lucky Eggs are in the Shop!";
  }
  uint8_t k = (uint8_t)random(n);
  if (n > 1 && pool[k] == careText) k = (k + 1) % n;
  return pool[k];
}

void careGreet() {
  uint32_t e = villageEpoch();
  static const char *const HI[] = { "Hello! Welcome back.", "Oh, hi there!", "Welcome to the Nursery!" };
  uint8_t sit = nurserySituation(e);
  if (sit == 0) careSay("Hi! One of the eggs is ready!");
  else if (sit == 1) careSay("Hi! Tap below to warm an egg.");
  else careSay(HI[random(3)]);
}

static void renderNursery() {
  villageHeader("Nursery");
  uint32_t now = millis(), e = villageEpoch();
  // cuidadora + bocadillo
  int carex = CX - 112;
  if (careNextChat && now >= careNextChat) careSay(careChatLine(e));  // frase suelta
  if (careText && now - careTextAt > CARE_SAY_MS) careText = nullptr;
  if (carePmd.loaded) {
    // En reposo: quieta, respirando entre sus dos primeros frames (los otros dos
    // del Idle la giran de lado). Cada ~14 s mira a su alrededor una vez; asiente
    // una vez al hablar y saluda al llegar.
    uint8_t act = PMD_IDLE;
    uint32_t t = ((now / 1400) % 2) ? 300 : 100;  // frame 0 / frame 1
    if (!careLookAt) careLookAt = now;
    uint32_t lookT = now - careLookAt;
    if (lookT > CARE_LOOK_EVERY_MS) {
      uint32_t lt = (lookT - CARE_LOOK_EVERY_MS) / 2;  // a media velocidad, una vuelta
      if (lt < 940) t = lt;
      else careLookAt = now;
    }
    if (careWaveAt && now - careWaveAt < CARE_WAVE_MS && carePmd.has(PMD_POSE)) {
      act = PMD_POSE;
      t = (now - careWaveAt) * 2 / 3;
      careLookAt = now;
    } else if (careNodAt && now - careNodAt < CARE_NOD_MS && carePmd.has(PMD_NOD)) {
      act = PMD_NOD;
      t = (now - careNodAt) * 2 / 3;
      careLookAt = now;
    }
    drawPmdActM(carePmd, act, carex, 196, t, true, false, 3);
  } else {  // sin pack: figurita provisional
    gfx->fillCircle(carex, 108, 22, 0xFE59);
    gfx->drawCircle(carex, 108, 22, UI_INK);
    gfx->fillCircle(carex - 8, 104, 3, UI_INK);
    gfx->fillCircle(carex + 8, 104, 3, UI_INK);
    gfx->drawLine(carex - 5, 116, carex + 5, 116, UI_INK);
    gfx->fillRoundRect(carex - 26, 132, 52, 60, 14, VL_PINK);
    drawHeart(carex, 156, 7, UI_WHITE);
  }
  if (careText) {
    // bocadillo: hasta 4 lineas grandes; si la frase es mas larga, letra pequeña
    int bx = CX - 54, by = 76, bw = 210;
    uint8_t sz = 2;
    int lh = 22;
    int lines = wrapText(careText, bx + 12, by + 30, bw - 24, 2, lh, 0, 4, UI_INK, false);
    if (lines > 4) {
      sz = 1;
      lh = 12;
      lines = wrapText(careText, bx + 12, by + 30, bw - 24, 1, lh, 0, 8, UI_INK, false);
      if (lines > 8) lines = 8;
    }
    int bh = 40 + lines * lh;
    gfx->fillRoundRect(bx, by, bw, bh, 14, UI_WHITE);
    gfx->drawRoundRect(bx, by, bw, bh, 14, UI_INK);
    gfx->fillTriangle(bx, by + 30, bx - 16, by + 40, bx, by + 44, UI_WHITE);
    gfx->setTextColor(VL_PINK);
    setSize(1);
    setCur(bx + 12, by + 10);
    printT(letters.caretaker);
    wrapText(careText, bx + 12, by + 30, bw - 24, sz, lh, 0, sz == 2 ? 4 : 8, UI_INK, true);
  }

  // incubadoras
  for (uint8_t n = 0; n < INCUBATORS; n++) {
    int cx = INC_X(n);
    gfx->fillRoundRect(cx - 62, INC_Y - 46, 124, 118, 18, 0xFF9B);
    gfx->drawRoundRect(cx - 62, INC_Y - 46, 124, 118, 18, VL_GOLD);
    int8_t i = col.incubatorSlot(n);
    if (i < 0) {
      gfx->setTextColor(VL_GREY);
      setSize(1);
      setCur(cx - textW("empty", 1) / 2, INC_Y);
      printT("empty");
      continue;
    }
    const EggSlot &egg = col.eggs[i];
    bool ready = col.eggReady(i, e);
    int wob = ready ? ((now / 120) % 4 == 0 ? -3 : (now / 120) % 4 == 2 ? 3 : 0) : 0;
    drawNurseryEgg(cx + wob, INC_Y, 30, tierColor(egg.tier), ready);
    char t[24];
    if (ready) snprintf(t, sizeof(t), "Hatch!");
    else fmtLeft(t, sizeof(t), col.eggMinutesLeft(i, e));
    gfx->setTextColor(ready ? UI_BAR_BAD : UI_INK);
    setSize(2);
    setCur(cx - textW(t, 2) / 2, INC_Y + 42);
    printT(t);
  }
  // huevos guardados
  uint8_t stored = col.eggN - col.incubatingCount();
  char s[40];
  snprintf(s, sizeof(s), stored == 1 ? "1 egg waiting" : "%u eggs waiting", stored);
  int sx = CX - (int)stored * 14 + 7;
  for (uint8_t k = 0, shown = 0; k < col.eggN; k++) {
    if (col.eggs[k].startEpoch) continue;
    drawNurseryEgg(sx + shown * 28, STORE_Y, 11, tierColor(col.eggs[k].tier), false);
    shown++;
  }
  bool canInc = stored && col.incubatingCount() < INCUBATORS;
  printCenteredFit(stored ? (canInc ? "Tap to incubate" : s) : "No eggs waiting", STORE_Y + 20, 300,
                   canInc ? VL_PINK : VL_GREY);
  villageBack(410);
}

static void nurseryTap(int16_t x, int16_t y) {
  uint32_t e = villageEpoch();
  if (y < 72 || y > 396) { villageUp(); return; }
  for (uint8_t n = 0; n < INCUBATORS; n++) {
    int cx = INC_X(n);
    if (x < cx - 62 || x > cx + 62 || y < INC_Y - 46 || y > INC_Y + 72) continue;
    int8_t i = col.incubatorSlot(n);
    if (i < 0) break;  // incubadora vacia: cae al "incubar"
    if (col.eggReady(i, e)) {
      uint8_t tierBefore = col.eggs[i].tier;
      PetRecord r;
      if (!col.hatchEgg(i, e, clockLocalDay(e), r)) {
        sfxPlay(SFX_DENY);
        villageToast("Sanctuary is full", 2000);
        return;
      }
      pet.registerHatched(r.species, r.flags & PR_SHINY);
      coinsEarn(CO_HATCH, 10);
      {
        char m[44];
        snprintf(m, sizeof(m), "%s hatched in the Nursery", dexName(r.species));
        comp.remember(clockLocalDay(e), MEM_HATCH, r.species, r.uid, m);
      }
      hatchedRec = r;
      hatchTier = tierBefore;
      galleryPmd.load((uint8_t)r.species, r.flags & PR_SHINY);
      hatchAnimAt = millis();
      villageScr = VS_HATCHING;
      sfxPlay(SFX_TAP);
    } else if (col.warmEgg(i, e)) {
      sfxPlay(SFX_HEART);
      careSay("Cosy! That'll hatch a bit sooner.");
    } else {
      sfxPlay(SFX_TAP);
      careSay("It's nice and warm already.");
    }
    return;
  }
  // tocar a Nurse El (o su bocadillo): dice algo
  if (y < INC_Y - 50 && x < CX + 160) {
    sfxPlay(SFX_TAP);
    careSay(careChatLine(e));
    return;
  }
  if (y >= INC_Y - 46) {  // abajo / incubadora vacia: incubar el siguiente
    int8_t s = col.firstStoredEgg();
    if (s >= 0 && col.incubate(s, e)) {
      sfxPlay(SFX_TAP);
      careSay("Into the incubator it goes!");
    } else if (s < 0 && !col.eggN) {
      sfxPlay(SFX_DENY);
      careSay("No eggs to warm yet.");
    } else sfxPlay(SFX_DENY);
  }
}

static void renderHatched();
// el huevo tiembla cada vez mas, se agrieta y estalla en un destello
static void renderHatching() {
  uint32_t now = millis(), t = now - hatchAnimAt;
  if (t >= HATCH_ANIM_MS) {
    villageScr = VS_HATCHED;
    careWaveAt = now;  // Nurse El lo celebra cuando vuelvas a la Guarderia
    sfxPlay(SFX_HATCH);
    renderHatched();
    return;
  }
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  drawCenteredWrap("Oh! It's hatching!", 66, 360, 22, 1, VL_PINK);
  int amp = 1 + (int)(t * 10 / HATCH_ANIM_MS);
  int phase = (now / 70) % 4;
  int wob = phase == 0 ? -amp : phase == 2 ? amp : 0;
  bool cracked = t > HATCH_ANIM_MS * 45 / 100;
  drawNurseryEgg(CX + wob, 240, 62, tierColor(hatchTier), cracked);
  if (t > HATCH_ANIM_MS * 65 / 100) {  // mas grietas
    gfx->drawLine(CX - 30 + wob, 200, CX - 10 + wob, 224, UI_INK);
    gfx->drawLine(CX - 10 + wob, 224, CX + 14 + wob, 206, UI_INK);
    gfx->drawLine(CX + 20 + wob, 270, CX + 36 + wob, 252, UI_INK);
  }
  if (t > HATCH_ANIM_MS * 80 / 100) {  // destello blanco que crece
    uint32_t ft = t - HATCH_ANIM_MS * 80 / 100;
    int r = 20 + (int)(ft * 240 / (HATCH_ANIM_MS / 5));
    gfx->fillCircle(CX, 240, r, UI_WHITE);
  }
}

static void renderHatched() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  uint32_t now = millis();
  for (int k = 0; k < 8; k++) {  // corazones flotando
    int hx = CX - 170 + k * 48, hy = 380 - (int)((now / 12 + k * 53) % 300);
    drawHeart(hx, hy, 6, k % 2 ? VL_PINK : 0xFE59);
  }
  char l[48];
  snprintf(l, sizeof(l), "%s%s hatched!", (hatchedRec.flags & PR_SHINY) ? "*" : "", dexName(hatchedRec.species));
  drawCenteredWrap(l, 54, 380, 22, 2, VL_PINK);
  if (galleryPmd.loaded) drawPmdActM(galleryPmd, galleryPmd.has(PMD_POSE) ? PMD_POSE : PMD_IDLE, CX, 290, now, true, false, 5);
  else {
    const uint8_t *t = thumbs.get(hatchedRec.species);
    if (t) drawThumb(t, CX - GAL_CELL, 140, 4, false);
  }
  snprintf(l, sizeof(l), "A %s little one.", traitName(hatchedRec.trait));
  printCenteredFit(l, 318, 360, UI_INK);
  printCenteredFit("Gone to play in the Sanctuary", 350, 380, VL_GREY);
  villageBack(400);
}

// ---------- Oficina de Correos ----------
// las cartas se listan de la mas nueva a la mas antigua
static int8_t mailAt(int row) {
  int i = (int)col.mailN - 1 - row;
  return i >= 0 ? (int8_t)i : -1;
}

static uint16_t curYear() {
  struct tm t = {};
  clockLocalTime(villageEpoch(), t);
  return (uint16_t)(t.tm_year + 1900);
}

#define POST_Y0 84
#define POST_RH 56

static void renderPost() {
  villageHeader("Post Office");
  if (!col.mailN) {
    drawEnvelope(CX - 40, 150, 80, 54, VL_GREY);
    printCenteredFit("No letters yet.", 230, 360, UI_INK);
    printCenteredFit(letters.count ? "Keep caring - mail will come!" : "(no letters.txt on the SD card)", 262, 380,
                     VL_GREY);
    villageBack(392);
    return;
  }
  uint16_t yr = curYear();
  for (int k = 0; k < POST_ROWS; k++) {
    int8_t i = mailAt(postPage * POST_ROWS + k);
    if (i < 0) break;
    const Mail &m = col.mail[i];
    const Letter *L = letters.findMail(m.hash, yr);
    int y = POST_Y0 + k * POST_RH;
    gfx->fillRoundRect(CX - 170, y, 340, POST_RH - 8, 12, m.read ? UI_WHITE : 0xFF9B);
    gfx->drawRoundRect(CX - 170, y, 340, POST_RH - 8, 12, m.read ? UI_TRACK : VL_PINK);
    drawEnvelope(CX - 158, y + 12, 34, 24, m.read ? VL_GREY : UI_INK);
    if (!m.read) drawHeart(CX - 141, y + 22, 4, VL_PINK);
    char subj[40];
    snprintf(subj, sizeof(subj), "%s", L ? (*L->subject ? L->subject : "(no subject)") : "(letter missing)");
    uint8_t sz = textW(subj, 2) > 260 ? 1 : 2;
    gfx->setTextColor(UI_INK);
    setSize(sz);
    setCur(CX - 112, y + (sz == 2 ? 10 : 12));
    printT(subj);
    if (L && *L->from) {
      gfx->setTextColor(VL_GREY);
      setSize(1);
      setCur(CX - 112, y + 32);
      char f[32];
      snprintf(f, sizeof(f), "from %s", L->from);
      printT(f);
    }
  }
  uint8_t np = (col.mailN + POST_ROWS - 1) / POST_ROWS;
  for (int i = 0; i < np && np > 1; i++) {
    int dx = CX - (np - 1) * 6 + i * 12;
    if (i == postPage) gfx->fillCircle(dx, 372, 4, UI_INK);
    else gfx->drawCircle(dx, 372, 3, UI_INK);
  }
  villageBack(396);
}

static void postTap(int16_t x, int16_t y) {
  if (y < 72 || y > 380) { villageUp(); return; }
  if (y < POST_Y0) return;
  int k = (y - POST_Y0) / POST_RH;
  if (k >= POST_ROWS) return;
  int8_t i = mailAt(postPage * POST_ROWS + k);
  if (i < 0) return;
  letterSel = i;
  letterPage = 0;
  villageScr = VS_LETTER;
  if (!col.mail[i].read) {
    col.mail[i].read = 1;
    col.save();
  }
  sfxPlay(SFX_TAP);
}

#define LETTER_LINES 9
#define LETTER_X (CX - 168)
#define LETTER_W 336

static void renderLetter() {
  if (letterSel < 0 || letterSel >= col.mailN) { villageScr = VS_POST; return; }
  const Letter *L = letters.findMail(col.mail[letterSel].hash, curYear());
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(0xFFDB);  // papel
  for (int k = 0; k < 5; k++) drawHeart(CX - 100 + k * 50, 26, 5, VL_PINK);
  if (!L) {
    printCenteredFit("This letter isn't on the", 180, 380, UI_INK);
    printCenteredFit("SD card any more.", 210, 380, UI_INK);
    villageBack(400);
    return;
  }
  drawCenteredWrap(*L->subject ? L->subject : "A letter", 42, 360, 22, 2, VL_PINK);
  static char body[2048];
  letterFormat(L->body, petDisplayNameSafe(), body, sizeof(body));
  int total = wrapText(body, LETTER_X, 96, LETTER_W, 2, 26, 0, LETTER_LINES, UI_INK, false);
  letterPages = (uint8_t)((total + LETTER_LINES - 1) / LETTER_LINES);
  if (!letterPages) letterPages = 1;
  if (letterPage >= letterPages) letterPage = letterPages - 1;
  wrapText(body, LETTER_X, 96, LETTER_W, 2, 26, letterPage * LETTER_LINES, LETTER_LINES, UI_INK, true);
  bool last = letterPage + 1 >= letterPages;
  if (last && *L->from) {
    char f[40];
    snprintf(f, sizeof(f), "- %s", L->from);
    gfx->setTextColor(VL_PINK);
    setSize(2);
    setCur(CX + 150 - textW(f, 2), 340);
    printT(f);
  }
  gfx->setTextColor(VL_GREY);
  setSize(2);
  char pg[24];
  if (last) snprintf(pg, sizeof(pg), "< back");
  else snprintf(pg, sizeof(pg), "tap for more  %u/%u", letterPage + 1, letterPages);
  setCur(centerX(pg, 2), 396);
  printT(pg);
}

const char *petDisplayNameSafe() {
  if (pet.isEgg()) return "your egg";
  return pet.nick[0] ? pet.nick : dexName(pet.speciesId);
}

static void letterTap(int16_t x, int16_t y) {
  if (y < 72) { villageUp(); return; }
  if (letterPage + 1 < letterPages) letterPage++;
  else villageUp();
}

// ---------- entrada desde TamaPoke.ino ----------
void renderVillage() {
  switch (villageScr) {
    case VS_HUB: renderHub(); break;
    case VS_SANCT: renderSanctuary(); break;
    case VS_SDETAIL: renderSanctDetail(); break;
    case VS_NURSERY: renderNursery(); break;
    case VS_HATCHED: renderHatched(); break;
    case VS_HATCHING: renderHatching(); break;
    case VS_SHOP: renderShop(); break;
    case VS_HOME: renderHome(); break;
    case VS_EXPLORE: renderExplore(); break;
    case VS_EXRESULT: renderExResult(); break;
    case VS_MEADOW: renderMeadow(); break;
    case VS_POST: renderPost(); break;
    case VS_LETTER: renderLetter(); break;
  }
  flushUI();
}

void villageTap(int16_t x, int16_t y) {
  switch (villageScr) {
    case VS_HUB: hubTap(x, y); break;
    case VS_SANCT: sanctuaryTap(x, y); break;
    case VS_SDETAIL: sanctDetailTap(x, y); break;
    case VS_NURSERY: nurseryTap(x, y); break;
    case VS_HATCHED: villageUp(); break;
    case VS_HATCHING: break;  // que se vea entera
    case VS_SHOP: shopTap(x, y); break;
    case VS_HOME: homeTap(x, y); break;
    case VS_EXPLORE: exploreTap(x, y); break;
    case VS_EXRESULT: villageUp(); break;
    case VS_MEADOW: meadowTap(x, y); break;
    case VS_POST: postTap(x, y); break;
    case VS_LETTER: letterTap(x, y); break;
  }
}

// deslizar de lado dentro del pueblo: pasar pagina o volver
void villageSwipe(int dir) {
  if (villageScr == VS_HATCHING) return;
  if (villageScr == VS_MEADOW) { meadowSwipe(dir); return; }
  if (villageScr == VS_SHOP) {
    int np = shopPage - dir;
    if (np < 0) { villageUp(); return; }
    if (np < (SHOP_COUNT + 3) / 4) { shopPage = np; shopSel = -1; }
    return;
  }
  if (villageScr == VS_HOME) {
    int np = homePage - dir;
    if (np < 0) { villageUp(); return; }
    if (np < homePages()) homePage = np;
    return;
  }
  if (villageScr == VS_SANCT) {
    int np = sanctPage - dir;
    if (np < 0) { villageUp(); return; }
    if (np < sanctPages()) sanctPage = np;
    return;
  }
  if (villageScr == VS_POST) {
    int pages = (col.mailN + POST_ROWS - 1) / POST_ROWS;
    int np = postPage - dir;
    if (np < 0) { villageUp(); return; }
    if (np < pages) postPage = np;
    return;
  }
  if (villageScr == VS_LETTER && dir < 0) {
    if (letterPage + 1 < letterPages) letterPage++;
    return;
  }
  if (villageScr == VS_LETTER && dir > 0 && letterPage > 0) {
    letterPage--;
    return;
  }
  villageUp();
}

// iconos de la pantalla principal: cartas sin leer / huevos listos
#define MAILICON_X 30
#define MAILICON_Y 136
#define EGGICON_Y 190

void drawVillageIcons() {
  unsigned u = col.unreadCount();
  if (u) {
    int bob = (millis() / 400) % 2 ? 0 : -2;
    drawEnvelope(MAILICON_X, MAILICON_Y + bob, 40, 28, UI_INK);
    drawHeart(MAILICON_X + 20, MAILICON_Y + 12 + bob, 4, VL_PINK);
  }
  if (col.readyCount(villageEpoch())) {
    int wob = (millis() / 150) % 4 == 0 ? -2 : (millis() / 150) % 4 == 2 ? 2 : 0;
    drawNurseryEgg(MAILICON_X + 20 + wob, EGGICON_Y + 16, 16, 0x9F3B, true);
  }
  if (town.exploreDone(villageEpoch())) {  // bandera: alguien volvio de viaje
    int x = MAILICON_X + 14, y = EGGICON_Y + 50;
    gfx->drawLine(x, y, x, y + 34, UI_INK);
    gfx->fillTriangle(x, y, x, y + 16, x + 24, y + 8, VL_PINK);
  }
}

// true si el toque abrio algo
bool villageIconTap(int16_t x, int16_t y) {
  if (x > MAILICON_X + 54) return false;
  if (town.exploreDone(villageEpoch()) && y >= EGGICON_Y + 46 && y <= EGGICON_Y + 92) {
    openVillage(VS_EXPLORE);
    sfxPlay(SFX_TAP);
    return true;
  }
  if (col.unreadCount() && y >= MAILICON_Y - 12 && y <= MAILICON_Y + 40) {
    openVillage(VS_POST);
    postPage = 0;
    sfxPlay(SFX_TAP);
    return true;
  }
  if (col.readyCount(villageEpoch()) && y >= EGGICON_Y - 8 && y <= EGGICON_Y + 44) {
    openVillage(VS_NURSERY);
    sfxPlay(SFX_TAP);
    return true;
  }
  return false;
}

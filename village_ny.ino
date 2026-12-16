// ---------- Love Village: actualizacion de Año Nuevo ----------
// Monedas, Tienda, Casa (decoracion en la pantalla principal), Expediciones y
// el Prado del Santuario. Se abre el 1 de enero (NY_YEAR) o con XNY.
// Va despues de village.ino (orden alfabetico de las pestañas).

#define COIN_GOLD 0xFE60

uint8_t shopPage = 0;
int8_t shopSel = -1;           // primer toque selecciona, el segundo compra
uint8_t homePage = 0;
int8_t explorePick = -1;       // lugar elegido: el Santuario pasa a "modo elegir"
ExploreResult exResult;
PetRecord exWho;
uint32_t exResultAt = 0;

// ---------- monedas ----------
void drawCoin(int x, int y, int r) {
  gfx->fillCircle(x, y, r, COIN_GOLD);
  gfx->drawCircle(x, y, r, 0xB400);
  gfx->drawCircle(x, y, r - 2, 0xFFE0);
}

void drawCoins(int y) {
  char s[16];
  snprintf(s, sizeof(s), "%lu", (unsigned long)town.coins);
  int w = textW(s, 2) + 24;
  drawCoin(CX - w / 2 + 8, y + 7, 8);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(CX - w / 2 + 22, y);
  printT(s);
}

static uint32_t nyToday() {
  uint32_t e = villageEpoch();
  return e ? clockLocalDay(e) : 0;
}

// monedas ganadas: aviso pequeño y sonido (solo si de verdad sumo)
void coinsEarn(uint8_t src, uint16_t amount) {
  uint16_t got = town.earn(src, amount, nyToday());
  if (!got || src == CO_CARE || src == CO_WAVE) return;  // estos suman en silencio
  char m[32];
  snprintf(m, sizeof(m), "+%u coins", got);
  villageToast(m, 1600);
}

// se llama desde checkMail(): abre el Año Nuevo y da el bonus diario
void nyTick(uint16_t year) {
  if (town.checkUnlock(year)) {
    sfxPlay(SFX_MEDAL);
    villageToast("Happy New Year! +250 coins", 4000);
    return;
  }
  if (town.open()) {
    uint16_t got = town.earn(CO_LOGIN, 15, nyToday());
    if (got) villageToast("Daily bonus: +15 coins", 2200);
  }
}

// ---------- decoracion (pantalla principal) ----------
static void decorTree(int x, int g, uint32_t now) {
  gfx->fillRect(x - 6, g - 18, 12, 18, 0x8A22);
  gfx->fillTriangle(x - 38, g - 18, x + 38, g - 18, x, g - 62, 0x2C08);
  gfx->fillTriangle(x - 32, g - 48, x + 32, g - 48, x, g - 88, 0x2C08);
  gfx->fillTriangle(x - 24, g - 76, x + 24, g - 76, x, g - 112, 0x2C08);
  static const int8_t B[][2] = { { -20, -30 }, { 14, -36 }, { -8, -60 }, { 18, -64 }, { -12, -88 }, { 6, -96 } };
  static const uint16_t BC[] = { 0xF800, 0xFFE0, 0x001F, 0xF81F };
  for (int i = 0; i < 6; i++) gfx->fillCircle(x + B[i][0], g + B[i][1], 4, BC[(i + now / 500) % 4]);
  // estrella
  gfx->fillTriangle(x - 8, g - 110, x + 8, g - 110, x, g - 124, 0xFFE0);
  gfx->fillTriangle(x - 8, g - 118, x + 8, g - 118, x, g - 104, 0xFFE0);
}

static void decorSnowman(int x, int g) {
  gfx->fillCircle(x, g - 24, 24, UI_WHITE);
  gfx->drawCircle(x, g - 24, 24, 0xBDF7);
  gfx->fillCircle(x, g - 62, 17, UI_WHITE);
  gfx->drawCircle(x, g - 62, 17, 0xBDF7);
  gfx->fillCircle(x - 6, g - 66, 2, UI_INK);
  gfx->fillCircle(x + 6, g - 66, 2, UI_INK);
  gfx->fillTriangle(x, g - 61, x, g - 57, x + 12, g - 59, 0xFC00);
  gfx->fillRect(x - 15, g - 50, 30, 5, 0xF800);   // bufanda
  gfx->fillRect(x + 6, g - 50, 6, 16, 0xF800);
  gfx->fillRect(x - 12, g - 86, 24, 6, UI_INK);   // sombrero
  gfx->fillRect(x - 8, g - 100, 16, 14, UI_INK);
  for (int k = 0; k < 3; k++) gfx->fillCircle(x, g - 34 + k * 10, 2, UI_INK);
}

static void decorPlant(int x, int g) {
  gfx->fillRect(x - 16, g - 30, 32, 30, 0xC3A6);
  gfx->fillRect(x - 19, g - 34, 38, 6, 0xA2A4);
  gfx->fillEllipse(x - 14, g - 54, 10, 22, 0x3D8A);
  gfx->fillEllipse(x + 14, g - 54, 10, 22, 0x3D8A);
  gfx->fillEllipse(x, g - 66, 10, 28, 0x4E2C);
}

static void decorLamp(int x, int g, bool night) {
  gfx->fillRect(x - 14, g - 6, 28, 6, 0x4208);
  gfx->fillRect(x - 2, g - 100, 4, 96, 0x4208);
  if (night) gfx->fillCircle(x, g - 108, 30, 0x7B20);
  gfx->fillTriangle(x - 22, g - 96, x + 22, g - 96, x, g - 126, 0xFEB3);
  gfx->fillRect(x - 22, g - 98, 44, 4, 0xFD60);
}

static void decorBookshelf(int x, int g) {
  gfx->fillRect(x - 30, g - 96, 60, 96, 0x8A22);
  static const uint16_t C[] = { 0xF2D2, 0x4C98, 0xFE60, 0x5DCD, 0xA254 };
  for (int s = 0; s < 3; s++) {
    int y = g - 90 + s * 30;
    gfx->fillRect(x - 26, y + 24, 52, 4, 0x6181);
    for (int b = 0; b < 6; b++) gfx->fillRect(x - 24 + b * 8, y + 4 + (b % 2) * 3, 6, 20 - (b % 2) * 3, C[(b + s) % 5]);
  }
}

static void decorGifts(int x, int g) {
  gfx->fillRect(x - 34, g - 28, 34, 28, 0xF800);
  gfx->fillRect(x - 19, g - 28, 4, 28, 0xFFE0);
  gfx->fillRect(x + 2, g - 22, 28, 22, 0x4C98);
  gfx->fillRect(x + 14, g - 22, 4, 22, UI_WHITE);
  gfx->fillRect(x - 18, g - 52, 26, 24, 0x5DCD);
  gfx->fillRect(x - 7, g - 52, 4, 24, 0xF2D2);
  drawHeart(x - 5, g - 58, 5, 0xF2D2);
}

static void decorLights(uint32_t now) {
  int x0 = CX - 170, x1 = CX + 170, y0 = 126;
  int px = x0, py = y0;
  for (int k = 1; k <= 16; k++) {
    int x = x0 + (x1 - x0) * k / 16;
    int sag = (k * (16 - k)) * 22 / 64;  // catenaria aproximada
    int y = y0 + sag;
    gfx->drawLine(px, py, x, y, 0x2945);
    static const uint16_t L[] = { 0xF800, 0x07E0, 0xFFE0, 0x041F, 0xF81F };
    bool on = ((k + now / 400) % 3) != 0;
    gfx->fillCircle(x, y + 4, 4, on ? L[k % 5] : 0x4208);
    px = x;
    py = y;
  }
}

static void decorBanner() {
  int x0 = CX - 150, w = 300, y = 120;
  gfx->drawLine(x0, y, x0 + w, y, 0x2945);
  for (int k = 0; k < 10; k++) {
    int x = x0 + 6 + k * 29;
    static const uint16_t C[] = { 0xFE60, 0xF2D2, 0x4C98, 0x5DCD };
    gfx->fillTriangle(x, y, x + 24, y, x + 12, y + 22, C[k % 4]);
  }
  gfx->setTextColor(0xFE60);
  setSize(1);
  const char *t = "HAPPY NEW YEAR";
  setCur(centerX(t, 1), y + 28);
  printT(t);
}

static void decorRug(uint8_t item) {
  int g = PET_GROUND + 6;
  if (item == 12) {  // Love Rug
    gfx->fillEllipse(CX, g, 120, 18, 0xF2D2);
    gfx->drawEllipse(CX, g, 112, 14, UI_WHITE);
    for (int k = -2; k <= 2; k++) drawHeart(CX + k * 40, g - 3, 4, UI_WHITE);
  } else {
    gfx->fillEllipse(CX, g, 120, 18, UI_WHITE);
    gfx->drawEllipse(CX, g, 120, 18, 0xBDF7);
    for (int k = 0; k < 14; k++) gfx->fillCircle(CX - 104 + k * 16, g + ((k % 2) ? 6 : -6), 2, 0xBDF7);
  }
}

static void decorAt(uint8_t item, int x, uint32_t now, bool night) {
  int g = PET_GROUND;
  switch (item) {
    case 6: decorTree(x, g, now); break;
    case 7: decorSnowman(x, g); break;
    case 8: decorPlant(x, g); break;
    case 9: decorLamp(x, g, night); break;
    case 14: decorBookshelf(x, g); break;
    case 15: decorGifts(x, g); break;
  }
}

// justo despues del fondo y antes del Pokemon
void drawDecor(bool night) {
  if (!town.open()) return;
  uint32_t now = millis();
  uint8_t w = town.placed[DS_WALL];
  if (w == 10) decorLights(now);
  else if (w == 11) decorBanner();
  uint8_t f = town.placed[DS_FLOOR];
  if (f != DECOR_NONE) decorRug(f);
  if (town.placed[DS_LEFT] != DECOR_NONE) decorAt(town.placed[DS_LEFT], 84 + UI_DX, now, night);
  if (town.placed[DS_RIGHT] != DECOR_NONE) decorAt(town.placed[DS_RIGHT], LCD_WIDTH - 84 + UI_DX, now, night);
}

// icono pequeño de cada articulo (lista de la tienda / casa)
static void itemIcon(uint8_t item, int cx, int cy) {
  const ShopItem &it = SHOP[item];
  if (it.kind == IT_TREAT) {
    static const uint16_t C[] = { 0xF2D2, 0xFB2C, 0x5DCD, 0x4C98, 0xA254 };
    gfx->fillCircle(cx, cy, 13, C[item % 5]);
    gfx->drawCircle(cx, cy, 13, UI_INK);
    gfx->fillCircle(cx - 4, cy - 4, 3, UI_WHITE);
    return;
  }
  if (it.kind == IT_EGG) {
    drawNurseryEgg(cx, cy, 15, 0xFE60, false);
    return;
  }
  switch (it.slot) {
    case DS_LEFT: gfx->fillTriangle(cx - 12, cy + 12, cx + 12, cy + 12, cx, cy - 14, item == 6 ? 0x2C08 : 0x4E2C); break;
    case DS_RIGHT: gfx->fillRoundRect(cx - 10, cy - 14, 20, 28, 5, item == 7 ? UI_WHITE : 0x8A22);
                   gfx->drawRoundRect(cx - 10, cy - 14, 20, 28, 5, UI_INK); break;
    case DS_WALL: for (int k = 0; k < 4; k++) gfx->fillCircle(cx - 12 + k * 8, cy + (k % 2) * 4, 3, k % 2 ? 0xFFE0 : 0xF800); break;
    default: gfx->fillEllipse(cx, cy + 4, 15, 6, item == 12 ? 0xF2D2 : UI_WHITE);
             gfx->drawEllipse(cx, cy + 4, 15, 6, UI_INK); break;
  }
}

// ---------- hub de 7 casas ----------
#define NYT_W 104
#define NYT_H 92
static void nyTileCenter(int i, int &cx, int &cy) {
  if (i < 2) { cx = CX - 58 + i * 116; cy = 132; }
  else if (i < 5) { cx = CX - 112 + (i - 2) * 112; cy = 234; }
  else { cx = CX - 58 + (i - 5) * 116; cy = 336; }
}

void renderHubNY() {
  villageHeader("Love Village");
  drawCoins(58);
  static const char *const LBL[7] = { "Pokedex", "Sanctuary", "Nursery", "Post", "Shop", "Home", "Explore" };
  uint32_t e = villageEpoch();
  for (int i = 0; i < 7; i++) {
    int cx, cy;
    nyTileCenter(i, cx, cy);
    int x = cx - NYT_W / 2, y = cy - NYT_H / 2;
    gfx->fillRoundRect(x, y, NYT_W, NYT_H, 14, UI_WHITE);
    gfx->drawRoundRect(x, y, NYT_W, NYT_H, 14, VL_PINK);
    int iy = cy - 12;
    unsigned b = 0;
    switch (i) {
      case 0:
        gfx->fillCircle(cx, iy, 17, VL_PINK);
        gfx->fillRect(cx - 18, iy + 1, 37, 18, UI_WHITE);
        gfx->drawCircle(cx, iy, 17, UI_INK);
        gfx->drawLine(cx - 17, iy, cx + 17, iy, UI_INK);
        gfx->fillCircle(cx, iy, 4, UI_WHITE);
        gfx->drawCircle(cx, iy, 4, UI_INK);
        break;
      case 1:
        gfx->fillTriangle(cx - 22, iy, cx + 22, iy, cx, iy - 18, VL_PINK);
        gfx->drawRect(cx - 16, iy, 32, 18, UI_INK);
        drawHeart(cx, iy + 6, 5, VL_PINK);
        b = col.newInSanctuary();
        break;
      case 2:
        drawNurseryEgg(cx - 10, iy, 14, UI_BG_DAY, false);
        drawNurseryEgg(cx + 12, iy + 3, 11, 0x9F3B, false);
        b = col.readyCount(e);
        break;
      case 3:
        drawEnvelope(cx - 20, iy - 13, 40, 26, UI_INK);
        b = col.unreadCount();
        break;
      case 4:  // tienda: toldo
        for (int k = 0; k < 4; k++) gfx->fillRect(cx - 24 + k * 12, iy - 16, 12, 10, k % 2 ? UI_WHITE : VL_PINK);
        gfx->drawRect(cx - 24, iy - 16, 48, 10, UI_INK);
        gfx->fillRect(cx - 20, iy - 6, 40, 20, 0xFF9B);
        gfx->drawRect(cx - 20, iy - 6, 40, 20, UI_INK);
        drawCoin(cx, iy + 4, 6);
        break;
      case 5:  // casa
        gfx->fillTriangle(cx - 22, iy - 2, cx + 22, iy - 2, cx, iy - 20, 0xC3A6);
        gfx->fillRect(cx - 16, iy - 2, 32, 20, 0xFF9B);
        gfx->drawRect(cx - 16, iy - 2, 32, 20, UI_INK);
        gfx->fillRect(cx - 4, iy + 6, 8, 12, 0x8A22);
        break;
      default:  // mapa con bandera
        gfx->fillRect(cx - 20, iy - 14, 40, 28, 0xFF9B);
        gfx->drawRect(cx - 20, iy - 14, 40, 28, UI_INK);
        gfx->drawLine(cx - 12, iy + 6, cx + 2, iy - 2, UI_BAR_BAD);
        gfx->drawLine(cx + 2, iy - 2, cx + 10, iy + 4, UI_BAR_BAD);
        gfx->drawLine(cx + 10, iy + 4, cx + 10, iy - 12, UI_INK);
        gfx->fillTriangle(cx + 10, iy - 12, cx + 10, iy - 4, cx + 20, iy - 8, VL_PINK);
        b = town.exploreDone(e) ? 1 : 0;
        break;
    }
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(cx - textW(LBL[i], 2) / 2, cy + 18);
    printT(LBL[i]);
    badge(x + NYT_W - 10, y + 10, b);
  }
  villageBack(400);
}

void hubTapNY(int16_t x, int16_t y) {
  for (int i = 0; i < 7; i++) {
    int cx, cy;
    nyTileCenter(i, cx, cy);
    if (abs(x - cx) > NYT_W / 2 || abs(y - cy) > NYT_H / 2) continue;
    sfxPlay(SFX_TAP);
    switch (i) {
      case 0: galleryOpen = true; galleryPage = 0; galleryDetail = 0; galleryDirty = true; break;
      case 1: villageScr = VS_SANCT; sanctPage = 0; explorePick = -1; break;
      case 2: openVillage(VS_NURSERY); break;
      case 3: villageScr = VS_POST; postPage = 0; break;
      case 4: villageScr = VS_SHOP; shopPage = 0; shopSel = -1; break;
      case 5: villageScr = VS_HOME; homePage = 0; break;
      default: villageScr = VS_EXPLORE; explorePick = -1; break;
    }
    return;
  }
  if (y > 382) closeVillage();
}

// ---------- tienda ----------
#define SHOP_ROWS 4
#define SHOP_Y0 92
#define SHOP_RH 66
#define SHOP_PAGES ((SHOP_COUNT + SHOP_ROWS - 1) / SHOP_ROWS)

void renderShop() {
  villageHeader("Shop");
  drawCoins(64);
  for (int k = 0; k < SHOP_ROWS; k++) {
    int i = shopPage * SHOP_ROWS + k;
    if (i >= SHOP_COUNT) break;
    const ShopItem &it = SHOP[i];
    int y = SHOP_Y0 + k * SHOP_RH;
    bool owned = it.kind == IT_DECOR && town.owns(i);
    bool sel = shopSel == i;
    gfx->fillRoundRect(CX - 176, y, 352, SHOP_RH - 8, 12, sel ? 0xFF9B : UI_WHITE);
    gfx->drawRoundRect(CX - 176, y, 352, SHOP_RH - 8, 12, sel ? VL_PINK : UI_TRACK);
    itemIcon(i, CX - 148, y + 29);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - 124, y + 10);
    printT(it.name);
    gfx->setTextColor(VL_GREY);
    setSize(1);
    setCur(CX - 124, y + 34);
    if (sel) printT(it.kind == IT_DECOR ? "Tap again to buy" : "Tap again to buy & give");
    else if (it.kind == IT_TREAT && town.treats[i]) {
      char s[32];
      snprintf(s, sizeof(s), "%u in your bag - tap to use", town.treats[i]);
      printT(s);
    } else printT(it.blurb);
    char p[12];
    if (owned) snprintf(p, sizeof(p), "Owned");
    else snprintf(p, sizeof(p), "%u", it.price);
    gfx->setTextColor(owned ? VL_GREEN : (town.coins >= it.price ? UI_INK : UI_BAR_BAD));
    setSize(2);
    int pw = textW(p, 2);
    setCur(CX + 160 - pw, y + 20);
    printT(p);
    if (!owned) drawCoin(CX + 148 - pw, y + 27, 6);
  }
  for (int i = 0; i < SHOP_PAGES; i++) {
    int dx = CX - (SHOP_PAGES - 1) * 6 + i * 12;
    if (i == shopPage) gfx->fillCircle(dx, 368, 4, UI_INK);
    else gfx->drawCircle(dx, 368, 3, UI_INK);
  }
  villageBack(392);
}

void shopTap(int16_t x, int16_t y) {
  if (y < 60 || y > 376) { villageUp(); return; }
  if (y < SHOP_Y0) return;
  int k = (y - SHOP_Y0) / SHOP_RH;
  int i = shopPage * SHOP_ROWS + k;
  if (k >= SHOP_ROWS || i >= SHOP_COUNT) return;
  const ShopItem &it = SHOP[i];
  if (it.kind == IT_TREAT && town.treats[i]) {  // del bolso: gratis
    if (town.useTreat(i, pet)) { sfxPlay(SFX_HEART); villageToast("Yum! Thank you!", 1600); }
    else sfxPlay(SFX_DENY);
    return;
  }
  if (it.kind == IT_DECOR && town.owns(i)) {
    sfxPlay(SFX_TAP);
    villageToast("Place it from Home", 1600);
    return;
  }
  if (shopSel != i) { shopSel = (int8_t)i; sfxPlay(SFX_TAP); return; }
  shopSel = -1;
  uint8_t r = town.buy(i, pet, col);
  static const char *const MSG[] = { "", "Not enough coins", "Already yours", "Nursery is full", "Not right now" };
  if (r) { sfxPlay(SFX_DENY); villageToast(MSG[r < 5 ? r : 4], 1800); return; }
  sfxPlay(SFX_MEDAL);
  if (it.kind == IT_DECOR) villageToast("It's in your room!", 2000);
  else if (it.kind == IT_EGG) villageToast("Egg sent to the Nursery", 2000);
  else villageToast("Yum! Thank you!", 1600);
}

// ---------- casa: poner y quitar adornos ----------
static uint8_t ownedDecorList(uint8_t *out) {
  uint8_t n = 0;
  for (uint8_t i = 0; i < SHOP_COUNT; i++)
    if (SHOP[i].kind == IT_DECOR && town.owns(i)) out[n++] = i;
  return n;
}

void renderHome() {
  villageHeader("Home");
  uint8_t list[SHOP_COUNT];
  uint8_t n = ownedDecorList(list);
  if (!n) {
    printCenteredFit("Your room is a bit bare.", 180, 360, UI_INK);
    printCenteredFit("Buy decorations in the Shop", 214, 380, VL_GREY);
    printCenteredFit("and they'll show up here.", 244, 380, VL_GREY);
    villageBack(392);
    return;
  }
  drawCenteredWrap("Tap to put out or away", 66, 300, 22, 1, VL_GREY);
  static const char *const SLOT[DS_COUNT] = { "left", "right", "wall", "floor" };
  for (int k = 0; k < SHOP_ROWS; k++) {
    int j = homePage * SHOP_ROWS + k;
    if (j >= n) break;
    uint8_t i = list[j];
    bool on = town.placed[SHOP[i].slot] == i;
    int y = SHOP_Y0 + k * SHOP_RH;
    gfx->fillRoundRect(CX - 176, y, 352, SHOP_RH - 8, 12, on ? 0xFF9B : UI_WHITE);
    gfx->drawRoundRect(CX - 176, y, 352, SHOP_RH - 8, 12, on ? VL_PINK : UI_TRACK);
    itemIcon(i, CX - 148, y + 29);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - 124, y + 10);
    printT(SHOP[i].name);
    gfx->setTextColor(VL_GREY);
    setSize(1);
    setCur(CX - 124, y + 34);
    char s[24];
    snprintf(s, sizeof(s), "%s spot", SLOT[SHOP[i].slot]);
    printT(s);
    gfx->setTextColor(on ? VL_PINK : VL_GREY);
    setSize(2);
    const char *st = on ? "Out" : "Away";
    setCur(CX + 160 - textW(st, 2), y + 20);
    printT(st);
  }
  uint8_t pages = (n + SHOP_ROWS - 1) / SHOP_ROWS;
  for (int i = 0; i < pages && pages > 1; i++) {
    int dx = CX - (pages - 1) * 6 + i * 12;
    if (i == homePage) gfx->fillCircle(dx, 368, 4, UI_INK);
    else gfx->drawCircle(dx, 368, 3, UI_INK);
  }
  villageBack(392);
}

void homeTap(int16_t x, int16_t y) {
  if (y < 60 || y > 376) { villageUp(); return; }
  if (y < SHOP_Y0) return;
  uint8_t list[SHOP_COUNT];
  uint8_t n = ownedDecorList(list);
  int k = (y - SHOP_Y0) / SHOP_RH;
  int j = homePage * SHOP_ROWS + k;
  if (k >= SHOP_ROWS || j >= n) return;
  town.place(list[j]);
  sfxPlay(SFX_TAP);
}

uint8_t homePages() {
  uint8_t list[SHOP_COUNT];
  uint8_t n = ownedDecorList(list);
  return n ? (n + SHOP_ROWS - 1) / SHOP_ROWS : 1;
}

// ---------- expediciones ----------
#define EXP_Y0 96
#define EXP_RH 56

void renderExplore() {
  villageHeader("Explore");
  uint32_t e = villageEpoch();
  if (town.exploring()) {
    const PetRecord &w = town.exp.who;
    const Place &p = PLACES[town.exp.place % PLACE_COUNT];
    const uint8_t *t = thumbs.get(w.species);
    if (t) drawThumb(t, CX - GAL_CELL, 92, 4, false);
    char l[64];
    snprintf(l, sizeof(l), "%s is at %s", recName(w), p.name);
    printCenteredFit(l, 268, 380, UI_INK);
    bool done = town.exploreDone(e);
    if (done) {
      gfx->fillRoundRect(CX - 120, 304, 240, 46, 14, VL_PINK);
      gfx->setTextColor(UI_WHITE);
      setSize(2);
      setCur(centerX("Welcome home!", 2), 319);
      printT("Welcome home!");
    } else {
      char left[24];
      fmtLeft(left, sizeof(left), town.exploreMinutesLeft(e));
      snprintf(l, sizeof(l), "Back in %s", left);
      printCenteredFit(l, 304, 360, VL_GREY);
    }
    villageBack(392);
    return;
  }
  drawCenteredWrap("Send a friend on a trip", 66, 300, 22, 1, VL_GREY);
  for (int k = 0; k < PLACE_COUNT; k++) {
    const Place &p = PLACES[k];
    int y = EXP_Y0 + k * EXP_RH;
    gfx->fillRoundRect(CX - 170, y, 340, EXP_RH - 8, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 170, y, 340, EXP_RH - 8, 12, VL_PINK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - 154, y + 15);
    printT(p.name);
    char d[16];
    fmtLeft(d, sizeof(d), p.minutes);
    gfx->setTextColor(VL_GREY);
    setCur(CX + 154 - textW(d, 2), y + 15);
    printT(d);
  }
  villageBack(392);
}

void exploreTap(int16_t x, int16_t y) {
  uint32_t e = villageEpoch();
  if (y < 60 || y > 376) { villageUp(); return; }
  if (town.exploring()) {
    if (!town.exploreDone(e) || y < 296 || y > 356) return;
    exWho = town.exp.who;
    if (!town.finishExplore(e, nyToday(), col, pet, exResult)) {
      sfxPlay(SFX_DENY);
      villageToast("Sanctuary is full", 2000);
      return;
    }
    galleryPmd.load((uint8_t)exWho.species, exWho.flags & PR_SHINY);
    exResultAt = millis();
    villageScr = VS_EXRESULT;
    sfxPlay(SFX_MEDAL);
    return;
  }
  if (y < EXP_Y0) return;
  int k = (y - EXP_Y0) / EXP_RH;
  if (k >= PLACE_COUNT) return;
  if (!col.sanctN) {
    sfxPlay(SFX_DENY);
    villageToast("No one in the Sanctuary yet", 2200);
    return;
  }
  explorePick = (int8_t)k;
  villageScr = VS_SANCT;
  sanctPage = 0;
  sfxPlay(SFX_TAP);
}

// toque en el Santuario en modo "elegir quien va"
void explorePickResident(uint8_t i) {
  uint8_t pl = (uint8_t)explorePick;
  explorePick = -1;
  if (town.startExplore(i, pl, villageEpoch(), col)) {
    sfxPlay(SFX_HEART);
    char m[48];
    snprintf(m, sizeof(m), "Off to %s!", PLACES[pl].name);
    villageToast(m, 2000);
  } else sfxPlay(SFX_DENY);
  villageScr = VS_EXPLORE;
}

void renderExResult() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(0xFFDB);
  drawFitTitle("Home from the trip!", 38, VL_PINK);
  uint32_t now = millis();
  if (galleryPmd.loaded) {
    uint8_t act = galleryPmd.has(PMD_POSE) && now - exResultAt < 2500 ? PMD_POSE : PMD_IDLE;
    drawPmdActM(galleryPmd, act, CX, 196, now - exResultAt, true, false, 3);
  }
  int y = 212;
  for (int i = 0; i < 3; i++) {
    int n = wrapText(exResult.story[i], CX - 168, y, 336, 2, 22, 0, 3, UI_INK, true);
    y += n * 22 + 6;
  }
  villageBack(400);
}

// ---------- el Prado: hasta 4 residentes paseando ----------
#define MEADOW_N 4
PmdMon meadowPmd[MEADOW_N];
struct MeadowMon {
  int8_t idx = -1;     // indice en col.sanct
  float x = 0;
  int16_t target = 0;
  uint32_t t0 = 0, until = 0, happyUntil = 0;
};
MeadowMon meadow[MEADOW_N];
uint8_t meadowStart = 0;

static void meadowLoad() {
  for (int k = 0; k < MEADOW_N; k++) {
    meadowPmd[k].unload();
    meadow[k] = MeadowMon();
    int i = meadowStart + k;
    if (i >= col.sanctN) continue;
    meadow[k].idx = (int8_t)i;
    meadow[k].x = CX - 150 + k * 100;
    meadow[k].target = (int16_t)meadow[k].x;
    meadow[k].t0 = millis();
    meadowPmd[k].load((uint8_t)col.sanct[i].species, col.sanct[i].flags & PR_SHINY);
  }
}

void meadowUnload() {
  for (int k = 0; k < MEADOW_N; k++) meadowPmd[k].unload();
}

void openMeadow() {
  galleryPmd.unload();  // memoria para los cuatro
  meadowStart = 0;
  villageScr = VS_MEADOW;
  meadowLoad();
}

void renderMeadow() {
  uint32_t now = millis();
  int h = sceneHour();
  drawScene(0, now, h < 6 || h >= 20);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX("The Meadow", 2), 52);
  printT("The Meadow");
  for (int k = 0; k < MEADOW_N; k++) {
    MeadowMon &m = meadow[k];
    if (m.idx < 0 || !meadowPmd[k].loaded) continue;
    // paseos sin rumbo, como en la pantalla principal
    if (now > m.until) {
      m.target = (int16_t)(70 + UI_DX + random(LCD_WIDTH - 140));
      m.until = now + 4000 + random(5000);
      m.t0 = now;
    }
    float dx = m.target - m.x;
    uint8_t act = PMD_IDLE;
    if (fabsf(dx) > 2 && now >= m.happyUntil) {
      m.x += dx > 0 ? 0.8f : -0.8f;
      act = dx > 0 ? PMD_WALKR : PMD_WALKL;
      if (!meadowPmd[k].has(act)) act = PMD_IDLE;
    }
    if (now < m.happyUntil) act = meadowPmd[k].has(PMD_POSE) ? PMD_POSE : PMD_HOP;
    if (!meadowPmd[k].has(act)) act = PMD_IDLE;
    int g = 300 + (k % 2) * 46;  // dos filas, para que no se tapen
    drawPmdActM(meadowPmd[k], act, (int)m.x, g, now - m.t0, true, false, 3);
    if (now < m.happyUntil) drawHeart((int)m.x, g - 130 - (int)((m.happyUntil - now) / 60), 7, VL_PINK);
  }
  if (col.sanctN > MEADOW_N) {
    char s[32];
    snprintf(s, sizeof(s), "swipe for more  %u/%u", meadowStart / MEADOW_N + 1,
             (col.sanctN + MEADOW_N - 1) / MEADOW_N);
    gfx->setTextColor(UI_WHITE);
    setSize(1);
    setCur(centerX(s, 1), 402);
    printT(s);
  }
}

void meadowTap(int16_t x, int16_t y) {
  if (y < 80 || y > 410) { meadowUnload(); villageScr = VS_SANCT; return; }
  int best = -1, bd = 70;
  for (int k = 0; k < MEADOW_N; k++) {
    if (meadow[k].idx < 0) continue;
    int g = 300 + (k % 2) * 46;
    int d = abs(x - (int)meadow[k].x) + abs(y - (g - 50)) / 2;
    if (d < bd) { bd = d; best = k; }
  }
  if (best < 0) return;
  meadow[best].happyUntil = millis() + 1500;
  meadow[best].t0 = millis();
  sfxPlay(SFX_HEART);
}

void meadowSwipe(int dir) {
  if (col.sanctN <= MEADOW_N) { meadowUnload(); villageScr = VS_SANCT; return; }
  int pages = (col.sanctN + MEADOW_N - 1) / MEADOW_N;
  int p = meadowStart / MEADOW_N - dir;
  if (p < 0) { meadowUnload(); villageScr = VS_SANCT; return; }
  if (p >= pages) p = 0;
  meadowStart = (uint8_t)(p * MEADOW_N);
  meadowLoad();
}

// ---------- Extras: tiempo, fondos, accesorios, huerto y concursos ----------
// Todo dibujado con primitivas: funciona con cualquier Pokemon sin arte nuevo.
// Va la ultima (orden alfabetico de las pestañas): usa helpers de village*.ino.

uint8_t gWeather = W_SUN;
bool gWeatherForced = false;  // XWX por serie (pruebas)
int16_t pmdHeadX = -1, pmdHeadY = 0, pmdHeadW = 0;  // cabeza del ultimo sprite dibujado

static uint32_t xtEpoch() { return villageEpoch(); }

// se llama desde companionTick(): tiempo, escaparate y huerto
void extrasTick(uint32_t today, const struct tm &t) {
  uint8_t w = weatherAt(today, (uint8_t)(t.tm_mon + 1), (uint8_t)t.tm_hour);
  if (!gWeatherForced) gWeather = w;
  town.refreshStock(today);
  uint8_t ripeBefore = 0, ripeAfter = 0;
  for (uint8_t i = 0; i < PLOTS; i++) ripeBefore += town.plotStage(i) == 4;
  if (town.gardenUpdate(xtEpoch(), gWeather)) {
    for (uint8_t i = 0; i < PLOTS; i++) ripeAfter += town.plotStage(i) == 4;
    if (ripeAfter > ripeBefore) villageToast("Berries are ready in the Garden!", 2600);
  }
}

uint8_t gardenReadyCount() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < PLOTS; i++) n += town.plotStage(i) == 4;
  return n;
}

// ---------- tiempo: particulas sobre el paisaje ----------
static void xtCloud(int x, int y, int r, uint16_t c) {
  gfx->fillCircle(x, y, r, c);
  gfx->fillCircle(x + r, y + r / 3, r * 4 / 5, c);
  gfx->fillCircle(x - r, y + r / 3, r * 3 / 4, c);
  gfx->fillRect(x - r - r * 3 / 4, y + r / 3, r * 2 + r * 3 / 2, r * 2 / 3, c);
}

static void xtSnow(uint32_t now, int n, int maxY) {
  for (int i = 0; i < n; i++) {
    int x = (int)((i * 97 + (now / 40) * ((i % 3) + 1) / 2 + (int)(sinf(now / 700.0f + i) * 10)) % LCD_WIDTH);
    int y = 40 + (int)((i * 53 + now / (30 + (i % 4) * 8)) % (maxY - 40));
    gfx->fillCircle(x, y, 2 + (i % 2), UI_WHITE);
  }
}

void drawWeatherFx(uint32_t now, bool night) {
  if (town.placed[DS_PAPER] != DECOR_NONE) {
    if (town.placed[DS_PAPER] == 24) xtSnow(now, 36, PET_GROUND);  // Snow Globe: siempre nieva
    return;
  }
  if (gWeather == W_SUN) return;
  uint16_t cc = gWeather == W_CLOUD ? (night ? 0x52AA : 0xEF7D) : (night ? 0x3186 : 0xBDF7);
  for (int k = 0; k < 3; k++) {
    int x = (int)((k * 170 + now / (90 + k * 30)) % (LCD_WIDTH + 160)) - 80;
    xtCloud(x, 78 + k * 26, 20 + (k % 2) * 6, cc);
  }
  if (gWeather == W_RAIN) {
    for (int i = 0; i < 42; i++) {
      int x = (int)((i * 61 + now / 9) % LCD_WIDTH);
      int y = 90 + (int)((i * 89 + now / 2) % (PET_GROUND - 90));
      gfx->drawLine(x, y, x - 3, y + 11, night ? 0x6B7F : 0x9E7F);
    }
  } else if (gWeather == W_SNOW) {
    xtSnow(now, 40, PET_GROUND);
  }
}

static void weatherIcon(uint8_t w, int x, int y) {
  switch (w) {
    case W_SUN:
      gfx->fillCircle(x, y, 9, 0xFE60);
      for (int k = 0; k < 8; k++) {
        float a = k * 0.785f;
        gfx->drawLine(x + (int)(cosf(a) * 12), y + (int)(sinf(a) * 12), x + (int)(cosf(a) * 16), y + (int)(sinf(a) * 16), 0xFE60);
      }
      break;
    case W_CLOUD: xtCloud(x, y, 8, 0xBDF7); break;
    case W_RAIN:
      xtCloud(x, y - 4, 8, 0x9CF3);
      for (int k = -1; k <= 1; k++) gfx->drawLine(x + k * 7, y + 6, x + k * 7 - 2, y + 13, 0x4C9F);
      break;
    default:
      xtCloud(x, y - 4, 8, 0xBDF7);
      for (int k = -1; k <= 1; k++) gfx->fillCircle(x + k * 7, y + 10, 2, 0x7DFF);
      break;
  }
}

// ---------- fondos (sustituyen el paisaje) ----------
static void bands(uint16_t top, uint16_t bot, int y0, int y1) {
  for (int y = y0; y < y1; y += 8) gfx->fillRect(0, y, LCD_WIDTH, 8, lerp565(top, bot, y - y0, y1 - y0));
}

// true si ha pintado un fondo (entonces no hace falta drawScene)
bool drawPaper(uint32_t now, bool night) {
  if (!town.open()) return false;
  uint8_t p = town.placed[DS_PAPER];
  if (p == DECOR_NONE) return false;
  int g = PET_GROUND - 40;
  switch (p) {
    case 21: {  // Cosy Room
      gfx->fillRect(0, 0, LCD_WIDTH, g, night ? 0x8A8C : 0xFED6);
      for (int x = 20; x < LCD_WIDTH; x += 36) gfx->fillRect(x, 0, 6, g, night ? 0x7A2A : 0xFE72);
      // ventana con el tiempo de fuera
      int wx = CX - 56, wy = 70;
      gfx->fillRect(wx - 6, wy - 6, 124, 100, 0x8A22);
      gfx->fillRect(wx, wy, 112, 88, night ? 0x10A6 : gWeather >= W_RAIN ? 0xA534 : 0x9EDF);
      if (gWeather == W_RAIN)
        for (int i = 0; i < 12; i++) {
          int x = wx + (int)((i * 29 + now / 12) % 112), y = wy + (int)((i * 41 + now / 3) % 80);
          gfx->drawLine(x, y, x - 2, y + 7, 0x6B7F);
        }
      else if (gWeather == W_SNOW)
        for (int i = 0; i < 12; i++)
          gfx->fillCircle(wx + (int)((i * 29 + now / 60) % 110), wy + (int)((i * 41 + now / 35) % 86), 2, UI_WHITE);
      else if (night) gfx->fillCircle(wx + 80, wy + 24, 10, 0xEF7D);
      else gfx->fillCircle(wx + 80, wy + 24, 12, 0xFF2C);
      gfx->fillRect(wx + 54, wy, 4, 88, 0x8A22);
      gfx->fillRect(wx, wy + 42, 112, 4, 0x8A22);
      gfx->fillRect(0, g - 10, LCD_WIDTH, 10, night ? 0x6A06 : 0xC3A6);  // zocalo
      gfx->fillRect(0, g, LCD_WIDTH, LCD_HEIGHT - g, night ? 0x6182 : 0xB3A4);
      for (int y = g + 14; y < LCD_HEIGHT; y += 16) gfx->drawFastHLine(0, y, LCD_WIDTH, night ? 0x5122 : 0x9AE3);
      break;
    }
    case 22: {  // Starry Night
      bands(0x0844, 0x3110, 0, g);
      for (int i = 0; i < 40; i++) {
        int x = (i * 113) % LCD_WIDTH, y = 20 + (i * 71) % (g - 40);
        bool tw = ((now / 300 + i) % 7) == 0;
        gfx->fillRect(x, y, tw ? 4 : 2, tw ? 4 : 2, tw ? 0xFFE0 : UI_WHITE);
      }
      gfx->fillCircle(CX + 110, 90, 26, 0xFFF6);
      gfx->fillCircle(CX + 122, 82, 24, lerp565(0x0844, 0x3110, 90, g));
      gfx->fillRect(0, g, LCD_WIDTH, LCD_HEIGHT - g, 0x2129);
      gfx->fillRoundRect(-40, g - 12, LCD_WIDTH + 80, 40, 20, 0x31AD);
      break;
    }
    case 23: {  // Candy Land
      bands(0xFDB8, 0xFF1D, 0, g);
      static const uint16_t HC[3] = { 0xF6DF, 0xCE7F, 0xAFF9 };
      for (int k = 0; k < 4; k++) gfx->fillCircle(k * 150 - 20, g + 30, 90, HC[k % 3]);
      gfx->fillRect(0, g, LCD_WIDTH, LCD_HEIGHT - g, 0xFE7D);
      for (int k = 0; k < 2; k++) {  // piruletas
        int x = k ? LCD_WIDTH - 70 : 70;
        gfx->fillRect(x - 2, g - 70, 5, 70, UI_WHITE);
        gfx->fillCircle(x, g - 82, 20, k ? 0x5DCD : 0xF2D2);
        gfx->drawCircle(x, g - 82, 13, UI_WHITE);
        gfx->drawCircle(x, g - 82, 6, UI_WHITE);
      }
      for (int i = 0; i < 14; i++) gfx->fillCircle((i * 67) % LCD_WIDTH, g + 20 + (i * 31) % 40, 3, (i % 2) ? 0xFFE0 : 0x7DFF);
      break;
    }
    case 24: {  // Snow Globe
      bands(night ? 0x1949 : 0xA67F, night ? 0x3A73 : 0xDF5F, 0, g);
      gfx->fillRect(0, g, LCD_WIDTH, LCD_HEIGHT - g, 0xF7BF);
      gfx->fillRoundRect(-40, g - 16, LCD_WIDTH + 80, 44, 22, UI_WHITE);
      for (int k = 0; k < 2; k++) {  // abetos nevados
        int x = k ? LCD_WIDTH - 64 : 64;
        gfx->fillTriangle(x - 34, g, x + 34, g, x, g - 90, 0x2C08);
        gfx->fillTriangle(x - 16, g - 54, x + 16, g - 54, x, g - 90, UI_WHITE);
      }
      gfx->drawCircle(CX, CX, CX - 4, 0xDF7F);  // el cristal de la bola
      break;
    }
    default: {  // Sunset Beach
      bands(0xC20B, 0xFD8C, 0, g - 40);
      gfx->fillCircle(CX, g - 40, 40, 0xFF0C);
      gfx->fillRect(0, g - 40, LCD_WIDTH, 40, 0x3B19);
      for (int i = 0; i < 4; i++) {
        int y = g - 34 + i * 9;
        gfx->fillRect((int)((i * 90 + now / 50) % LCD_WIDTH), y, 30, 2, 0xFD8C);
        gfx->fillRect((int)((i * 140 + 200 + now / 70) % LCD_WIDTH), y + 4, 22, 2, 0x9E7F);
      }
      gfx->fillRect(0, g, LCD_WIDTH, LCD_HEIGHT - g, 0xEED2);
      int px = LCD_WIDTH - 70;  // palmera
      for (int k = 0; k < 8; k++) gfx->fillCircle(px - k * 3, g - k * 14, 6, 0x8A22);
      for (int k = 0; k < 5; k++) {
        float a = -2.6f + k * 0.55f;
        gfx->fillTriangle(px - 21, g - 112, px - 21 + (int)(cosf(a) * 56), g - 112 + (int)(sinf(a) * 30),
                          px - 21 + (int)(cosf(a + 0.25f) * 50), g - 112 + (int)(sinf(a + 0.25f) * 26) + 8, 0x2D27);
      }
      break;
    }
  }
  return true;
}

// ---------- muebles nuevos ----------
void decorFurniture(uint8_t item, int x, int g, uint32_t now, bool night) {
  switch (item) {
    case 16:  // Armchair
      gfx->fillRoundRect(x - 36, g - 80, 72, 50, 14, 0xC2CB);
      gfx->fillRoundRect(x - 44, g - 48, 18, 44, 8, 0xA9E8);
      gfx->fillRoundRect(x + 26, g - 48, 18, 44, 8, 0xA9E8);
      gfx->fillRoundRect(x - 28, g - 40, 56, 26, 8, 0xD32C);
      gfx->fillRect(x - 36, g - 8, 6, 8, 0x6181);
      gfx->fillRect(x + 30, g - 8, 6, 8, 0x6181);
      break;
    case 17:  // Pet Bed
      gfx->fillEllipse(x, g - 14, 44, 16, 0x7B7F);
      gfx->fillEllipse(x, g - 18, 34, 9, 0xBE3F);
      drawHeart(x, g - 20, 5, 0xF2D2);
      break;
    case 18:  // Toy Chest
      gfx->fillRect(x - 32, g - 42, 64, 42, 0xA2E4);
      gfx->fillRoundRect(x - 34, g - 56, 68, 18, 8, 0xC3A6);
      gfx->fillRect(x - 34, g - 42, 68, 4, 0x6181);
      gfx->fillRect(x - 4, g - 46, 8, 10, 0xFE60);
      gfx->fillCircle(x - 18, g - 60, 7, 0xF8A6);  // pelota asomando
      break;
    case 19: {  // Fireplace
      gfx->fillRect(x - 44, g - 92, 88, 92, 0xB2A6);
      for (int r = 0; r < 6; r++)
        for (int c = 0; c < 4; c++) gfx->drawRect(x - 44 + c * 22 + (r % 2) * 11, g - 92 + r * 15, 22, 15, 0x8962);
      gfx->fillRect(x - 52, g - 100, 104, 10, 0x8A22);
      gfx->fillRoundRect(x - 26, g - 52, 52, 52, 10, 0x2104);
      int f = (now / 120) % 3;
      gfx->fillTriangle(x - 16, g - 4, x + 16, g - 4, x - 2 + f * 2, g - 38 - f * 3, 0xFC00);
      gfx->fillTriangle(x - 8, g - 4, x + 10, g - 4, x + 2 - f, g - 26, 0xFFE0);
      if (night) gfx->drawCircle(x, g - 20, 40, 0x7B20);
      break;
    }
    case 20: {  // Fish Tank
      gfx->fillRect(x - 30, g - 30, 60, 30, 0x6181);
      gfx->fillRect(x - 36, g - 84, 72, 54, 0x6E7F);
      gfx->drawRect(x - 36, g - 84, 72, 54, UI_INK);
      gfx->fillRect(x - 34, g - 40, 68, 8, 0xEED2);
      int fx = x - 20 + (int)((now / 40) % 40), fy = g - 62 + (int)(sinf(now / 400.0f) * 6);
      gfx->fillCircle(fx, fy, 6, 0xFC00);
      gfx->fillTriangle(fx - 6, fy, fx - 12, fy - 5, fx - 12, fy + 5, 0xFC00);
      gfx->fillCircle(x + 18, g - 70 - (int)((now / 60) % 12), 2, UI_WHITE);
      break;
    }
  }
}

// ---------- accesorios: se anclan a la cabeza de cualquier sprite ----------
void drawHat(uint8_t item, int x, int y, int w) {
  if (w < 30) w = 30;
  if (w > 62) w = 62;
  switch (item) {
    case 26:  // Santa Hat
      gfx->fillTriangle(x - w / 2, y + 2, x + w / 2, y + 2, x + w / 3, y - w * 4 / 5, 0xE8C4);
      gfx->fillRoundRect(x - w / 2 - 3, y - 2, w + 6, 10, 5, UI_WHITE);
      gfx->fillCircle(x + w / 3, y - w * 4 / 5, 6, UI_WHITE);
      break;
    case 27:  // Party Hat
      gfx->fillTriangle(x - w / 3, y + 4, x + w / 3, y + 4, x, y - w, 0x4C9F);
      gfx->drawLine(x - w / 4, y - 6, x + w / 4, y - 2, 0xFFE0);
      gfx->drawLine(x - w / 6, y - w / 2, x + w / 6, y - w / 2 + 3, 0xFFE0);
      gfx->fillCircle(x, y - w, 5, 0xF2D2);
      break;
    case 28: {  // Pink Bow
      int bx = x + w / 4, by = y + 2;
      gfx->fillTriangle(bx, by, bx - 16, by - 10, bx - 16, by + 10, 0xF2D2);
      gfx->fillTriangle(bx, by, bx + 16, by - 10, bx + 16, by + 10, 0xF2D2);
      gfx->fillCircle(bx, by, 5, 0xC10E);
      break;
    }
    case 29: {  // Flower Crown
      gfx->drawFastHLine(x - w / 2, y + 4, w, 0x3D8A);
      gfx->drawFastHLine(x - w / 2, y + 5, w, 0x3D8A);
      static const uint16_t FC[3] = { 0xFB2C, 0xFFE0, 0xDBDF };
      for (int k = 0; k < 5; k++) {
        int fx = x - w / 2 + 4 + k * (w - 8) / 4, fy = y + 2 - (k == 2 ? 3 : (k % 2) ? 1 : 0);
        for (int p = 0; p < 4; p++) gfx->fillCircle(fx + (p % 2 ? 3 : -3), fy + (p < 2 ? -3 : 3), 3, FC[k % 3]);
        gfx->fillCircle(fx, fy, 2, 0xFD20);
      }
      break;
    }
    case 30: {  // Gold Crown
      int hw = w / 3;
      gfx->fillRect(x - hw, y - 6, hw * 2, 12, 0xFE60);
      for (int k = 0; k < 3; k++) {
        int px = x - hw + k * hw;  // puntas: izquierda, centro, derecha
        gfx->fillTriangle(px - 5, y - 6, px + 5, y - 6, px, y - 20, 0xFE60);
        gfx->fillCircle(px, y - 20, 2, 0xFFE0);
      }
      gfx->fillCircle(x, y, 3, 0xE8C4);
      gfx->fillCircle(x - hw / 2 - 2, y, 2, 0x4C9F);
      gfx->fillCircle(x + hw / 2 + 2, y, 2, 0x4C9F);
      gfx->drawRect(x - hw, y - 6, hw * 2, 12, 0xB400);
      break;
    }
    case 31:  // Bobble Hat
      gfx->fillEllipse(x, y - w / 6, w / 2, w / 3, 0x4C98);
      gfx->fillRoundRect(x - w / 2 - 2, y - 2, w + 4, 10, 4, UI_WHITE);
      for (int k = -2; k <= 2; k++) gfx->drawFastVLine(x + k * w / 6, y - w / 3, w / 6, 0x3B33);
      gfx->fillCircle(x, y - w / 6 - w / 3, 7, 0xF2D2);
      break;
  }
}

// tras dibujar al compañero: su accesorio (si lleva)
void drawWornHat() {
  if (!town.open() || town.wear == DECOR_NONE || pmdHeadX < 0 || pet.isEgg()) return;
  drawHat(town.wear, pmdHeadX, pmdHeadY, pmdHeadW);
}

// ---------- huerto ----------
int8_t gardenSeed = -1;
#define GD_Y 150
#define GD_W 104
static const uint16_t BERRY_C[3] = { 0xF8A6, 0x4C9F, 0x5DCD };
static const char *const SEED_NAMES[SEED_KINDS] = { "Red", "Blue", "Green" };

static int plotX(uint8_t i) { return CX - 118 + i * 118; }

static void drawPlant(uint8_t stage, uint8_t kind, int x, int g, uint32_t now) {
  int sway = (int)(sinf(now / 600.0f + x) * 2);
  switch (stage) {
    case 1:
      gfx->fillEllipse(x, g - 4, 14, 6, 0x8A22);
      gfx->fillCircle(x, g - 8, 3, 0xC3A6);
      break;
    case 2:
      gfx->drawLine(x, g - 2, x + sway, g - 28, 0x3D8A);
      gfx->drawLine(x + 1, g - 2, x + 1 + sway, g - 28, 0x3D8A);
      gfx->fillEllipse(x - 9 + sway, g - 24, 9, 5, 0x4E2C);
      gfx->fillEllipse(x + 10 + sway, g - 30, 9, 5, 0x4E2C);
      break;
    default:
      gfx->fillRect(x - 1, g - 22, 3, 22, 0x3D8A);
      gfx->fillCircle(x + sway, g - 38, 22, 0x3D8A);
      gfx->fillCircle(x - 16 + sway, g - 26, 14, 0x4E2C);
      gfx->fillCircle(x + 16 + sway, g - 26, 14, 0x4E2C);
      for (int k = 0; k < 6; k++) {
        int bx = x + sway - 16 + (k % 3) * 16, by = g - 44 + (k / 3) * 16;
        if (stage == 3) {
          gfx->fillCircle(bx, by, 4, UI_WHITE);
          gfx->fillCircle(bx, by, 2, 0xFFE0);
        } else {
          gfx->fillCircle(bx, by, 6, BERRY_C[kind % 3]);
          gfx->fillCircle(bx - 2, by - 2, 2, UI_WHITE);
        }
      }
      if (stage == 4 && (now / 400) % 2) gfx->fillCircle(x + 26 + sway, g - 62, 3, 0xFFE0);  // brillo
      break;
  }
}

static void drawSeedPacket(int x, int y, uint8_t k, bool sel) {
  gfx->fillRoundRect(x - 26, y - 22, 52, 50, 8, sel ? 0xFF9B : UI_WHITE);
  gfx->drawRoundRect(x - 26, y - 22, 52, 50, 8, sel ? VL_PINK : UI_TRACK);
  gfx->fillRect(x - 18, y - 16, 36, 26, 0xEED2);
  gfx->fillCircle(x, y - 3, 8, BERRY_C[k]);
  gfx->fillCircle(x - 3, y - 6, 2, UI_WHITE);
  char s[6];
  snprintf(s, sizeof(s), "x%u", town.seeds[k]);
  gfx->setTextColor(town.seeds[k] ? UI_INK : UI_BAR_BAD);
  setSize(1);
  setCur(x - textW(s, 1) / 2, y + 15);
  printT(s);
}

void renderGarden() {
  uint32_t now = millis(), e = xtEpoch();
  villageHeader("Garden");
  char line[48];
  snprintf(line, sizeof(line), "%s%s", WEATHER_NAMES[gWeather],
           gWeather == W_RAIN || gWeather == W_SNOW ? " - plants are watered" : gWeather == W_SUN ? " - growing fast" : "");
  int lw = textW(line, 1);
  weatherIcon(gWeather, CX - lw / 2 - 18, 72);
  gfx->setTextColor(VL_GREY);
  setSize(1);
  setCur(CX - lw / 2, 68);
  printT(line);
  for (uint8_t i = 0; i < PLOTS; i++) {
    int x = plotX(i), g = GD_Y + 96;
    uint8_t st = town.plotStage(i);
    bool wet = town.watered(i, e);
    gfx->fillRoundRect(x - GD_W / 2, g - 8, GD_W, 26, 10, wet ? 0x6182 : 0x9AE3);
    for (int k = 0; k < 4; k++) gfx->fillCircle(x - 36 + k * 24, g + 4, 2, wet ? 0x4101 : 0x7203);
    if (st) drawPlant(st, town.plots[i].kind, x, g - 4, now);
    const char *lab;
    uint16_t lc = VL_GREY;
    char tmp[20];
    if (!st) lab = gardenSeed >= 0 ? "Tap to plant" : "Empty";
    else if (st == 4) { lab = "Pick me!"; lc = VL_PINK; }
    else if (!wet) { lab = "Thirsty!"; lc = 0x4C9F; }
    else {
      uint32_t left = (GROW_SECS - town.plots[i].grow + 1799) / 3600;
      snprintf(tmp, sizeof(tmp), "~%luh to go", (unsigned long)(left ? left : 1));
      lab = tmp;
    }
    gfx->setTextColor(lc);
    setSize(1);
    setCur(x - textW(lab, 1) / 2, g + 26);
    printT(lab);
    if (st && st < 4 && wet) {  // gotita
      gfx->fillCircle(x + 38, g - 60, 5, 0x4C9F);
      gfx->fillTriangle(x + 34, g - 62, x + 42, g - 62, x + 38, g - 71, 0x4C9F);
    }
  }
  for (uint8_t k = 0; k < SEED_KINDS; k++) drawSeedPacket(CX - 70 + k * 70, 316, k, gardenSeed == (int8_t)k);
  villageBack(392);
}

void gardenTap(int16_t x, int16_t y) {
  if (y > 376) { villageUp(); return; }
  uint32_t e = xtEpoch();
  if (y >= 290 && y <= 346) {  // semillas
    int k = (x - (CX - 70) + 35) / 70;
    if (k < 0 || k >= SEED_KINDS) return;
    if (!town.seeds[k]) { sfxPlay(SFX_DENY); villageToast("Buy seeds at the Market", 1800); return; }
    gardenSeed = gardenSeed == k ? -1 : (int8_t)k;
    sfxPlay(SFX_TAP);
    return;
  }
  if (y < GD_Y - 20 || y > GD_Y + 130) return;
  for (uint8_t i = 0; i < PLOTS; i++) {
    if (abs(x - plotX(i)) > GD_W / 2) continue;
    uint8_t st = town.plotStage(i);
    if (!st) {
      int8_t k = gardenSeed;
      if (k < 0) for (uint8_t s = 0; s < SEED_KINDS && k < 0; s++) if (town.seeds[s]) k = s;
      if (k < 0) { sfxPlay(SFX_DENY); villageToast("No seeds - try the Market", 1800); return; }
      if (town.plant(i, (uint8_t)k, e)) {
        sfxPlay(SFX_TAP);
        char m[40];
        snprintf(m, sizeof(m), "Planted a %s berry seed", SEED_NAMES[k]);
        villageToast(m, 1600);
        if (!town.seeds[k]) gardenSeed = -1;
      }
    } else if (st == 4) {
      bool golden;
      uint8_t k = town.plots[i].kind;
      uint8_t n = town.harvest(i, golden);
      char m[48];
      if (golden) snprintf(m, sizeof(m), "Golden harvest! %u berries + 20 coins", n);
      else snprintf(m, sizeof(m), "Picked %u %s!", n, FOOD_NAMES[k]);
      villageToast(m, 2400);
      sfxPlay(SFX_MEDAL);
      pet.gainBond(1);
    } else if (town.water(i, e)) {
      sfxPlay(SFX_HEART);
      villageToast("Watered!", 1200);
      coinsEarn(CO_CARE, 1);
    } else {
      sfxPlay(SFX_TAP);
      villageToast("Growing nicely...", 1200);
    }
    return;
  }
}

// ---------- concursos ----------
uint8_t ctState = 0;          // 0 portada, 1 actuacion, 2 resultados
uint8_t ctRound = 0, ctPerf = 0, ctPlace = 0;
uint16_t ctScore = 0;
uint16_t ctRivals[CONTEST_RIVALS];
int16_t ctRivalSp[CONTEST_RIVALS];
uint32_t ctT0 = 0, ctFxAt = 0;
const char *ctFx = "";
#define CT_PERIOD 2400

void openContest() {
  ctState = 0;
  contestRivals(tdToday(), ctRivals, ctRivalSp);
}

static int ctMarker(uint32_t now) {  // -150..150 ida y vuelta
  uint32_t t = (now - ctT0) % CT_PERIOD;
  int v = (int)(t * 600 / CT_PERIOD);
  return v < 300 ? v - 150 : 450 - v;
}

static void drawRibbon(int x, int y, uint16_t c) {
  gfx->fillTriangle(x - 8, y + 4, x - 14, y + 26, x - 2, y + 20, c);
  gfx->fillTriangle(x + 8, y + 4, x + 14, y + 26, x + 2, y + 20, c);
  gfx->fillCircle(x, y, 11, c);
  gfx->fillCircle(x, y, 6, UI_WHITE);
}

void renderContest() {
  uint32_t now = millis(), today = tdToday();
  uint8_t cat = contestCategory(today, town.open());
  villageHeader("Contest Hall");
  char s[48];
  if (ctState == 0) {
    snprintf(s, sizeof(s), "Today: %s contest", CONTEST_NAMES[cat]);
    printCenteredFit(s, 70, 340, VL_PINK);
    static const char *const HINT[CT_COUNT] = { "Happy, clean and well loved wins", "Tricks and friendship count",
                                                "Speed and energy count", "Strength and a full tummy count",
                                                "Decor, outfit and a clean coat count" };
    drawCenteredWrap(HINT[cat], 98, 320, 20, 1, VL_GREY);
    gfx->setTextColor(UI_INK);
    setSize(2);
    for (uint8_t k = 0; k < CONTEST_RIVALS; k++) {
      snprintf(s, sizeof(s), "vs %s", dexName(ctRivalSp[k]));
      setCur(centerX(s, 2), 132 + k * 28);
      printT(s);
    }
    for (uint8_t c = 0; c < CT_COUNT; c++) {  // lazos ganados
      int x = CX - 120 + c * 60;
      drawRibbon(x, 236, town.ribbons[c] ? VL_PINK : UI_TRACK);
      snprintf(s, sizeof(s), "%u", town.ribbons[c]);
      gfx->setTextColor(VL_GREY);
      setSize(1);
      setCur(x - textW(s, 1) / 2, 268);
      printT(s);
    }
    if (town.contestDone(today)) {
      printCenteredFit("Come back tomorrow!", 300, 300, VL_GREY);
      printCenteredFit("A new contest every day", 326, 300, VL_GREY);
    } else if (pet.isEgg() || pet.sleeping) {
      printCenteredFit(pet.isEgg() ? "Hatch your egg first" : "Shh... it's asleep", 312, 300, VL_GREY);
    } else {
      gfx->fillRoundRect(CX - 80, 296, 160, 46, 16, VL_PINK);
      gfx->setTextColor(UI_WHITE);
      setSize(2);
      setCur(centerX("Enter!", 2), 311);
      printT("Enter!");
    }
    villageBack(392);
    return;
  }
  // escenario
  gfx->fillRect(CX - 150, 250, 300, 14, 0x8A22);
  gfx->fillRect(CX - 150, 90, 12, 160, 0xC10E);
  gfx->fillRect(CX + 138, 90, 12, 160, 0xC10E);
  if (ctState == 1) {
    uint8_t act = now - ctFxAt < 900 && ctFx[0] == 'P' ? PMD_POSE : now - ctFxAt < 900 ? PMD_HOP : PMD_IDLE;
    if (!pmd.has(act)) act = PMD_IDLE;
    if (pmd.loaded) {
      pmdHeadX = -1;
      drawPmdActM(pmd, act, CX, 250, now - ctFxAt, true, false, 3);
      drawWornHat();
    }
    snprintf(s, sizeof(s), "Round %u of 3 - tap on the heart!", ctRound + 1);
    printCenteredFit(s, 74, 340, VL_GREY);
    gfx->fillRoundRect(CX - 160, 296, 320, 24, 12, UI_TRACK);
    gfx->fillRoundRect(CX - 30, 296, 60, 24, 12, 0x5DCD);
    drawHeart(CX, 306, 7, UI_WHITE);
    int mx = CX + ctMarker(now);
    gfx->fillTriangle(mx - 9, 286, mx + 9, 286, mx, 300, UI_INK);
    gfx->fillRect(mx - 2, 296, 4, 24, UI_INK);
    if (now - ctFxAt < 900) printCenteredFit(ctFx, 340, 300, VL_PINK);
    return;
  }
  // resultados
  uint16_t sc[4] = { ctScore, ctRivals[0], ctRivals[1], ctRivals[2] };
  uint8_t order[4] = { 0, 1, 2, 3 };
  for (int a = 0; a < 4; a++)
    for (int b = a + 1; b < 4; b++)
      if (sc[order[b]] > sc[order[a]] || (sc[order[b]] == sc[order[a]] && order[b] == 0)) {
        uint8_t t = order[a];
        order[a] = order[b];
        order[b] = t;
      }
  static const char *const PL[4] = { "1st", "2nd", "3rd", "4th" };
  for (int r = 0; r < 4; r++) {
    uint8_t who = order[r];
    int y = 92 + r * 40;
    bool me = who == 0;
    gfx->fillRoundRect(CX - 150, y, 300, 34, 10, me ? 0xFF9B : UI_WHITE);
    gfx->setTextColor(me ? VL_PINK : UI_INK);
    setSize(2);
    setCur(CX - 138, y + 9);
    printT(PL[r]);
    const char *nm = me ? petDisplayNameSafe() : dexName(ctRivalSp[who - 1]);
    setCur(CX - 86, y + 9);
    printT(nm);
    snprintf(s, sizeof(s), "%u", sc[who]);
    setCur(CX + 138 - textW(s, 2), y + 9);
    printT(s);
  }
  if (ctPlace == 0) drawRibbon(CX, 268, VL_PINK);
  snprintf(s, sizeof(s), ctPlace == 0 ? "Winner! +%u coins and a ribbon" : "+%u coins - well done!", CONTEST_PRIZE[ctPlace < 4 ? ctPlace : 3]);
  printCenteredFit(s, 306, 340, ctPlace == 0 ? VL_PINK : UI_INK);
  printCenteredFit("tap to finish", 340, 300, VL_GREY);
}

void contestTap(int16_t x, int16_t y) {
  uint32_t now = millis(), today = tdToday();
  if (ctState == 0) {
    if (y > 376) { villageUp(); return; }
    if (y >= 290 && y <= 346 && abs(x - CX) < 90 && !town.contestDone(today) && !pet.isEgg() && !pet.sleeping) {
      ctState = 1;
      ctRound = 0;
      ctPerf = 0;
      ctT0 = now;
      ctFxAt = 0;
      sfxPlay(SFX_TAP);
    }
    return;
  }
  if (ctState == 1) {
    if (now - ctFxAt < 500) return;  // un respiro entre rondas
    int d = abs(ctMarker(now));
    uint8_t pts = d < 18 ? 10 : d < 42 ? 6 : 2;
    ctPerf += pts;
    ctFx = pts == 10 ? "Perfect!" : pts == 6 ? "Great!" : "Nice try";
    ctFxAt = now;
    sfxPlay(pts >= 6 ? SFX_HEART : SFX_TAP);
    if (++ctRound >= 3) {
      uint8_t cat = contestCategory(today, town.open());
      ctScore = contestBase(pet, town, cat) + ctPerf;
      ctPlace = town.finishContest(today, cat, ctScore, ctRivals);
      if (ctPlace > 3) ctPlace = 3;
      ctState = 2;
      pet.applyBoost(0, 8, -6, 0);
      pet.gainBond(2);
      sfxPlay(ctPlace == 0 ? SFX_MEDAL : SFX_HEART);
      char m[48];
      snprintf(m, sizeof(m), "%s contest: place %u", CONTEST_NAMES[cat], ctPlace + 1);
      comp.remember(today, MEM_ADVENTURE, pet.speciesId, pet.uid, m);
    }
    return;
  }
  ctState = 0;
}

// el hub necesita refrescar mientras se actua (barra en movimiento)
bool contestAnimating() { return villageScr == VS_CONTEST && ctState == 1; }

// ---------- se fue con Nurse El: nota que espera a que la leas ----------
// La escapada ocurre sin nadie mirando (pantalla apagada), asi que la nota se
// queda en la pantalla principal hasta tocarla: nunca se pierde el aviso.
void drawAwayCard() {
  if (!pet.ranAwaySpecies) return;
  gfx->fillRoundRect(CX - 170, 96, 340, 236, 18, UI_WHITE);
  gfx->drawRoundRect(CX - 170, 96, 340, 236, 18, VL_PINK);
  gfx->drawRoundRect(CX - 169, 97, 338, 234, 17, VL_PINK);
  drawEnvelope(CX - 22, 108, 44, 28, VL_PINK);
  printCenteredFit("While you were away...", 152, 300, VL_PINK);
  char m[220];
  snprintf(m, sizeof(m),
           "%s felt so lonely and hungry that it went to stay with Nurse El. It's safe in the "
           "Sanctuary - you can visit it there. Here's a new egg to look after.",
           dexName(pet.ranAwaySpecies));
  drawCenteredWrap(m, 180, 300, 20, 1, UI_INK);
  gfx->fillRoundRect(CX - 70, 286, 140, 34, 14, VL_PINK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX("OK", 2), 296);
  printT("OK");
}

bool awayCardTap(int16_t x, int16_t y) {
  if (!pet.ranAwaySpecies) return false;
  if (y >= 280 && y <= 326 && abs(x - CX) < 80) {
    pet.clearRanAway();
    sfxPlay(SFX_TAP);
  }
  return true;  // la tarjeta tapa todo lo demas hasta cerrarla
}

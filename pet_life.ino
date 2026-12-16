// ---------- Mascota viva (estilo Nintendogs) ----------
// Caricias con el dedo (cada Pokemon tiene su sitio favorito), baño
// interactivo (enjabonar, aclarar, cepillar), comportamiento autonomo (siestas,
// llamar la atencion, acudir cuando la tocas, lucir trucos), juguetes con
// fisica y juguete favorito, entrenar trucos, enfermedad curable y
// cumpleaños. Contenido nuevo solo en ingles.
// Va despues de TamaPoke.ino (orden alfabetico: pet_life < village*).

extern bool marketOpen;
#define LF_PINK 0xF2D2
#define LF_GREY 0x8410

// ---------- reaccion: la vida manda sobre el planificador un momento ----------
uint8_t lfAct = PMD_IDLE;
uint32_t lfActAt = 0, lfActUntil = 0;
bool lfActLoop = false;

void lifeReact(uint8_t act, uint32_t ms, bool loop) {
  if (!pmd.has(act)) act = pmd.has(PMD_POSE) ? PMD_POSE : PMD_IDLE;
  lfAct = act;
  lfActAt = millis();
  lfActUntil = lfActAt + ms;
  lfActLoop = loop;
}

// ---------- efectos: corazones que suben, notas, "!" y "?" ----------
struct LfFx { int16_t x, y; uint32_t at; uint8_t kind; };  // 0 corazon, 1 estrella, 2 nota
LfFx lfFx[10];
void lifeFx(int x, int y, uint8_t kind) {
  uint32_t now = millis();
  int best = 0;
  for (int i = 0; i < 10; i++) {
    if (!lfFx[i].at || now - lfFx[i].at > 1400) { best = i; break; }
    if (lfFx[i].at < lfFx[best].at) best = i;
  }
  lfFx[best] = { (int16_t)x, (int16_t)y, now, kind };
}

static void lfStar(int x, int y, int r, uint16_t c) {
  gfx->fillRect(x - r, y - 1, 2 * r + 1, 3, c);
  gfx->fillRect(x - 1, y - r, 3, 2 * r + 1, c);
}

// ---------- tamaño del sprite en pantalla (zonas de caricia) ----------
static int lfSpriteH() {
  if (!pmd.loaded || !pmd.acts[PMD_IDLE].h) return 150;
  int h = pmd.acts[PMD_IDLE].h;
  int s = 170 / h;
  if (s < 2) s = 2;
  if (s > 5) s = 5;
  return h * s;
}
static int lfSpriteW() {
  if (!pmd.loaded || !pmd.acts[PMD_IDLE].w) return 120;
  int h = pmd.acts[PMD_IDLE].h, s = 170 / (h ? h : 1);
  if (s < 2) s = 2;
  if (s > 5) s = 5;
  return pmd.acts[PMD_IDLE].w * s * 2 / 3;  // el lienzo tiene margen: cuerpo ~2/3
}

enum : uint8_t { SPOT_HEAD = 0, SPOT_CHEEKS, SPOT_BELLY };
static const char *const SPOT_NAMES[3] = { "head scratches", "cheek rubs", "belly rubs" };

static int8_t lfSpotAt(int16_t x, int16_t y) {
  int h = lfSpriteH(), w = lfSpriteW();
  int top = PET_GROUND - h;
  if (abs(x - (int)beh.x) > w / 2 + 20 || y < top - 20 || y > PET_GROUND + 10) return -1;
  float r = (float)(y - top) / h;  // 0 arriba, 1 suelo
  if (r < 0.38f) return SPOT_HEAD;
  if (r < 0.66f && abs(x - (int)beh.x) > w / 5) return SPOT_CHEEKS;
  return SPOT_BELLY;
}

// ---------- estado de la vida en casa ----------
bool lfStroking = false;       // el dedo esta acariciando
int16_t lfLastX = 0, lfLastY = 0;
uint32_t lfTravel = 0;         // pixeles recorridos en este gesto
uint16_t lfStrokesRun = 0;     // pasadas seguidas (para quedarse dormido)
uint32_t lfLastStrokeAt = 0;
uint32_t lfDozeUntil = 0;      // dormitando tras muchas caricias / siesta
bool lfCapture = false;        // este gesto lo lleva la vida
int16_t lfX0 = 0, lfY0 = 0;    // donde empezo el gesto
uint8_t lfGestureStrokes = 0;  // pasadas en este gesto
uint8_t lfCaptureKind = 0;     // 1 caricia, 2 baño, 3 juguete, 4 jugar (barra)
uint32_t lfAttnUntil = 0;      // pide atencion ("!")
uint32_t lfNextAttnAt = 0;     // no vuelve a pedirla antes de esto
uint32_t lfLastTouchAt = 0;    // ultimo toque de ella en la pantalla principal
#define ATTN_MS 7000            // cuanto dura la llamada si no le haces caso
#define ATTN_GAP_MIN 12         // minutos entre llamadas (aburrido: la mitad)
#define ATTN_GAP_SPAN 12
#define ATTN_QUIET_AFTER_TOUCH 180000  // si acabas de jugar con el, no la pide
uint32_t lfCallAt = 0;         // acudir a un toque en el suelo
int16_t lfCallX = 0;
uint32_t lfPartyUntil = 0;     // cumpleaños: confeti

// ---------- juguetes ----------
enum : uint8_t { TOY_BALL = 0, TOY_PLUSH, TOY_DUCK, TOY_YARN, TOY_COUNT };
static const char *const TOY_NAMES[TOY_COUNT] = { "Ball", "Plushie", "Squeaky duck", "Yarn ball" };
bool lfPlay = false;           // modo jugar: juguete en el suelo + barra arriba
uint32_t lfPlayLastInput = 0;
uint8_t lfToy = TOY_BALL;
float lfTx = 0, lfTy = 0, lfVx = 0, lfVy = 0;  // lfTy = altura sobre el suelo
bool lfToyHeld = false;
int16_t lfHoldX0 = 0, lfHoldY0 = 0;
uint32_t lfHoldAt = 0;
uint32_t lfCatchAt = 0;
uint8_t lfTrickBar = 0;        // 0 juguetes, 1 trucos

static bool toyOwned(uint8_t t) { return (town.toys >> t) & 1; }

static void drawToy(uint8_t t, int x, int y, int r) {
  switch (t) {
    case TOY_BALL:
      gfx->fillCircle(x, y, r, 0xF8A6);
      gfx->fillRect(x - r, y - 1, 2 * r + 1, 3, UI_WHITE);
      gfx->drawCircle(x, y, r, UI_INK);
      break;
    case TOY_PLUSH:
      gfx->fillCircle(x - r * 2 / 3, y - r * 2 / 3, r / 3, 0xC3A6);
      gfx->fillCircle(x + r * 2 / 3, y - r * 2 / 3, r / 3, 0xC3A6);
      gfx->fillCircle(x, y, r * 4 / 5, 0xC3A6);
      gfx->fillCircle(x - r / 4, y - r / 5, 2, UI_INK);
      gfx->fillCircle(x + r / 4, y - r / 5, 2, UI_INK);
      gfx->fillCircle(x, y + r / 4, r / 5, 0xFE59);
      break;
    case TOY_DUCK:
      gfx->fillCircle(x, y + 2, r * 4 / 5, 0xFEA0);
      gfx->fillCircle(x + r / 2, y - r / 2, r / 2, 0xFEA0);
      gfx->fillTriangle(x + r, y - r / 2, x + r + 7, y - r / 2 + 3, x + r, y - r / 2 + 6, 0xFC00);
      gfx->fillCircle(x + r / 2 + 2, y - r / 2 - 2, 2, UI_INK);
      break;
    default:
      gfx->fillCircle(x, y, r, 0xF2D2);
      gfx->drawCircle(x, y, r - 4, 0xC10E);
      gfx->drawLine(x - r, y, x + r, y - 4, 0xC10E);
      gfx->drawLine(x - r + 3, y + 6, x + r - 2, y + 2, 0xC10E);
      break;
  }
}

// ---------- trucos ----------
enum : uint8_t { TRICK_SIT = 0, TRICK_WAVE, TRICK_HOP, TRICK_SPIN, TRICK_LIE, TRICK_COUNT };
static const char *const TRICK_NAMES[TRICK_COUNT] = { "Sit", "Wave", "Hop", "Spin", "Lie down" };
// nivel de amistad que hace falta para empezar a enseñarlo
static const uint8_t TRICK_LV[TRICK_COUNT] = { 0, 1, 2, 3, 4 };
#define TRICK_XP 5   // aciertos para aprenderlo
uint32_t lfSpinUntil = 0;

static uint8_t trickAct(uint8_t t) {
  switch (t) {
    case TRICK_SIT: return pmd.has(PMD_SIT) ? PMD_SIT : PMD_NOD;
    case TRICK_WAVE: return PMD_POSE;
    case TRICK_HOP: return pmd.has(PMD_HOP) ? PMD_HOP : PMD_POSE;
    case TRICK_LIE: return PMD_SLEEP;
    default: return PMD_IDLE;  // el giro se dibuja alternando izquierda/derecha
  }
}

void lifePerformTrick(uint8_t t) {
  if (t == TRICK_SPIN) {
    lfSpinUntil = millis() + 1400;
    lifeReact(PMD_IDLE, 1400, true);
    return;
  }
  uint8_t a = trickAct(t);
  uint32_t ms = pmd.has(a) ? pmdActTotalMs(pmd.acts[a]) : 1200;
  if (t == TRICK_LIE || ms < 900) ms = 1600;
  lifeReact(a, ms, t == TRICK_LIE);
}

// enseñar: acierta mas cuanto mas practicado; al quinto acierto, aprendido
static void teachTrick(uint8_t t) {
  if (pet.friendLv < TRICK_LV[t]) {
    char m[48];
    snprintf(m, sizeof(m), "Needs a closer friendship first");
    villageToast(m, 1800);
    sfxPlay(SFX_DENY);
    return;
  }
  bool learned = (pet.tricks >> t) & 1;
  uint8_t xp = pet.trickXp[t];
  int chance = learned ? 95 : 30 + xp * 14;
  if (pet.energy < 20) chance -= 20;
  if ((int)random(100) < chance) {
    lifePerformTrick(t);
    lifeFx((int)beh.x, PET_GROUND - lfSpriteH() - 10, 1);
    pet.applyBoost(-1, 2, -2, 0);
    if (!learned && ++pet.trickXp[t] >= TRICK_XP) {
      pet.tricks |= 1 << t;
      char m[48];
      snprintf(m, sizeof(m), "%s learned %s!", petDisplayNameSafe(), TRICK_NAMES[t]);
      villageToast(m, 2600);
      uint32_t e = villageEpoch();
      comp.remember(e ? clockLocalDay(e) : 0, MEM_OTHER, pet.speciesId, pet.uid, m);
      sfxPlay(SFX_MEDAL);
    } else {
      sfxPlay(SFX_HEART);
      pet.gainBond(learned ? 0 : 1);
    }
  } else {
    lifeReact(PMD_NOD, 1000, false);  // ladea la cabeza: "¿eh?"
    lifeFx((int)beh.x + 30, PET_GROUND - lfSpriteH(), 3);
    sfxPlay(SFX_TAP);
  }
}

// ---------- barra superior del modo jugar ----------
#define LB_Y 74
#define LB_H 54

static void drawPlayBar() {
  gfx->fillRoundRect(CX - 190, LB_Y, 380, LB_H, 16, UI_WHITE);
  gfx->drawRoundRect(CX - 190, LB_Y, 380, LB_H, 16, LF_PINK);
  if (lfTrickBar == 0) {
    for (uint8_t t = 0; t < TOY_COUNT; t++) {
      int x = CX - 150 + t * 64;
      if (!toyOwned(t)) {
        gfx->drawCircle(x, LB_Y + LB_H / 2, 14, UI_TRACK);
        continue;
      }
      if (t == lfToy) gfx->fillCircle(x, LB_Y + LB_H / 2, 22, 0xFF9B);
      drawToy(t, x, LB_Y + LB_H / 2, 14);
    }
    gfx->fillRoundRect(CX + 104, LB_Y + 9, 76, 36, 12, LF_PINK);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(CX + 142 - textW("Tricks", 2) / 2, LB_Y + 20);
    printT("Tricks");
  } else {
    for (uint8_t t = 0; t < TRICK_COUNT; t++) {
      int x = CX - 168 + t * 66;
      bool can = pet.friendLv >= TRICK_LV[t], learned = (pet.tricks >> t) & 1;
      gfx->fillRoundRect(x, LB_Y + 7, 60, 40, 10, learned ? 0x5DCD : can ? 0xFF9B : UI_TRACK);
      gfx->setTextColor(can ? UI_INK : LF_GREY);
      const char *n = TRICK_NAMES[t];
      uint8_t sz = textW(n, 2) > 56 ? 1 : 2;
      setSize(sz);
      setCur(x + 30 - textW(n, sz) / 2, LB_Y + (sz == 2 ? 19 : 23));
      printT(n);
      if (!learned && can)  // progreso del aprendizaje
        for (int k = 0; k < TRICK_XP; k++)
          gfx->fillCircle(x + 14 + k * 8, LB_Y + 41, 2, k < pet.trickXp[t] ? LF_PINK : UI_TRACK);
    }
    gfx->fillRoundRect(CX + 162, LB_Y + 9, 22, 36, 8, LF_PINK);
    gfx->setTextColor(UI_WHITE);
    setSize(2);
    setCur(CX + 168, LB_Y + 20);
    printT("<");
  }
  gfx->setTextColor(LF_GREY);
  setSize(1);
  const char *h = lfTrickBar ? "tap a trick to practise" : "flick the toy!  tap the top to stop";
  setCur(centerX(h, 1), LB_Y + LB_H + 6);
  printT(h);
}

static bool playBarTap(int16_t x, int16_t y) {
  if (y < LB_Y - 6) { lfPlay = false; return true; }  // arriba: dejar de jugar
  if (y > LB_Y + LB_H + 4) return false;
  lfPlayLastInput = millis();
  if (lfTrickBar == 0) {
    if (x > CX + 100) { lfTrickBar = 1; sfxPlay(SFX_TAP); return true; }
    int t = (x - (CX - 150) + 32) / 64;
    if (t >= 0 && t < TOY_COUNT && toyOwned(t)) {
      lfToy = (uint8_t)t;
      lfTx = beh.x + (beh.x < CX ? 90 : -90);
      lfTy = 80;
      lfVx = 0;
      lfVy = 0;
      sfxPlay(SFX_TAP);
    }
    return true;
  }
  if (x > CX + 158) { lfTrickBar = 0; sfxPlay(SFX_TAP); return true; }
  int t = (x - (CX - 168)) / 66;
  if (t >= 0 && t < TRICK_COUNT) teachTrick((uint8_t)t);
  return true;
}

void lifeStartPlay() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
  lfPlay = true;
  lfTrickBar = 0;
  lfPlayLastInput = millis();
  if (!toyOwned(lfToy)) lfToy = TOY_BALL;
  lfTx = beh.x + (beh.x < CX ? 100 : -100);
  lfTy = 60;
  lfVx = 0;
  lfVy = 0;
}

// fisica del juguete y el bicho persiguiendolo
static void toyPhysics(uint32_t now) {
  static uint32_t last = 0;
  float dt = last ? (now - last) / 1000.0f : 0.05f;
  if (dt > 0.1f) dt = 0.1f;
  last = now;
  if (lfToyHeld) return;
  lfVy -= 900 * dt;
  lfTy += lfVy * dt;
  lfTx += lfVx * dt;
  if (lfTy <= 0) {
    lfTy = 0;
    if (lfVy < -120) {
      lfVy = -lfVy * 0.45f;
      if (lfToy == TOY_DUCK) sfxPlay(SFX_TAP);  // ¡cuac!
    } else lfVy = 0;
    lfVx *= 0.96f;  // rozamiento en el suelo
    if (fabsf(lfVx) < 4) lfVx = 0;
  }
  float lo = 70 + UI_DX, hi = LCD_WIDTH - 70 + UI_DX;
  if (lfTx < lo) { lfTx = lo; lfVx = -lfVx * 0.6f; }
  if (lfTx > hi) { lfTx = hi; lfVx = -lfVx * 0.6f; }
}

// ---------- baño interactivo ----------
#define BATH_MAX 36
struct { int16_t x, y; uint8_t r; } lfSoap[BATH_MAX];
uint8_t lfSoapN = 0;
uint8_t lfBathStage = 0;      // 0 nada, 1 enjabonar, 2 aclarar, 3 cepillar, 4 listo
uint16_t lfBathWork = 0;      // progreso de la fase
uint32_t lfBathDoneAt = 0;
bool lfBrushOnly = false;      // el cepillo usa solo la fase 3 del baño
#define SOAP_GOAL 26
#define BRUSH_GOAL 40          // pixeles cepillados / 10

bool lifeBathing() { return lfBathStage != 0; }

void lifeStartBath() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony || lfBathStage) return;
  lfBathStage = 1;
  lfBrushOnly = false;
  lfSoapN = 0;
  lfBathWork = 0;
  lfPlay = false;
  beh.mode = 0;
  beh.until = millis() + 600000;  // quieto en la bañera
}

static void bathRub(int16_t x, int16_t y, int16_t px, int16_t py) {
  int8_t spot = lfSpotAt(x, y);
  if (spot < 0) return;
  int d = abs(x - px) + abs(y - py);
  if (lfBathStage == 1) {  // enjabonar: espuma donde pasa el dedo
    if (d < 14 || lfSoapN >= BATH_MAX) return;
    lfSoap[lfSoapN++] = { x, y, (uint8_t)(9 + random(10)) };
    if (lfSoapN >= SOAP_GOAL) { lfBathStage = 2; sfxPlay(SFX_TAP); }
  } else if (lfBathStage == 2) {  // aclarar: el agua se lleva la espuma que tocas
    for (uint8_t i = 0; i < lfSoapN;) {
      if (abs(lfSoap[i].x - x) < 34 && abs(lfSoap[i].y - y) < 34) {
        lfSoap[i] = lfSoap[--lfSoapN];
        continue;
      }
      i++;
    }
    if (lfSoapN <= 2) { lfSoapN = 0; lfBathStage = 3; lfBathWork = 0; sfxPlay(SFX_TAP); }
  } else if (lfBathStage == 3) {  // cepillar: brillitos
    lfBathWork += d / 10;
    if (random(4) == 0) lifeFx(x, y, 1);
    if (lfBathWork >= BRUSH_GOAL) {
      lfBathStage = 4;
      lfBathDoneAt = millis();
      if (lfBrushOnly) pet.brushCoat();
      else pet.clean();
      coinsEarn(CO_CARE, 2);
      companionEnergy(EN_CARE, 3);
      pet.gainBond(1);
      lifeReact(PMD_POSE, 1800, false);
      sfxPlay(SFX_HEART);
    }
  }
}

static void drawBathFx(uint32_t now) {
  static const char *const TXT[5] = { "", "Rub to lather up!", "Rub to rinse!", "Brush the fur!", "Squeaky clean!" };
  const char *done = lfBrushOnly ? "So fluffy!" : TXT[4];
  if (lfBathStage == 4 && now - lfBathDoneAt > 1800) {
    lfBathStage = 0;
    beh.until = now;
    return;
  }
  // bañera: agua a los pies
  gfx->fillRoundRect((int)beh.x - 110, PET_GROUND - 14, 220, 22, 10, 0x9F3F);
  gfx->drawRoundRect((int)beh.x - 110, PET_GROUND - 14, 220, 22, 10, 0x4E3F);
  float t = now / 240.0f;
  for (uint8_t i = 0; i < lfSoapN; i++) {
    int bx = lfSoap[i].x + (int)(sinf(t + i) * 3), by = lfSoap[i].y;
    gfx->fillCircle(bx, by, lfSoap[i].r, UI_WHITE);
    gfx->drawCircle(bx, by, lfSoap[i].r, 0x7E3D);
    gfx->fillCircle(bx - lfSoap[i].r / 3, by - lfSoap[i].r / 3, lfSoap[i].r / 4, 0xDFFF);
  }
  if (lfBathStage == 2)  // gotas cayendo
    for (int k = 0; k < 6; k++) {
      int dx = (int)beh.x - 80 + k * 32, dy = PET_GROUND - 200 + (int)((now / 3 + k * 70) % 190);
      gfx->fillCircle(dx, dy, 3, 0x4E3F);
    }
  gfx->fillRoundRect(CX - 130, 70, 260, 34, 12, UI_WHITE);
  gfx->setTextColor(lfBathStage == 4 ? 0x5DCD : LF_PINK);
  setSize(2);
  const char *tx = lfBathStage == 4 ? done : TXT[lfBathStage];
  setCur(centerX(tx, 2), 80);
  printT(tx);
}

// ---------- tactil: lo llama handleTouch ----------
static bool lfMainIdle() {
  return !galleryOpen && !villageOpen && !todayOpen && !walkOpen && !marketOpen && !cardOpen && !kbOpen && !clockOpen && !memOpen &&
         !battleOpen && !gameOpen && !sackOpen && !playMenuUntil && !feedMenuUntil && !confirmUntil &&
         !choiceUntil && !pet.ceremony && !pet.isEgg() && !pet.evolving() && !pet.awaitingStarter();
}

// empieza un toque: true si la vida se queda con el gesto
bool lifeTouchStart(int16_t x, int16_t y) {
  lfCapture = false;
  lfCaptureKind = 0;
  lfTravel = 0;
  lfLastX = x;
  lfLastY = y;
  lfX0 = x;
  lfY0 = y;
  lfGestureStrokes = 0;
  lfLastTouchAt = millis();
  if (!lfMainIdle()) return false;
  if (lfBathStage) {
    lfCapture = true;
    lfCaptureKind = 2;
    if (y < 64) { lfBathStage = 0; lfSoapN = 0; beh.until = millis(); }  // salir del baño
    return true;
  }
  if (lfPlay) {
    lfPlayLastInput = millis();
    // agarrar el juguete
    int ty = PET_GROUND - 14 - (int)lfTy;
    if (abs(x - (int)lfTx) < 40 && abs(y - ty) < 40) {
      lfToyHeld = true;
      lfHoldX0 = x;
      lfHoldY0 = y;
      lfHoldAt = millis();
      lfCapture = true;
      lfCaptureKind = 3;
      return true;
    }
    if (y < LB_Y + LB_H + 10) {
      lfCapture = true;
      lfCaptureKind = 4;
      playBarTap(x, y);
      return true;
    }
  }
  if (!pet.sleeping && lfSpotAt(x, y) >= 0) {  // candidata a caricia (aun puede ser un toque)
    lfCapture = true;
    lfCaptureKind = 1;
  }
  return lfCapture;
}

void lifeTouchMove(int16_t x, int16_t y) {
  if (!lfCapture) return;
  int d = abs(x - lfLastX) + abs(y - lfLastY);
  if (lfCaptureKind == 2) {
    bathRub(x, y, lfLastX, lfLastY);
  } else if (lfCaptureKind == 3) {
    lfTx = x;
    lfTy = PET_GROUND - 14 - y;
    if (lfTy < 0) lfTy = 0;
  } else if (lfCaptureKind == 1) {
    lfTravel += d;
    if (lfTravel > 26) lfStroking = true;
    if (lfStroking && lfTravel >= 70) {  // una pasada completa
      lfTravel = 0;
      int8_t spot = lfSpotAt(x, y);
      if (spot >= 0) {
        bool fav = spot == (int8_t)(pet.favSpot % 3);
        uint32_t now = millis();
        if (now - lfLastStrokeAt > 4000) lfStrokesRun = 0;
        lfLastStrokeAt = now;
        lfStrokesRun++;
        lfGestureStrokes++;
        pet.strokePet(fav);
        lifeFx(x, y - 20, 0);
        if (fav) lifeFx(x + 16, y - 40, 0);
        if (fav && !(pet.found & 1) && lfStrokesRun >= 3) {
          pet.found |= 1;
          char m[56];
          snprintf(m, sizeof(m), "%s loves %s!", petDisplayNameSafe(), SPOT_NAMES[pet.favSpot % 3]);
          villageToast(m, 2600);
          uint32_t e = villageEpoch();
          comp.remember(e ? clockLocalDay(e) : 0, MEM_OTHER, pet.speciesId, pet.uid, m);
        }
        if (lfDozeUntil < now) {
          bool sleepy = pet.energy < 45 || gNight;
          if (sleepy && lfStrokesRun >= 10) {  // se queda frito de tanto mimo
            lfDozeUntil = now + 25000;
            lifeReact(PMD_SLEEP, 25000, true);
          } else if (fav && spot == SPOT_BELLY && pmd.has(PMD_SIT)) {
            lifeReact(PMD_SIT, 1100, false);  // se tumba para que le rasques la tripa
          } else if (fav) {
            lifeReact(PMD_POSE, 900, false);
          } else if (lfStrokesRun % 3 == 0) {
            lifeReact(PMD_NOD, 700, false);
          }
        }
        if (lfStrokesRun % 4 == 0) sfxPlay(SFX_HEART);
      }
    }
  }
  lfLastX = x;
  lfLastY = y;
}

// suelta: true si la vida consumio el gesto (no hay toque ni deslizamiento)
bool lifeTouchEnd(int16_t x, int16_t y, uint32_t dt) {
  if (!lfCapture) return false;
  lfCapture = false;
  if (lfCaptureKind == 3) {  // lanzar el juguete
    lfToyHeld = false;
    uint32_t hold = millis() - lfHoldAt;
    if (hold < 30) hold = 30;
    lfVx = (x - lfHoldX0) * 1000.0f / hold * 0.8f;
    lfVy = (lfHoldY0 - y) * 1000.0f / hold * 0.8f;
    if (lfVx > 700) lfVx = 700;
    if (lfVx < -700) lfVx = -700;
    if (lfVy > 650) lfVy = 650;
    return true;
  }
  if (lfCaptureKind == 1) {
    bool stroked = lfStroking;
    lfStroking = false;
    // un deslizamiento rapido en una direccion (abrir el pueblo) no es caricia
    if (lfGestureStrokes <= 1 && dt < 700 && (abs(x - lfX0) > 80 || abs(y - lfY0) > 80)) return false;
    return stroked;  // un toque sin mover sigue siendo una caricia normal
  }
  return true;  // baño o barra de jugar
}

bool lifeStrokingNow() { return lfStroking; }
bool lifeTapOnPet(int16_t x, int16_t y) { return lfSpotAt(x, y) >= 0; }

// tocar el suelo: viene hacia ti
bool lifeFloorTap(int16_t x, int16_t y) {
  if (!lfMainIdle() || pet.sleeping || lfBathStage || lfPlay) return false;
  if (y < 190 || y > 312) return false;
  lfCallAt = millis();
  lfCallX = x < 120 + UI_DX ? 120 + UI_DX : x > LCD_WIDTH - 120 + UI_DX ? LCD_WIDTH - 120 + UI_DX : x;
  lfDozeUntil = 0;
  return true;
}

// ---------- planificador: lo consulta drawPetPMD antes que su capricho ----------
// Devuelve true si la vida decide la accion de este frame.
bool lifeDrive(uint32_t now, uint8_t &act, uint32_t &t, bool &loop) {
  // giro (truco): izquierda y derecha alternando
  if (now < lfSpinUntil) {
    uint32_t k = (lfSpinUntil - now) / 175;
    act = (k % 2) ? PMD_WALKL : PMD_WALKR;
    if (!pmd.has(act)) act = PMD_IDLE;
    t = now - lfActAt;
    loop = true;
    return true;
  }
  if (now < lfActUntil) {
    act = lfAct;
    t = now - lfActAt;
    loop = lfActLoop;
    return true;
  }
  if (lfBathStage) {  // quieto durante el baño
    act = PMD_IDLE;
    t = now;
    loop = true;
    return true;
  }
  // acudir a un toque en el suelo
  if (lfCallAt && now - lfCallAt < 8000) {
    float d = lfCallX - beh.x;
    if (fabsf(d) > 6) {
      beh.x += d > 0 ? 3.5f : -3.5f;
      act = d > 0 ? PMD_WALKR : PMD_WALKL;
      t = now;
      loop = true;
      return true;
    }
    lfCallAt = 0;
    lifeReact(PMD_NOD, 1000, false);
    lifeFx((int)beh.x, PET_GROUND - lfSpriteH() - 10, 0);
    act = PMD_NOD;
    t = 0;
    loop = false;
    return true;
  }
  // jugando: perseguir el juguete
  if (lfPlay && !lfToyHeld) {
    float d = lfTx - beh.x;
    bool fav = lfToy == pet.favToy % TOY_COUNT;
    if (fabsf(d) > 34 || lfTy > 40) {
      float sp = (fav ? 5.0f : 3.5f);
      if (fabsf(d) > 34) beh.x += d > 0 ? sp : -sp;
      act = d > 0 ? PMD_WALKR : PMD_WALKL;
      if (fabsf(d) <= 34) act = PMD_IDLE;
      t = now;
      loop = true;
      return true;
    }
    if (now - lfCatchAt > 1500 && fabsf(lfVx) < 60) {  // lo alcanza: juega y lo empuja
      lfCatchAt = now;
      lfVx = (random(2) ? 1 : -1) * (160 + random(180));
      lfVy = 160 + random(160);
      pet.applyBoost(-1, fav ? 3 : 2, -2, -1);  // jugar da hambre y ensucia
      if (fav) pet.gainBond(1);
      lifeFx((int)beh.x, PET_GROUND - lfSpriteH(), fav ? 0 : 2);
      if (fav && !(pet.found & 2)) {
        pet.found |= 2;
        char m[56];
        snprintf(m, sizeof(m), "The %s is %s's favourite!", TOY_NAMES[lfToy], petDisplayNameSafe());
        villageToast(m, 2600);
      }
#ifdef DEX_CUSTOM_FIRST
      bool custom = pet.speciesId >= DEX_CUSTOM_FIRST;  // Bumpy trae un salto hecho a medida
#else
      bool custom = false;
#endif
      lifeReact(pmd.has(PMD_HOP) && custom ? PMD_HOP : PMD_ATTACK, 700, false);
      act = lfAct;
      t = 0;
      loop = false;
      return true;
    }
  }
  // siesta o dormitando
  if (now < lfDozeUntil) {
    act = PMD_SLEEP;
    t = now;
    loop = true;
    return true;
  }
  // pidiendo atencion: en el centro, asintiendo, con "!"
  if (now < lfAttnUntil) {
    float d = CX - beh.x;
    if (fabsf(d) > 6) {
      beh.x += d > 0 ? 3.0f : -3.0f;
      act = d > 0 ? PMD_WALKR : PMD_WALKL;
    } else act = PMD_NOD;
    t = now;
    loop = true;
    return true;
  }
  return false;
}

// capricho propio de la vida (antes del aleatorio de behNext)
bool lifeBehNext(uint32_t now) {
  if (lfPlay || lfBathStage || pet.sleeping) return false;
  int r = random(100);
  // siesta cuando esta cansada (de dia; de noche ya duerme con la luz)
  if (pet.energy < 35 && r < 25) {
    lfDozeUntil = now + 15000 + random(15000);
    return true;
  }
  // pedir atencion de vez en cuando: como mucho cada 12-24 min (6-12 si esta
  // aburrida), y nunca justo despues de que ella haya estado jugando con el
  if (!lfNextAttnAt) lfNextAttnAt = now + 5 * 60000UL;  // no nada mas encender
  if (now >= lfNextAttnAt && now - lfLastTouchAt > ATTN_QUIET_AFTER_TOUCH && r < 30) {
    uint32_t gapMin = ATTN_GAP_MIN + random(ATTN_GAP_SPAN);
    if (pet.joy < 40) gapMin /= 2;
    lfNextAttnAt = now + gapMin * 60000UL;
    lfAttnUntil = now + ATTN_MS;
    return true;
  }
  // lucir un truco aprendido
  if (pet.tricks && r < 12) {
    uint8_t pick[TRICK_COUNT], n = 0;
    for (uint8_t i = 0; i < TRICK_COUNT; i++)
      if ((pet.tricks >> i) & 1) pick[n++] = i;
    if (n) {
      lifePerformTrick(pick[random(n)]);
      return true;
    }
  }
  return false;
}

// una caricia normal (toque) durante la llamada de atencion: muy agradecida
void lifeOnCaress() {
  uint32_t now = millis();
  if (now < lfAttnUntil) {
    lfAttnUntil = 0;
    pet.applyBoost(0, 6, 0, 0);
    pet.gainBond(1);
    lifeReact(PMD_POSE, 1200, false);
    for (int k = 0; k < 3; k++) lifeFx((int)beh.x - 30 + k * 30, PET_GROUND - lfSpriteH() - k * 10, 0);
  } else if (now < lfDozeUntil) {
    lfDozeUntil = 0;  // la despiertas con cariño
    lfActUntil = 0;
  }
}

// ---------- necesidades: pide lo que le falta, y lo agradece ----------
// Si una barra lleva 15 s por debajo de 35, aparece un bocadillo con lo que
// quiere (comida, jugar, dormir, baño). Cuando lo recibe (barra >= 70) da las
// gracias: corazones, vinculo, experiencia y unas monedas.
#define NEED_LOW 35
#define NEED_OK 70
#define NEED_DELAY_MS 15000
int8_t lfNeed = -1;
uint32_t lfNeedSince = 0;
bool lfNeedShown = false;

static uint8_t needValue(int8_t n) {
  switch (n) {
    case 0: return pet.fullness;
    case 1: return pet.joy;
    case 2: return pet.energy;
    default: return pet.hygiene;
  }
}

static int8_t lowestNeed() {
  int8_t best = -1;
  uint8_t v = NEED_LOW;
  for (int8_t n = 0; n < 4; n++)
    if (needValue(n) < v) { v = needValue(n); best = n; }
  return best;
}

static void needTick(uint32_t now, int headY) {
  if (lfNeedShown && lfNeed >= 0 && needValue(lfNeed) >= NEED_OK) {  // ¡gracias!
    lfNeedShown = false;
    lfNeed = -1;
    pet.gainBond(1);
    pet.addXp(10);  // crece mejor cuando le das lo que pide
    coinsEarn(CO_CARE, 3);
    lifeReact(PMD_POSE, 1400, false);
    for (int k = 0; k < 3; k++) lifeFx((int)beh.x - 30 + k * 30, headY - k * 8, 0);
    char m[40];
    snprintf(m, sizeof(m), "%s: Thank you!", petDisplayNameSafe());
    villageToast(m, 1800);
    return;
  }
  int8_t n = lowestNeed();
  if (pet.sleeping || lfBathStage || lfPlay) return;
  if (n < 0) {
    if (!lfNeedShown) lfNeed = -1;
    return;
  }
  if (n != lfNeed) {
    if (lfNeedShown && lfNeed >= 0 && needValue(lfNeed) < NEED_OK) return;  // sigue con lo de antes
    lfNeed = n;
    lfNeedSince = now;
    lfNeedShown = false;
  }
  if (!lfNeedShown && now - lfNeedSince > NEED_DELAY_MS) lfNeedShown = true;
  if (!lfNeedShown) return;
  // bocadillo de pensamiento con el icono de lo que quiere
  int bx = (int)beh.x - 54, by = headY - 6;
  int bob = (now / 500) % 2 ? 0 : -2;
  gfx->fillCircle(bx + 18, by + 30 + bob, 4, UI_WHITE);
  gfx->fillCircle(bx + 26, by + 22 + bob, 6, UI_WHITE);
  gfx->fillCircle(bx, by + bob, 22, UI_WHITE);
  gfx->drawCircle(bx, by + bob, 22, UI_INK);
  const char *const *icon = lfNeed == 0 ? SPR_ICON_FOOD : lfNeed == 1 ? SPR_ICON_PLAY : lfNeed == 2 ? SPR_ICON_LIGHT
                                                                                                  : SPR_ICON_CLEAN;
  drawMap(icon, 16, bx - 16, by - 16 + bob, 2, false);
}

// ---------- dibujo encima del bicho (lo llama render tras drawPet) ----------
void lifeDrawFx() {
  if (pet.isEgg()) return;
  uint32_t now = millis();
  int headY = PET_GROUND - lfSpriteH();
  needTick(now, headY);
  if (lfPlay) {
    toyPhysics(now);
    drawToy(lfToy, (int)lfTx, PET_GROUND - 14 - (int)lfTy, 14);
    if (lfPlay && now - lfPlayLastInput > 90000) lfPlay = false;  // se cansa de esperar
  }
  if (lfBathStage) drawBathFx(now);
  if (now < lfAttnUntil && !lfBathStage) {  // bocadillo "!"
    int bx = (int)beh.x + 40, by = headY - 20;
    gfx->fillCircle(bx, by, 16, UI_WHITE);
    gfx->drawCircle(bx, by, 16, UI_INK);
    gfx->fillRect(bx - 2, by - 9, 5, 12, LF_PINK);
    gfx->fillRect(bx - 2, by + 6, 5, 4, LF_PINK);
  }
  if (now < lfDozeUntil || (now < lfActUntil && lfAct == PMD_SLEEP)) {
    gfx->setTextColor(0x4E3F);
    setSize(2);
    int zz = (now / 600) % 3;
    setCur((int)beh.x + 40 + zz * 6, headY - zz * 8);
    printT("z");
  }
  if (pet.sick && !lfBathStage) {  // remolino verde de malestar
    int sx = (int)beh.x - 50, sy = headY + 10;
    for (int k = 0; k < 3; k++) {
      float a = now / 300.0f + k * 2.1f;
      gfx->fillCircle(sx + (int)(10 * cosf(a)), sy + (int)(6 * sinf(a)), 3, 0x5DCD);
    }
  }
  for (auto &f : lfFx) {
    if (!f.at || now - f.at > 1400) continue;
    uint32_t a = now - f.at;
    int y = f.y - (int)(a / 18);
    if (f.kind == 0) drawHeart(f.x, y, 7, LF_PINK);
    else if (f.kind == 1) lfStar(f.x, y, 6, 0xFEA0);
    else if (f.kind == 2) {
      gfx->fillCircle(f.x, y, 5, 0x4E3F);
      gfx->fillRect(f.x + 4, y - 16, 2, 16, 0x4E3F);
    } else {
      gfx->setTextColor(UI_INK);
      setSize(3);
      setCur(f.x, y - 20);
      printT("?");
    }
  }
  if (now < lfPartyUntil) {  // cumpleaños: confeti y gorrito
    static const uint16_t C[4] = { 0xF2D2, 0xFEA0, 0x4E3F, 0x5DCD };
    for (int k = 0; k < 18; k++) {
      int cx = 60 + UI_DX + (k * 53) % 350, cy = 60 + (int)((now / 6 + k * 37) % 240);
      gfx->fillRect(cx, cy, 6, 4, C[k % 4]);
    }
    int hx = (int)beh.x, hy = headY + 6;
    gfx->fillTriangle(hx - 16, hy, hx + 16, hy, hx, hy - 34, 0xF2D2);
    gfx->fillCircle(hx, hy - 34, 5, 0xFEA0);
  }
  if (lfPlay) drawPlayBar();
}

// ---------- cumpleaños (desde companionTick, una vez al dia) ----------
void lifeBirthdayCheck(uint32_t today, const struct tm &t) {
  if (pet.isEgg() || !pet.bornDay || !today) return;
  time_t bt = (time_t)pet.bornDay * 86400;
  struct tm b = {};
  gmtime_r(&bt, &b);
  uint16_t year = t.tm_year + 1900;
  if (b.tm_mon != t.tm_mon || b.tm_mday != t.tm_mday || year <= b.tm_year + 1900) return;
  if (pet.bdayYear == year) return;
  pet.bdayYear = year;
  int age = year - (b.tm_year + 1900);
  char m[56];
  snprintf(m, sizeof(m), "Happy birthday %s! %d today", petDisplayNameSafe(), age);
  villageToast(m, 5000);
  comp.remember(today, MEM_OTHER, pet.speciesId, pet.uid, m);
  town.earn(CO_EXPLORE, 30, today);
  pet.gainBond(3);
  lfPartyUntil = millis() + 60000;
  sfxPlay(SFX_MEDAL);
}

// ---------- caja de herramientas (boton de limpiar) ----------
// Esponja = baño completo, pala = recoger cacas, cepillo = cepillado rapido,
// medicina si esta pachucho. Se pueden añadir mas herramientas aqui.
enum : uint8_t { TOOL_SPONGE = 0, TOOL_SCOOP, TOOL_BRUSH, TOOL_MEDICINE };
uint32_t lfToolsUntil = 0;
bool lfScoop = false;          // modo pala: toca cada caca
uint32_t lfScoopLast = 0;
#define TOOLS_Y 288

static uint8_t toolList(uint8_t *out) {
  uint8_t n = 0;
  out[n++] = TOOL_SPONGE;
  out[n++] = TOOL_SCOOP;
  out[n++] = TOOL_BRUSH;
  if (pet.sick) out[n++] = TOOL_MEDICINE;
  return n;
}

void lifeOpenTools() {
  if (pet.isEgg() || pet.ceremony) return;
  lfToolsUntil = millis() + 6000;
}

static void drawToolIcon(uint8_t t, int cx, int cy, bool off) {
  uint16_t ink = off ? 0xC618 : UI_INK;
  switch (t) {
    case TOOL_SPONGE:
      gfx->fillRoundRect(cx - 20, cy - 12, 40, 24, 6, off ? 0xC618 : 0xFEA0);
      gfx->drawRoundRect(cx - 20, cy - 12, 40, 24, 6, ink);
      for (int k = 0; k < 4; k++) gfx->fillCircle(cx - 12 + k * 8, cy - 2 + (k % 2) * 5, 2, off ? 0xA514 : 0xCC00);
      gfx->fillCircle(cx + 14, cy - 16, 5, UI_WHITE);
      gfx->drawCircle(cx + 14, cy - 16, 5, 0x7E3D);
      break;
    case TOOL_SCOOP:
      gfx->fillRect(cx - 2, cy - 22, 5, 26, off ? 0xC618 : 0x8A22);
      gfx->fillRoundRect(cx - 14, cy + 2, 28, 16, 4, off ? 0xC618 : 0x4C98);
      gfx->drawRoundRect(cx - 14, cy + 2, 28, 16, 4, ink);
      break;
    case TOOL_BRUSH:
      gfx->fillRoundRect(cx - 18, cy - 14, 36, 14, 5, off ? 0xC618 : 0xF2D2);
      gfx->drawRoundRect(cx - 18, cy - 14, 36, 14, 5, ink);
      for (int k = 0; k < 7; k++) gfx->drawLine(cx - 15 + k * 5, cy, cx - 15 + k * 5, cy + 10, ink);
      break;
    default: {
      gfx->fillRoundRect(cx - 20, cy - 8, 20, 16, 8, 0xF8A6);
      gfx->fillRoundRect(cx, cy - 8, 20, 16, 8, UI_WHITE);
      gfx->drawRoundRect(cx - 20, cy - 8, 40, 16, 8, UI_INK);
    }
  }
}

void lifeDrawToolsMenu() {
  uint32_t now = millis();
  if (lfScoop) {  // ayuda del modo pala
    gfx->fillRoundRect(CX - 140, 70, 280, 34, 12, UI_WHITE);
    gfx->setTextColor(0x4C98);
    setSize(2);
    const char *t = pet.poops ? "Tap each poo to scoop it" : "All clean!";
    setCur(centerX(t, 2), 80);
    printT(t);
    if (now - lfScoopLast > 15000 || (!pet.poops && now - lfScoopLast > 1500)) lfScoop = false;
    return;
  }
  if (!lfToolsUntil) return;
  if (!timeLeft(lfToolsUntil)) { lfToolsUntil = 0; return; }
  uint8_t list[4];
  uint8_t n = toolList(list);
  int x0 = CX - n * 33 + 1;
  gfx->fillRoundRect(x0, TOOLS_Y, n * 66, 64, 14, UI_WHITE);
  gfx->drawRoundRect(x0, TOOLS_Y, n * 66, 64, 14, inkColor());
  for (uint8_t i = 0; i < n; i++) {
    bool off = (list[i] == TOOL_SCOOP && !pet.poops) || pet.sleeping;
    drawToolIcon(list[i], x0 + i * 66 + 33, TOOLS_Y + 30, off);
    if (list[i] == TOOL_SCOOP && pet.poops) {
      char b[4];
      snprintf(b, sizeof(b), "%u", pet.poops);
      gfx->fillCircle(x0 + i * 66 + 56, TOOLS_Y + 10, 10, UI_BAR_BAD);
      gfx->setTextColor(UI_WHITE);
      setSize(1);
      setCur(x0 + i * 66 + 53, TOOLS_Y + 6);
      printT(b);
    }
  }
}

// devuelve true si el toque era para las herramientas
bool lifeToolsTap(int16_t x, int16_t y) {
  if (lfScoop) {
    lfScoopLast = millis();
    if (y < 64) { lfScoop = false; return true; }
    for (int i = pet.poops - 1; i >= 0; i--) {
      int px = 36 + i * 46, py = 244;
      if (x >= px - 6 && x <= px + 60 && y >= py - 6 && y <= py + 66) {
        pet.scoopPoop();
        lifeFx(px + 30, py + 10, 1);
        sfxPlay(SFX_TAP);
        if (!pet.poops) {
          pet.applyBoost(0, 3, 0, 0);
          lifeReact(PMD_POSE, 1000, false);
          sfxPlay(SFX_HEART);
        }
        return true;
      }
    }
    return y > 200 && y < 312;  // fallar al lado de una caca no hace nada mas
  }
  if (!lfToolsUntil) return false;
  uint8_t list[4];
  uint8_t n = toolList(list);
  int x0 = CX - n * 33 + 1;
  if (!timeLeft(lfToolsUntil) || y < TOOLS_Y || y > TOOLS_Y + 64 || x < x0 || x >= x0 + n * 66) {
    lfToolsUntil = 0;  // tocar fuera cierra la caja
    return false;
  }
  uint8_t t = list[(x - x0) / 66];
  lfToolsUntil = 0;
  if (pet.sleeping && t != TOOL_MEDICINE) { sfxPlay(SFX_DENY); return true; }
  sfxPlay(SFX_TAP);
  switch (t) {
    case TOOL_SPONGE: lifeStartBath(); break;
    case TOOL_SCOOP:
      if (!pet.poops) { villageToast("Nothing to scoop!", 1400); break; }
      lfScoop = true;
      lfScoopLast = millis();
      break;
    case TOOL_BRUSH:
      lifeStartBath();
      if (lfBathStage) { lfBathStage = 3; lfBrushOnly = true; lfBathWork = 0; }
      break;
    default:
      pet.giveMedicine();
      villageToast("Feeling better already!", 2000);
      sfxPlay(SFX_HEART);
      break;
  }
  return true;
}

// ---------- Mercado (desde Navidad): comida a cambio de monedas ----------
// La comida basica tambien llega gratis (cesta diaria, paseos, aventuras,
// combate diario) y nunca se pasa hambre sin salida (rescueFood).
bool marketOpen = false;
uint8_t marketTab = 0;  // 0 comida, 1 semillas
#define MK_Y0 96
#define MK_RH 46

void openMarket() {
  marketOpen = true;
  marketTab = 0;
  sfxPlay(SFX_TAP);
}

static const char *const *foodIcon(uint8_t k) {
  switch (k) {
    case 0: return SPR_ICON_FOOD;
    case 1: return SPR_ICON_BERRY_B;
    case 2: return SPR_ICON_BERRY_G;
    case 3: return SPR_ICON_CANDY;
    default: return SPR_ICON_DONUT;
  }
}

static uint8_t marketKinds() { return marketTab ? SEED_KINDS : pet.lovesDonuts() ? FOOD_KINDS : FOOD_KINDS - 1; }
static const char *const MK_SEED[SEED_KINDS] = { "Red seeds", "Blue seeds", "Green seeds" };

void renderMarket() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(0xFFDB);
  gfx->setTextColor(LF_PINK);
  setSize(3);
  setCur(centerX("Market", 3), 30);
  printT("Market");
  char s[24];
  snprintf(s, sizeof(s), "%lu", (unsigned long)town.coins);
  int w = textW(s, 2);
  drawCoin(CX - w / 2 - 12, 70, 7);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(CX - w / 2 + 2, 63);
  printT(s);
  for (uint8_t k = 0; k < marketKinds(); k++) {
    int y = MK_Y0 + k * MK_RH;
    uint8_t price = marketTab ? SEED_PRICE[k] : FOOD_PRICE[k], have = marketTab ? town.seeds[k] : town.food[k];
    bool can = town.coins >= price && have < FOOD_MAX;
    gfx->fillRoundRect(CX - 170, y, 340, MK_RH - 6, 12, UI_WHITE);
    gfx->drawRoundRect(CX - 170, y, 340, MK_RH - 6, 12, can ? LF_PINK : UI_TRACK);
    if (marketTab) {  // sobre de semillas
      gfx->fillRect(CX - 156, y + 6, 26, 32, 0xEED2);
      gfx->drawRect(CX - 156, y + 6, 26, 32, UI_INK);
      static const uint16_t SC[3] = { 0xF8A6, 0x4C9F, 0x5DCD };
      gfx->fillCircle(CX - 143, y + 22, 7, SC[k]);
    } else drawMap(foodIcon(k), 16, CX - 160, y + 6, 2, false);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(CX - 120, y + 8);
    printT(marketTab ? MK_SEED[k] : FOOD_NAMES[k]);
    snprintf(s, sizeof(s), marketTab ? "have %u - grow in the Garden" : "have %u", have);
    gfx->setTextColor(LF_GREY);
    setSize(1);
    setCur(CX - 120, y + 28);
    printT(s);
    snprintf(s, sizeof(s), "%u", price);
    gfx->setTextColor(can ? UI_INK : UI_BAR_BAD);
    setSize(2);
    int pw = textW(s, 2);
    setCur(CX + 156 - pw, y + 14);
    printT(s);
    drawCoin(CX + 144 - pw, y + 21, 6);
  }
  gfx->setTextColor(LF_GREY);
  setSize(1);
  const char *h = marketTab ? "Plant them in the Village Garden" : "Tap to buy one.  A free basket arrives every day.";
  setCur(centerX(h, 1), MK_Y0 + marketKinds() * MK_RH + 4);
  printT(h);
  const char *tb = marketTab ? "< Food" : "Seeds >";
  gfx->fillRoundRect(CX - 60, 346, 120, 32, 12, LF_PINK);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX(tb, 2), 355);
  printT(tb);
  gfx->setTextColor(LF_GREY);
  setSize(2);
  setCur(centerX("< back", 2), 392);
  printT("< back");
  flushUI();
}

void marketTap(int16_t x, int16_t y) {
  if (y < 56 || y > 380) { marketOpen = false; return; }
  if (y >= 342 && abs(x - CX) < 70) { marketTab ^= 1; sfxPlay(SFX_TAP); return; }
  if (y < MK_Y0) return;
  int k = (y - MK_Y0) / MK_RH;
  if (k < 0 || k >= marketKinds()) return;
  if (marketTab ? town.buySeed((uint8_t)k) : town.buyFood((uint8_t)k)) {
    sfxPlay(SFX_TAP);
    lifeFx(CX + 120, MK_Y0 + k * MK_RH, 1);
  } else {
    sfxPlay(SFX_DENY);
    villageToast((marketTab ? town.seeds[k] : town.food[k]) >= FOOD_MAX ? "Your pantry is full" : "Not enough coins", 1500);
  }
}

// ---------- Compañeros de casa y paseos ----------
// Hasta 2 Pokemon del Santuario viven en casa con el compañero: pasean por
// detras, van a jugar con el, duermen a la vez y se hacen amigos. El paseo es
// una actividad aparte (ni la expedicion pasiva ni la Aventura): caminas con
// tu compañero, encuentras regalos, saludas a otros Pokemon y visitas sitios.
// Va despues de village*.ino (orden alfabetico): usa sus utilidades.

// ---------- compañeros de casa ----------
struct HomeMate {
  uint16_t uid = 0;
  int16_t species = 0;
  bool shiny = false;
  float x = 0;
  int16_t target = 0;
  uint32_t t0 = 0, until = 0, happyUntil = 0, visitAt = 0;
};
PmdMon matePmd[HOME_MATES];
HomeMate mates[HOME_MATES];
uint8_t mateN = 0;
uint32_t mateCheckAt = 0;

// indice en col.sanct del compañero de casa con ese uid
static int8_t mateRecord(uint16_t uid) {
  for (uint8_t i = 0; i < col.sanctN; i++)
    if ((col.sanct[i].flags & PR_HOME) && col.sanct[i].uid == uid) return (int8_t)i;
  return -1;
}

// mantiene cargados los sprites de los que viven en casa
static void matesSync() {
  uint8_t n = 0;
  HomeMate want[HOME_MATES];
  for (uint8_t i = 0; i < col.sanctN && n < HOME_MATES; i++) {
    const PetRecord &r = col.sanct[i];
    if (!(r.flags & PR_HOME)) continue;
    want[n].uid = r.uid ? r.uid : (uint16_t)(i + 1);
    want[n].species = r.species;
    want[n].shiny = r.flags & PR_SHINY;
    n++;
  }
  for (uint8_t k = 0; k < HOME_MATES; k++) {
    bool same = k < n && k < mateN && mates[k].uid == want[k].uid && mates[k].species == want[k].species;
    if (same) continue;
    matePmd[k].unload();
    if (k < n) {
      mates[k] = want[k];
      mates[k].x = k == 0 ? 110 + UI_DX : LCD_WIDTH - 110 + UI_DX;
      mates[k].target = (int16_t)mates[k].x;
      matePmd[k].load((uint8_t)want[k].species, want[k].shiny);
    }
  }
  mateN = n;
}

void matesUnload() {
  for (uint8_t k = 0; k < HOME_MATES; k++) matePmd[k].unload();
  mateN = 0;
}

static const char *mateName(uint8_t k) {
  int8_t i = mateRecord(mates[k].uid);
  if (i < 0) return dexName(mates[k].species);
  return col.sanct[i].nick[0] ? col.sanct[i].nick : dexName(mates[k].species);
}

// amistad entre el compañero y uno de casa (se guarda en el de casa)
static void matesBond(uint8_t k, uint8_t pts) {
  int8_t i = mateRecord(mates[k].uid);
  if (i < 0) return;
  PetRecord &r = col.sanct[i];
  if (r.palUid != pet.uid) { r.palUid = pet.uid; r.palPts = 0; }
  uint8_t before = r.palPts;
  r.palPts = r.palPts + pts > 100 ? 100 : r.palPts + pts;
  if (before < 50 && r.palPts >= 50) {
    char m[56];
    snprintf(m, sizeof(m), "%s & %s are best pals!", petDisplayNameSafe(), mateName(k));
    villageToast(m, 3000);
    uint32_t e = villageEpoch();
    comp.remember(e ? clockLocalDay(e) : 0, MEM_FRIEND, pet.speciesId, pet.uid, m);
  }
  colDirty = true;  // se guarda en el siguiente companionTick (cada 30 s)
}

// se dibujan detras del compañero (antes de drawPet)
void drawHomeMates() {
  uint32_t now = millis();
  if (now - mateCheckAt > 3000 || !mateCheckAt) {
    mateCheckAt = now;
    matesSync();
  }
  bool night = pet.sleeping;
  for (uint8_t k = 0; k < mateN; k++) {
    HomeMate &m = mates[k];
    if (!matePmd[k].loaded) continue;
    uint8_t act = PMD_IDLE;
    uint32_t t = now - m.t0;
    if (night) {  // duermen a la vez, acurrucados cerca
      act = matePmd[k].has(PMD_SLEEP) ? PMD_SLEEP : PMD_IDLE;
      float d = (beh.x + (k ? 90 : -90)) - m.x;
      if (fabsf(d) > 4) m.x += d > 0 ? 1.0f : -1.0f;
    } else if (now < m.happyUntil) {
      act = matePmd[k].has(PMD_POSE) ? PMD_POSE : PMD_IDLE;
    } else {
      // de vez en cuando va a jugar con el compañero
      if (!m.visitAt || now > m.visitAt) {
        m.visitAt = now + 25000 + random(20000);
        m.target = (int16_t)(beh.x + (m.x < beh.x ? -70 : 70));
        m.until = now + 9000;
        m.t0 = now;
      } else if (now > m.until) {
        m.target = (int16_t)(80 + UI_DX + random(LCD_WIDTH - 160));
        m.until = now + 5000 + random(6000);
        m.t0 = now;
      }
      float d = m.target - m.x;
      if (fabsf(d) > 3) {
        m.x += d > 0 ? 0.9f : -0.9f;
        act = d > 0 ? PMD_WALKR : PMD_WALKL;
        if (!matePmd[k].has(act)) act = PMD_IDLE;
      } else if (fabsf(m.x - beh.x) < 90 && now - m.happyUntil > 20000 && !lifeBathing()) {
        // llegaron juntos: juegan un momento
        m.happyUntil = now + 1600;
        lifeReact(PMD_POSE, 1600, false);
        lifeFx((int)((m.x + beh.x) / 2), PET_GROUND - 150, 0);
        matesBond(k, 2);
        pet.applyBoost(0, 1, 0, 0);
      }
    }
    drawPmdActM(matePmd[k], act, (int)m.x, PET_GROUND - 8, t, true, false, 3);
  }
}

// tocar a uno de casa: se alegra (y gana vinculo con ella)
bool homeMateTap(int16_t x, int16_t y) {
  for (uint8_t k = 0; k < mateN; k++) {
    if (abs(x - (int)mates[k].x) > 45 || y < PET_GROUND - 120 || y > PET_GROUND + 10) continue;
    if (abs(x - (int)beh.x) < 50) continue;  // el compañero tiene prioridad
    mates[k].happyUntil = millis() + 1400;
    lifeFx((int)mates[k].x, PET_GROUND - 120, 0);
    int8_t i = mateRecord(mates[k].uid);
    if (i >= 0 && col.sanct[i].bond < 100) {
      col.sanct[i].bond++;
      colDirty = true;
    }
    sfxPlay(SFX_HEART);
    return true;
  }
  return false;
}

// ---------- paseo ----------
bool walkOpen = false;
float walkDist = 0;            // px recorridos
uint32_t wkLast = 0;
bool walkMoving = false;
uint8_t walkEvent = 0;         // 0 nada, 1 regalo, 2 Pokemon salvaje, 3 sitio
float walkEventAt = 0;         // distancia del siguiente suceso
uint8_t walkFound = 0, walkMet = 0;
uint16_t walkCoins = 0;
int16_t walkWild = 0;
uint8_t walkPlace = 0;
uint32_t walkMsgUntil = 0;
char walkMsg[64] = "";
uint8_t walkStage = 0;         // 0 andando, 1 resumen
PmdMon wildPmd;

static const char *const WALK_PLACES[] = { "the park", "the pond", "the flower field", "the old bridge",
                                           "the bakery", "the bus stop" };
#define WALK_PLACE_N 6

void startWalk() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
  if (pet.energy < 15) { villageToast("Too sleepy for a walk", 2000); return; }
  walkOpen = true;
  walkDist = 0;
  wkLast = 0;
  walkMoving = false;
  walkEvent = 0;
  walkEventAt = 300 + random(200);
  walkFound = walkMet = 0;
  walkCoins = 0;
  walkStage = 0;
  walkMsgUntil = 0;
  matesUnload();
  if (gWeather == W_RAIN) walkSay("It's raining - puddles to splash in!", 3000);
  else if (gWeather == W_SNOW) walkSay("Snow! Time for snow angels!", 3000);
}

static void walkSay(const char *s, uint32_t ms) {
  snprintf(walkMsg, sizeof(walkMsg), "%s", s);
  walkMsgUntil = millis() + ms;
}

static void walkFinish() {
  walkStage = 1;
  wildPmd.unload();
  uint32_t today = tdToday();
  pet.applyBoost(-12, 15, -12, -10);  // vuelve contento, con hambre y con barro
  if (gWeather == W_RAIN) pet.applyBoost(0, 5, 0, -10);       // charcos: mas barro y mas risas
  else if (gWeather == W_SNOW) pet.applyBoost(0, 8, -5, 0);   // la nieve cansa pero encanta
  pet.gainBond(2);
  companionEnergy(EN_GAME, 10);
  if (walkCoins) town.earn(CO_EXPLORE, walkCoins, today);
  char m[44];
  snprintf(m, sizeof(m), "A walk to %s", WALK_PLACES[walkPlace % WALK_PLACE_N]);
  comp.remember(today, MEM_ADVENTURE, pet.speciesId, pet.uid, m);
}

static void walkNextEvent() {
  int r = random(100);
  if (r < 40) {
    walkEvent = 1;  // regalo en el camino
    walkSay("Ooh, a present on the path! Tap it", 4000);
  } else if (r < 75) {
    walkEvent = 2;  // otro Pokemon
    int16_t d = 1 + random(DEX_COUNT);
    if (DEX_TBL[d].rarity != R_COMUN) d = 16 + random(10);  // casi siempre comunes
    walkWild = d;
    wildPmd.load((uint8_t)d, false);
    char m[64];
    snprintf(m, sizeof(m), "A friendly %s! Tap to say hi", dexName(d));
    walkSay(m, 5000);
  } else {
    walkEvent = 3;  // un sitio
    walkPlace = random(WALK_PLACE_N);
    char m[64];
    snprintf(m, sizeof(m), "You reached %s!", WALK_PLACES[walkPlace]);
    walkSay(m, 3000);
    lifeReact(PMD_POSE, 1500, false);
    pet.applyBoost(0, 3, 0, 0);
    walkEvent = 0;
  }
}

static void drawWalkScene(uint32_t now) {
  bool night = gNight;
  // cielo y colinas con paralaje
  gfx->fillScreen(night ? 0x10A6 : 0x9EDF);
  int off = (int)walkDist;
  for (int i = -1; i < 6; i++) {
    int hx = i * 140 - (off / 4) % 140;
    gfx->fillCircle(hx, 300, 110, night ? 0x2186 : 0x7E8D);
  }
  gfx->fillRect(0, 260, LCD_WIDTH, LCD_HEIGHT - 260, night ? 0x2A06 : 0x5D49);
  gfx->fillRect(0, PET_GROUND - 4, LCD_WIDTH, 26, night ? 0x6B4D : 0xE6B6);  // camino
  for (int i = -1; i < 8; i++) {  // arboles y farolas
    int tx = i * 90 - (off / 2) % 90;
    if ((i + off / 180) % 3 == 0) {
      gfx->fillRect(tx - 3, 220, 6, 40, 0x8A22);
      gfx->fillCircle(tx, 210, 24, night ? 0x2B07 : 0x3D8A);
    } else if ((i + off / 180) % 3 == 1) {
      gfx->fillCircle(tx, 268, 8, night ? 0xFEA0 : 0xF2D2);  // flores
      gfx->fillCircle(tx + 14, 272, 6, 0xFEA0);
    }
  }
}

void renderWalk() {
  uint32_t now = millis();
  if (walkStage == 1) {  // resumen
    gfx->fillScreen(RGB565_BLACK);
    fillBackdrop(0xFFDB);
    drawFitTitle("Back home!", 50, 0xF2D2);
    drawPmdActM(pmd, PMD_POSE, CX, 220, now, true, false, 3);
    char l[48];
    snprintf(l, sizeof(l), "Walked %u steps", (unsigned)(walkDist / 6));
    printCenteredFit(l, 250, 320, UI_INK);
    snprintf(l, sizeof(l), "%u presents, %u new friends", walkFound, walkMet);
    printCenteredFit(l, 280, 340, UI_INK);
    if (walkCoins) {
      snprintf(l, sizeof(l), "+%u coins", walkCoins);
      printCenteredFit(l, 310, 300, 0xB400);
    }
    printCenteredFit("tap to go inside", 380, 300, 0x8410);
    flushUI();
    return;
  }
  uint32_t dtm = wkLast ? now - wkLast : 0;
  wkLast = now;
  if (dtm > 200) dtm = 200;
  if (walkMoving && !walkEvent) {
    walkDist += 45.0f * dtm / 1000.0f;
    if (walkDist >= walkEventAt) {
      walkMoving = false;
      walkEventAt = walkDist + 350 + random(250);
      walkNextEvent();
    }
  }
  drawWalkScene(now);
  // suceso delante
  int ex = CX + 110;
  if (walkEvent == 1) {
    int b = (now / 300) % 2 ? 0 : -3;
    gfx->fillRect(ex - 18, PET_GROUND - 34 + b, 36, 30, 0xF2D2);
    gfx->fillRect(ex - 3, PET_GROUND - 34 + b, 6, 30, 0xFEA0);
    gfx->fillRect(ex - 20, PET_GROUND - 40 + b, 40, 8, 0xF2D2);
  } else if (walkEvent == 2 && wildPmd.loaded) {
    drawPmdActM(wildPmd, PMD_IDLE, ex, PET_GROUND + 6, now, true, false, 2);
  }
  uint8_t act = walkMoving ? PMD_WALKR : PMD_IDLE;
  uint32_t at = now;
  if (!walkMoving && now < lfActUntil) {  // reaccion (pose, olisquear)
    act = lfAct;
    at = now - lfActAt;
  }
  if (!pmd.has(act)) act = PMD_IDLE;
  if (gWeather == W_RAIN || gWeather == W_SNOW) {
    for (int k = 0; k < 30; k++) {
      int x = (int)((k * 61 + now / (gWeather == W_RAIN ? 9 : 40)) % LCD_WIDTH);
      int y = 40 + (int)((k * 89 + now / (gWeather == W_RAIN ? 2 : 30)) % 260);
      if (gWeather == W_RAIN) gfx->drawLine(x, y, x - 3, y + 11, 0x9E7F);
      else gfx->fillCircle(x, y, 2, UI_WHITE);
    }
  }
  pmdHeadX = -1;
  drawPmdActM(pmd, act, CX - 60, PET_GROUND + 6, at, true, false, 3);
  drawWornHat();
  lifeDrawFx();
  // texto
  if (now < walkMsgUntil) {
    gfx->fillRoundRect(CX - 170, 72, 340, 60, 12, UI_WHITE);
    drawCenteredWrap(walkMsg, 80, 320, 22, 2, UI_INK);
  } else if (!walkEvent) {
    drawCenteredWrap(walkMoving ? "tap to stop and look around" : "tap to keep walking", 84, 320, 22, 2, UI_WHITE);
  }
  gfx->fillRoundRect(CX - 60, 360, 120, 40, 14, 0xF2D2);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX("Home", 2), 373);
  printT("Home");
  flushUI();
}

void walkTap(int16_t x, int16_t y) {
  if (walkStage == 1) { walkOpen = false; return; }
  if (y >= 352 && y <= 408 && abs(x - CX) < 70) { walkFinish(); return; }
  int ex = CX + 110;
  if (walkEvent && abs(x - ex) < 60 && y > PET_GROUND - 140 && y < PET_GROUND + 30) {
    if (walkEvent == 1) {  // abrir el regalo
      walkFound++;
      int r = random(100);
      uint8_t missing = 0;
      for (uint8_t t = 0; t < 4; t++)
        if (!((town.toys >> t) & 1)) missing |= 1 << t;
      if (missing && r < 20) {
        uint8_t t = 0;
        while (!((missing >> t) & 1)) t++;
        town.toys |= 1 << t;
        town.save();
        static const char *const TOYN[4] = { "ball", "plushie", "squeaky duck", "yarn ball" };
        char m[64];
        snprintf(m, sizeof(m), "A new toy: a %s!", TOYN[t]);
        walkSay(m, 3500);
      } else if (r < 66 && r >= 52) {
        uint8_t k = random(SEED_KINDS);
        if (town.seeds[k] < 99) town.seeds[k]++;
        town.save();
        char m[48];
        snprintf(m, sizeof(m), "A packet of %s berry seeds!", k == 0 ? "red" : k == 1 ? "blue" : "green");
        walkSay(m, 2500);
      } else if (r < 52) {
        uint8_t k = random(3), n = 2 + random(2);
        town.addFood(k, n);
        char m[48];
        snprintf(m, sizeof(m), "%u %ss inside!", n, FOOD_NAMES[k]);
        walkSay(m, 2500);
      } else {
        uint16_t c = 5 + random(16);
        walkCoins += c;
        char m[48];
        snprintf(m, sizeof(m), "%u coins inside!", c);
        walkSay(m, 2500);
      }
      lifeReact(PMD_POSE, 1200, false);
      sfxPlay(SFX_MEDAL);
    } else {  // saludar
      walkMet++;
      char m[64];
      snprintf(m, sizeof(m), "%s and %s became friends!", petDisplayNameSafe(), dexName(walkWild));
      walkSay(m, 3000);
      lifeReact(PMD_NOD, 1200, false);
      lifeFx(CX - 60, PET_GROUND - 120, 0);
      lifeFx(ex, PET_GROUND - 100, 0);
      pet.applyBoost(0, 4, 0, 0);
      pet.gainBond(1);
      sfxPlay(SFX_HEART);
      wildPmd.unload();
    }
    walkEvent = 0;
    walkMoving = true;
    return;
  }
  if (!walkEvent) {
    walkMoving = !walkMoving;
    if (!walkMoving && random(3) == 0) lifeReact(PMD_NOD, 900, false);  // olisquea
    sfxPlay(SFX_TAP);
  }
}

#include "pet.h"
#include "battle.h"  // movimientos aprendidos por nivel
#include "dex.h"
#include "audio.h"
#include "collection.h"

void Pet::begin() {
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    prefs.putBool("init", true);
    newEgg();
  } else {
    load();
  }
  lastTick = millis();
  syncAnchorEpoch = prefs.getUInt("seen", 0);
  syncAnchorMs = lastTick;
  syncAnchorReady = true;
}

void Pet::newEgg() {
  ceremony = CER_NONE;
  neglectTicks = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  eggTarget = pickEggSpecies();  // especie oculta segun rareza y pokedex
#ifdef DEX_FIRST_EGG
  starterPick = false;  // el primer huevo es fijo: no se elige inicial
#else
  starterPick = (registeredCount() == 0);  // primera partida: el jugador elige inicial
#endif
  // sorteo shiny: 1/48 base, mejor con despedida y con racha/vinculo altos
  int shinyBase = (lastEnd == CER_FAREWELL ? 24 : 48) - careBonus();
  if (shinyBase < 8) shinyBase = 8;
  eggShiny = (random(shinyBase) == 0);
  eggTaps = 0;
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  growth = 0;
  growthFloor = 0;
  careMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  save();
}

// progresion offline: el tiempo paso aunque estuviera apagado, pero con
// piedad — las barras bajan con suelo en 15 (vuelve hambriento, no muerto),
// sin descuidos ni escapadas en ausencia
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persiste ya: un corte de luz no pierde la referencia
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = syncAnchorReady ? syncAnchorEpoch : prefs.getUInt("seen", 0);
  uint32_t liveMs = syncAnchorReady ? millis() - syncAnchorMs : 0;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  uint32_t mins = clockOfflineMinutes(seen, nowEpoch, liveMs);
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  if (mins < 2 || ceremony != CER_NONE || starterPick) {
    save();  // primera vez, sin tiempo que aplicar o aun eligiendo inicial
    return;
  }
  if (mins > 14UL * 24 * 60) mins = 14UL * 24 * 60;  // tope: 2 semanas

  for (uint32_t i = 0; i < mins; i++) {
    // un huevo no avanza con la placa apagada: se incuba (y se ve nacer)
    // solo encendida
    if (isEgg()) break;
    ageMinutes++;
    if (sleeping) {  // descanso: baja lento y con suelo, igual que en vivo
      energy = clamp100(energy + 6);
      if (ageMinutes % 2 == 0) {
        fullness = dropTo(fullness, 1, 30);
        joy = dropTo(joy, 1, 35);
      }
      if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
      continue;
    }
    fullness = dropTo(fullness, 2, 15);
    energy = dropTo(energy, 1, 15);
    hygiene = dropTo(hygiene, 1, 15);
    joy = dropTo(joy, 1, 15);
  }
  if (!isEgg()) {
    if (!sleeping) {  // durmiendo no ensucia
      uint8_t p = poops + mins / 240;
      poops = p > 3 ? 3 : p;
    }
    // la evolucion NO se aplica offline: queda lista y la dispara el usuario
    // tocando al bicho cuando vuelve (para que vea la transformacion)
  }
  Serial.printf("offline: %u min aplicados (nv.%u)\n", mins, level());
  save();
}

void Pet::update(uint32_t nowMs) {
  // fin de ceremonia: la criatura se va y queda un huevo nuevo
  if (ceremony != CER_NONE && !timeLeft(ceremonyUntil)) {
    // despedida completa: se retira al Santuario en vez de irse para siempre
    if (ceremony == CER_FAREWELL && onRetire && speciesId >= 1) {
      PetRecord r;
      toRecord(r);
      onRetire(r);
    }
    // escapada por abandono: tampoco se pierde, se queda con Nurse El en el
    // Santuario, pero el vinculo y la amistad se resienten
    if (ceremony == CER_RUNAWAY && onRetire && speciesId >= 1) {
      PetRecord r;
      toRecord(r);
      r.bond = 0;
      r.palPts = 0;
      if (r.friendLv) r.friendLv--;
      ranAwaySpecies = speciesId;
      onRetire(r);
    }
    newEgg();
    return;
  }
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
  checkNewMove();
}

// al subir de nivel puede aprender un movimiento: se anuncia con un banner
void Pet::checkNewMove() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint16_t lv = level();
  if (movesLv == 0 || movesLv > lv) { movesLv = lv; return; }  // recien nacido / recargado
  if (lv == movesLv) return;
  int m = newMoveBetween(speciesId, movesLv, lv);
  movesLv = lv;
  if (m >= 0) {
    learnedMove = m;
    learnedUntil = millis() + 6000;
    if (!sleeping) sfxPlay(SFX_LEVEL);
  }
}

void Pet::tick() {
  if (ceremony != CER_NONE) return;  // el tiempo se detiene en la despedida
  if (starterPick) return;  // la partida no empieza hasta elegir inicial: si el
                            // tiempo corriera aqui, el huevo eclosionaria solo a
                            // los 3 min con la especie sorteada y se perderia la
                            // eleccion del jugador
  ageMinutes++;

  if (isEgg()) return;  // nunca eclosiona sola: espera a que la toques (y se vea nacer)

  // el sueño es descanso: la energia se recupera y las necesidades bajan MUCHO
  // mas lento que despierto y con suelo (amanece pidiendo algo de mimo, no a
  // cero, sin descuidos ni escapadas). despierto: comida -2/min, hig/joy -1/min.
  // El peso aun se quema; la racha de buen cuidado (goodTicks) queda en pausa.
  if (sleeping) {
    energy = clamp100(energy + 6);
    // el abandono sigue contando dormida (5 dias de reloj, no solo despierta)
    if (lowestStat() <= 10 && neglectTicks < RUNAWAY_TICKS) neglectTicks++;
    if (napping && energy >= 100) {  // siesta terminada: vuelve contigo
      sleeping = napping = false;
      pendingSave = true;
      return;
    }
    if (weight > 0 && ageMinutes % 3 == 0) weight--;
    if (ageMinutes % 2 == 0) {                 // ~4x mas lento que despierto
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
    checkMedals();  // aun puede cruzar un nivel por edad mientras duerme
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  // vacaciones: las necesidades no bajan (vuelve como la dejaste)
  if (holiday) {
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  fullness = clamp100(fullness - 2);
  uint8_t energyBefore = energy;
  energy = clamp100(energy - 1);
  // agotada: al cruzar a casi cero se echa una siesta ella sola (y despierta
  // sola con la energia llena). Si la despiertas tu, la respeta y sigue en pie.
  if (energyBefore > 8 && energy <= 8) {
    sleeping = napping = true;
    pendingSave = true;
    return;
  }
  if (fullness > 40 && poops < 3 && random(100) < 15) poops++;

  hygiene = clamp100(hygiene - 1 - 4 * poops);
  // el sobrepeso da pereza: la energia cae el doble
  if (weight > 50) energy = clamp100(energy - 1);
  if (weight > 0 && ageMinutes % 3 == 0) weight--;

  // la disciplina forja la defensa: 12 h seguidas bien cuidado = +1 DEF
  if (lowestStat() >= 40) {
    if (++goodTicks >= 720) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
  } else {
    goodTicks = 0;
  }

  // la alegria baja ~3/min despierto: hay que jugar, pasear y mimar a menudo
  int dJoy = -3;  // ~3 por minuto despierto
  if (fullness < 30) dJoy -= 2;
  if (hygiene < 30) dJoy -= 2;
  if (sick) dJoy -= 1;
  joy = clamp100(joy + dJoy);

  // enfermedad: rara, por suciedad o caca acumulada; nunca es mortal. Se cura
  // con la medicina, o sola si vuelve a estar bien cuidada un rato.
  if (!sick && (hygiene <= 15 || poops >= 3 || fullness <= 10) && random(240) == 0) {
    sick = true;
    pendingSave = true;
  } else if (sick && hygiene >= 80 && fullness >= 60 && random(180) == 0) {
    sick = false;
    pendingSave = true;
  }

  // Descuido: dejar una estadistica por los suelos cuenta como error de
  // cuidado (con enfriamiento para no contar el mismo descuido cada minuto)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= 10 && mistakeCooldown == 0) {
    if (careMistakes < 255) careMistakes++;  // uint8_t: con tope, que no vuelva a 0 (como #48)
    mistakeCooldown = 60;
    if (bond > 1) bond--;  // el descuido enfria el vinculo, pero sin arrasarlo:
                           // a -3 cada 30 min se perdia mucho mas de lo que se
                           // podia ganar en todo un dia y el vinculo se atascaba
  }

  checkMedals();  // la evolucion la dispara el usuario (canEvolveNow + tap), no el tick

  // crecimiento por cuidados (el nivel ya no es la edad):
  //  todo >= 40: +1/min · todo >= 20: +1 cada 2 min · algo en 11-19: nada
  //  algo en rojo (<=10) o enferma: no crece (nunca pierde niveles)
  uint16_t lvBefore = level();
  uint8_t low = lowestStat();
  if (sick || low <= 10) {
    // parada: la consecuencia del descuido es la escapada, no perder lo ganado
  } else if (low >= 40) {
    growth++;
  } else if (low >= 20 && (ageMinutes & 1)) {
    growth++;
  }
  if (level() > lvBefore) sfxPlay(SFX_LEVEL);

  // abandono: 5 dias con algo en rojo y se va a vivir con Nurse El
  // (al Santuario, a salvo; se la puede recuperar). Un rato bien cuidada la salva.
  if (low <= 10) {
    if (neglectTicks < RUNAWAY_TICKS) neglectTicks++;
  } else if (low >= 30) {
    neglectTicks = 0;
  }

  // ciclo completo (forma final + 7 dias): la despedida NO salta sola; queda
  // lista (canFarewellNow) y la dispara el usuario con el boton, para que la vea

  // autoguardado periodico: NO escribir a flash aqui (corre dentro del loop,
  // mientras se anima); solo marcar y dejar que el loop lo vuelque al atenuar
  if (++ticksSinceSave >= 5) pendingSave = true;
}

// vuelca el guardado periodico pendiente (lo llama el loop en un momento sin
// animacion para que el paron de la escritura a flash no se vea)
void Pet::flushSave() {
  if (pendingSave) save();
}

// quedan miembros sin registrar en la linea evolutiva de esta base?
bool Pet::lineHasUnregistered(int16_t base) const {
  int16_t cur = base;
  for (int guard = 0; cur >= 1 && cur <= DEX_COUNT && guard < 6; guard++) {
    if (!isRegistered(cur)) return true;
    const int16_t *opts;
    int nb = dexBranchOpts(cur, &opts);
    if (nb > 0) {  // rama (Eevee, Gloom, Tyrogue...): cuenta cada opcion y su linea
      for (int i = 0; i < nb; i++)
        if (lineHasUnregistered(opts[i])) return true;
      return false;
    }
    cur = DEX_TBL[cur].evolvesTo;
  }
  return false;
}

uint8_t Pet::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= DEX_COUNT) ? DEX_TBL[eggTarget].rarity : R_COMUN;
}

// elige la especie del huevo: tirada de rareza (mejorada por una despedida
// completa, castigada por una escapada) y sesgo hacia lineas incompletas
int16_t Pet::pickEggSpecies() {
  // primera partida: inicial clasico
  if (registeredCount() == 0) {
#ifdef DEX_FIRST_EGG
    return DEX_FIRST_EGG;  // el primer huevo siempre es Bumpy
#else
    return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];
#endif
  }

  uint8_t tier = R_COMUN;
  if (lastEnd != CER_RUNAWAY) {
    bool blessed = (lastEnd == CER_FAREWELL);
    int rare = (blessed ? 45 : 27) + careBonus();
    int leg = (registeredCount() >= 25) ? (blessed ? 10 : 3) + careBonus() / 3 : 0;
    int r = random(100);
    if (r < leg) tier = R_LEGENDARIO;
    else if (r < leg + rare) tier = R_RARO;
  }

  // candidatos del tier con linea incompleta; si no hay, baja de tier;
  // si la pokedex del tier esta completa, vale cualquiera del tier
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      int16_t cand[DEX_COUNT];
      int n = 0;
      for (int16_t d = 1; d <= DEX_COUNT && n < DEX_COUNT; d++) {
        if (DEX_TBL[d].rarity != t) continue;
        if (pass == 0 && !lineHasUnregistered(d)) continue;
        cand[n++] = d;
      }
      if (n > 0) return cand[random(n)];
    }
  }
  return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];  // inalcanzable, por si acaso
}

void Pet::registerSpecies(int16_t dex) {
  if (dex < 1 || dex > DEX_COUNT) return;
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (shiny) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
}

// la racha y el vinculo mejoran el sorteo del huevo (0..~14)
int Pet::careBonus() const {
  int s = streak > 30 ? 30 : streak;
  return s / 3 + bond / 25;
}

// primer cuidado del dia: avanza la racha y afianza el vinculo
void Pet::registerCare() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  // sin reloj, o ya conto hoy. Un dia antes tambien: el reloj iba adelantado, paso la medianoche y
  // al ponerlo en hora volvio a ser ayer; ese dia ya se conto (sin esto la racha volvia a 1)
  if (d == 0 || d == lastCareDay || d + 1 == lastCareDay) return;
  if (lastCareDay == 0 || d == lastCareDay + 1) {
    streak++;
  } else {
    streak = 1;        // hubo un hueco de dias
    lastMilestone = 0;
  }
  lastCareDay = d;
  bondToday = 0;
  if (streak > bestStreak) bestStreak = streak;
  bond = clamp100(bond + 4);
  uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30
              : (streak >= 7)   ? 7   : (streak >= 3)  ? 3 : 0;
  if (ms > lastMilestone) {
    lastMilestone = ms;
    milestoneUntil = millis() + 4500;
  }
  checkMedals();
  save();
}

void Pet::addBond(uint8_t amt) {
  if (bondToday >= 20) return;  // tope diario: el vinculo no se farmea
  bond = clamp100(bond + amt);
  bondToday += amt;
}

void Pet::checkMedals() {
  if (isEgg()) return;
  uint16_t before = medals;
  if (level() >= 10) medals |= MED_LV10;
  if (level() >= 25) medals |= MED_LV25;
  if (level() >= 50) medals |= MED_LV50;
  if (berryKnown) medals |= MED_BERRY;
  if (streak >= 7) medals |= MED_STREAK7;
  if (bond >= 100) medals |= MED_BOND;
  if (DEX_TBL[speciesId].evolvesTo == 0) medals |= MED_FINAL;
  if (weight == 0 && level() >= 5 && careMistakes == 0) medals |= MED_FIT;
  if (winStreak >= 3) medals |= MED_BATTLE;
  if (petBestWave >= 10) medals |= MED_ADVENTURE;
  uint16_t gained = medals & ~before;
  if (gained) {
    for (uint16_t m = gained; m; m &= (m - 1)) totalMedals++;
    newMedal = gained;
    medalUntil = millis() + 4000;
    if (!sleeping) sfxPlay(SFX_MEDAL);
    save();
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint16_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t Pet::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t Pet::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t Pet::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

uint16_t Pet::registeredCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= DEX_COUNT; i++)
    if (isRegistered(i)) n++;
  return n;
}

// forma final que ya cumplio su ciclo (7 dias): lista para despedirse. La
// despedida la dispara el usuario con el boton (no salta sola, para que la vea)
bool Pet::canFarewellNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE &&
         DEX_TBL[speciesId].evolvesTo == 0 && ageMinutes >= FAREWELL_AGE_MIN;
}

// abandono total durante 1h: lista para escaparse. La dispara el usuario con el
// boton (final triste); cuidarla un solo tick la salva (neglectTicks se resetea)
bool Pet::canRunawayNow() const {
  return !isEgg() && !sleeping && !holiday && ceremony == CER_NONE && neglectTicks >= RUNAWAY_TICKS;
}

void Pet::startFarewell() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // corazones durante toda la despedida
  sfxPlay(SFX_BYE);
  save();
}

void Pet::startRunaway() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RUNAWAY;
  ceremony = CER_RUNAWAY;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::release() {
  if (isEgg() || ceremony != CER_NONE) return;
  lastEnd = CER_RELEASE;
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::hatch() {
  speciesId = eggTarget;
  shiny = eggShiny;
  // genes del individuo: 90-110% por stat (cada crianza es unica)
  geneAtk = 90 + random(21);
  geneDef = 90 + random(21);
  geneSpe = 90 + random(21);
  trAtk = trDef = trSpe = 0;
  berryKnown = false;
  bond = 0;          // vinculo, medallas y nombre son del individuo
  bondToday = 0;
  medals = 0;
  newMedal = 0;
  xpBonus = 0;       // la XP de combate y la mejor oleada tambien son del individuo
  petBestWave = 0;
  learnedMove = -1;
  movesLv = 0;
  nick[0] = 0;
  trait = (uint8_t)random(TRAIT_COUNT);
  bornDay = today();
  rollPersonality();
  // el primero de todos (Bumpy) lleva la cinta de fundador para siempre
  recFlags = registeredCount() == 0 ? PR_FOUNDER : 0;
  registerSpecies(speciesId);  // criado = registrado en la pokedex
  // nace con las necesidades llenas: empieza de cero contigo delante
  fullness = joy = hygiene = 90;
  energy = 100;
  poops = 0;
  sick = false;
  neglectTicks = 0;
  careMistakes = 0;
  checkMedals();     // por si nace ya en forma final (legendario)
  sfxPlay(SFX_HATCH);
  save();
}

// ¿se dan ya las condiciones para evolucionar? Cada descuido retrasa la
// evolucion 1 nivel, y ademas tiene que estar bien cuidado en ese momento
// (ninguna estadistica por debajo de 40). NO evoluciona sola: la dispara el
// usuario tocando al bicho (evolve()), para que vea la transformacion.
bool Pet::canEvolveNow() const {
  if (isEgg() || sleeping || ceremony != CER_NONE) return false;
  const DexEntry &d = DEX_TBL[speciesId];
  if (d.evolvesTo == 0) return false;
  return level() >= (uint16_t)d.evolveLevel + careMistakes && lowestStat() >= 40;
}

void Pet::evolve() {
  if (!canEvolveNow()) return;
  const DexEntry &d = DEX_TBL[speciesId];
  prevSpeciesId = speciesId;
  int16_t next = d.evolvesTo;
  const int16_t *branch;
  int nb = dexBranchOpts(speciesId, &branch);
  if (nb > 0) {
    // rama (Eevee, Gloom, Poliwhirl, Slowpoke, Tyrogue): prefiere la que falte
    int16_t opts[DEX_BRANCH_MAX];
    int n = 0;
    for (int i = 0; i < nb; i++)
      if (!isRegistered(branch[i])) opts[n++] = branch[i];
    next = n > 0 ? opts[random(n)] : branch[random(nb)];
  }
  speciesId = next;
  growthFloor = growth;  // el descuido ya no puede bajarla de este nivel
  registerSpecies(speciesId);
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  save();
}

void Pet::feed() {
  feedBerry(0);
}

void Pet::feedBerry(uint8_t color) {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  if (lovesBerry(color)) {
    fullness = clamp100(fullness + 35);
    joy = clamp100(joy + 10);
    heartUntil = millis() + HEART_MS;  // "le encanta!"
    berryKnown = true;                 // descubierto: se muestra en la ficha
    addBond(2);
  } else {
    fullness = clamp100(fullness + 25);
  }
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedCandy() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  fullness = clamp100(fullness + 10);
  joy = clamp100(joy + 12);
  weight = clamp100(weight + 12);  // las chuches pasan factura
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedDonut() {
  if (!lovesDonuts()) { feedCandy(); return; }  // solo la linea de Bumpy los adora
  if (ceremony != CER_NONE || sleeping) return;
  fullness = clamp100(fullness + 30);
  joy = clamp100(joy + 30);
  weight = clamp100(weight + 6);   // un capricho, pero menos que una chuche
  eatUntil = millis() + EAT_ANIM_MS;
  heartUntil = millis() + EAT_ANIM_MS + HEART_MS;
  donutUntil = millis() + EAT_ANIM_MS + HEART_MS;
  addBond(3);
  registerCare();
  save();
}

// memoria: cada ronda superada concentra (entrena la DEF)
uint8_t Pet::memoryResult(uint16_t rounds) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  uint8_t gain = rounds / 2;
  if (gain > 15) gain = 15;
  uint8_t antes = trDef;
  uint16_t v = (uint16_t)trDef + gain;
  trDef = v > 100 ? 100 : (uint8_t)v;
  gain = trDef - antes;
  joy = clamp100(joy + 5 + (rounds > 10 ? 25 : rounds * 2));
  energy = dropTo(energy, 6, 5);
  if (rounds >= 5) heartUntil = millis() + HEART_MS;
  if (rounds > memHi) memHi = rounds;
  addBond(2);
  registerCare();
  save();
  return gain;
}

void Pet::addXp(uint32_t minutes) {
  if (isEgg()) return;
  xpBonus += minutes;
  if (xpBonus > 7UL * 24 * 60) xpBonus = 7UL * 24 * 60;  // tope: una semana de XP extra
  checkMedals();
}

bool Pet::canDailyBattle() const {
  if (isEgg() || sleeping || ceremony != CER_NONE || tooTiredToBattle()) return false;
  uint32_t d = today();
  return d == 0 || d != lastBattleDay;  // sin reloj no hay limite diario
}

void Pet::dailyBattleResult(bool won) {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  // la racha es de dias seguidos ganando: un dia sin combatir la rompe
  if (d && lastBattleDay && d != lastBattleDay + 1 && d != lastBattleDay) winStreak = 0;
  if (d) lastBattleDay = d;
  energy = dropTo(energy, 10, 5);
  if (won) {
    winStreak++;
    if (winStreak > bestWinStreak) bestWinStreak = winStreak;
    battleWins++;
    joy = clamp100(joy + 20);
    heartUntil = millis() + HEART_MS;
    addBond(4);
    addXp(60);  // una hora de XP
  } else {
    winStreak = 0;
    joy = clamp100(joy + 5);  // ha sido divertido igualmente
  }
  registerCare();
  checkMedals();
  save();
}

void Pet::startAdventure() {
  energy = dropTo(energy, 15, 5);
  save();
}

void Pet::adventureResult(uint16_t wavesCleared) {
  if (isEgg() || ceremony != CER_NONE) return;
  if (wavesCleared > advBest) advBest = wavesCleared;
  if (wavesCleared > petBestWave) petBestWave = wavesCleared;
  joy = clamp100(joy + 5 + (wavesCleared > 15 ? 35 : wavesCleared * 2));
  if (wavesCleared >= 3) heartUntil = millis() + HEART_MS;
  addBond(3);
  addXp((uint32_t)wavesCleared * 10);  // 10 min de XP por oleada
  registerCare();
  checkMedals();
  save();
}

void Pet::playResult(uint16_t fullScore) {
  if (ceremony != CER_NONE || isEgg()) return;
  // el record guarda la puntuacion entera; las recompensas, topadas a 255 como antes (#48)
  uint8_t score = fullScore > 255 ? 255 : (uint8_t)fullScore;
  uint8_t v = trSpe + score / 5;  // jugar entrena la velocidad
  trSpe = v > 100 ? 100 : v;
  joy = clamp100(joy + 5 + (score > 15 ? 30 : score * 2));
  energy = dropTo(energy, 10 + score / 2, 5);
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - score * 2;  // el ejercicio quema peso
  weight = burn > 0 ? burn : 0;
  if (score >= 5) heartUntil = millis() + HEART_MS;
  if (fullScore > gameHi) gameHi = fullScore;  // nuevo record
  addBond(2);
  registerCare();
  save();
}

// saco de entrenamiento: los golpes entrenan la fuerza. Devuelve la subida.
uint8_t Pet::trainStrength(uint16_t hits) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  uint8_t gain = hits / 4;          // ~4 golpes = 1 punto de entrenamiento
  if (gain > 18) gain = 18;         // tope por sesion: la FUE se forja a fuego lento
  uint8_t antes = trAtk;
  uint16_t v = (uint16_t)trAtk + gain;
  trAtk = v > 100 ? 100 : (uint8_t)v;
  gain = trAtk - antes;             // lo que de verdad entro: al topar en 100 la
                                    // pantalla anunciaba +18 aunque cupieran menos
  energy = dropTo(energy, 12, 5);   // cansa
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - hits / 3;  // tambien quema peso
  weight = burn > 0 ? burn : 0;
  joy = clamp100(joy + 6);
  if (hits >= 20) heartUntil = millis() + HEART_MS;
  if (hits > strHi) strHi = hits;   // record de golpes
  addBond(2);
  registerCare();
  save();
  return gain;
}

void Pet::play() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 25);
  energy = clamp100(energy - 10);
  fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::toggleLight() {
  if (ceremony != CER_NONE) return;
  if (isEgg()) return;
  sleeping = !sleeping;
  napping = false;  // la apagaste tu: duerme hasta que la despiertes
  save();
}

void Pet::clean() {
  if (ceremony != CER_NONE) return;
  poops = 0;
  hygiene = 100;
  addBond(1);
  registerCare();
  save();
}

void Pet::caress() {
  if (ceremony != CER_NONE) return;
  if (isEgg() || sleeping) return;
  // comparte la ventana de las caricias: unos pocos mimos alegran, tocarle sin
  // parar ya solo da corazones (antes cada toque eran +5 y la barra no bajaba)
  uint32_t now = millis();
  if (!strokeWinOn || now - strokeWinAt > 600000UL) { strokeWinOn = true; strokeWinAt = now; strokeWinN = 0; }
  if (strokeWinN < 6) {
    strokeWinN += 2;
    joy = clamp100(joy + 5);
  }
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

void Pet::eggTap() {
  if (!isEgg()) return;
  if (++eggTaps >= 3) hatch();
  else save();
}

PetMood Pet::mood() const {
  if (sleeping) return MOOD_SLEEPING;
  if (eating()) return MOOD_EATING;
  if (sick || lowestStat() < 25) return MOOD_SAD;
  return MOOD_HAPPY;
}

void Pet::save() {
  ticksSinceSave = 0;
  pendingSave = false;
  prefs.putUChar("full", fullness);
  prefs.putUChar("joy", joy);
  prefs.putUChar("ene", energy);
  prefs.putUChar("hyg", hygiene);
  prefs.putUChar("poop", poops);
  prefs.putUChar("wgt", weight);
  prefs.putUChar("gatk", geneAtk);
  prefs.putUChar("gdef", geneDef);
  prefs.putUChar("gspe", geneSpe);
  prefs.putUChar("tatk", trAtk);
  prefs.putUChar("tdef", trDef);
  prefs.putUChar("tspe", trSpe);
  prefs.putBool("bk", berryKnown);
  prefs.putBool("shy", shiny);
  prefs.putBool("eshy", eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.putUInt("age", ageMinutes);
  prefs.putUInt("grw", growth);
  prefs.putUInt("gfl", growthFloor);
  prefs.putShort("ran", ranAwaySpecies);
  prefs.putShort("dexn", speciesId);
  prefs.putShort("eggT2", eggTarget);
  prefs.putUChar("crack", eggTaps);
  prefs.putUChar("mist", careMistakes);
  prefs.putBool("sleep", sleeping);
  prefs.putBool("nap", napping);
  prefs.putUShort("ngl", neglectTicks);
  prefs.putUChar("lend", lastEnd);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  prefs.putBytes("dexreg", dexReg, sizeof(dexReg));
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", bond);
  prefs.putUShort("medal", medals);
  prefs.putUShort("tmedal", totalMedals);
  prefs.putUShort("mstone", lastMilestone);
  prefs.putUShort("ghi", gameHi);
  prefs.putUShort("shi", strHi);
  prefs.putUShort("mhi", memHi);
  prefs.putUInt("xpb", xpBonus);
  prefs.putUShort("wstk", winStreak);
  prefs.putUShort("bwstk", bestWinStreak);
  prefs.putUShort("bwin", battleWins);
  prefs.putUInt("bday", lastBattleDay);
  prefs.putUShort("advb", advBest);
  prefs.putUShort("pbw", petBestWave);
  prefs.putString("nick", nick);
  prefs.putUChar("trait", trait);
  prefs.putUShort("uid", uid);
  prefs.putUShort("advn", adventures);
  prefs.putBytes("intr", interest, sizeof(interest));
  prefs.putUChar("ffood", favFood);
  prefs.putUChar("like", like);
  prefs.putUChar("dlike", dislike);
  prefs.putUChar("frlv", friendLv);
  prefs.putUChar("fspot", favSpot);
  prefs.putUChar("ftoy", favToy);
  prefs.putUChar("trk", tricks);
  prefs.putBytes("trkx", trickXp, sizeof(trickXp));
  prefs.putUShort("bdy", bdayYear);
  prefs.putUChar("fnd", found);
  prefs.putBool("sick", sick);
  prefs.putUChar("rflg", recFlags);
  prefs.putUInt("born", bornDay);
}

void Pet::load() {
  fullness = prefs.getUChar("full", 80);
  joy = prefs.getUChar("joy", 80);
  energy = prefs.getUChar("ene", 80);
  hygiene = prefs.getUChar("hyg", 100);
  poops = prefs.getUChar("poop", 0);
  weight = prefs.getUChar("wgt", 0);
  geneAtk = prefs.getUChar("gatk", 0);
  geneDef = prefs.getUChar("gdef", 0);
  geneSpe = prefs.getUChar("gspe", 0);
  if (geneAtk == 0) {  // mascota anterior a los genes: tirada unica ahora
    geneAtk = 90 + random(21);
    geneDef = 90 + random(21);
    geneSpe = 90 + random(21);
  }
  trAtk = prefs.getUChar("tatk", 0);
  trDef = prefs.getUChar("tdef", 0);
  trSpe = prefs.getUChar("tspe", 0);
  berryKnown = prefs.getBool("bk", false);
  shiny = prefs.getBool("shy", false);
  eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  prefs.getBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  ageMinutes = prefs.getUInt("age", 0);
  growth = prefs.getUInt("grw", ageMinutes);  // partidas antiguas: el nivel que tenian
  growthFloor = prefs.getUInt("gfl", 0);
  ranAwaySpecies = prefs.getShort("ran", 0);
  if (prefs.isKey("dexn")) {
    speciesId = prefs.getShort("dexn", -1);
    eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migracion desde la version con indices de flash (0-8)
    static const uint8_t OLD2DEX[9] = { 4, 5, 6, 1, 2, 3, 7, 8, 9 };
    int8_t old = prefs.getChar("spec", -1);
    speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  eggTaps = prefs.getUChar("crack", 0);
  careMistakes = prefs.getUChar("mist", 0);
  sleeping = prefs.getBool("sleep", false);
  napping = prefs.getBool("nap", false);
  neglectTicks = prefs.getUShort("ngl", 0);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  prefs.getBytes("dexreg", dexReg, sizeof(dexReg));
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  bond = prefs.getUChar("bond", 0);
  medals = prefs.getUShort("medal", 0);
  totalMedals = prefs.getUShort("tmedal", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  gameHi = prefs.getUShort("ghi", 0);
  strHi = prefs.getUShort("shi", 0);
  memHi = prefs.getUShort("mhi", 0);
  xpBonus = prefs.getUInt("xpb", 0);
  winStreak = prefs.getUShort("wstk", 0);
  bestWinStreak = prefs.getUShort("bwstk", 0);
  battleWins = prefs.getUShort("bwin", 0);
  lastBattleDay = prefs.getUInt("bday", 0);
  advBest = prefs.getUShort("advb", 0);
  petBestWave = prefs.getUShort("pbw", 0);
  prefs.getString("nick", nick, sizeof(nick));
  uid = prefs.getUShort("uid", 0);
  adventures = prefs.getUShort("advn", 0);
  if (prefs.isKey("intr")) prefs.getBytes("intr", interest, sizeof(interest));
  favFood = prefs.getUChar("ffood", 0);
  like = prefs.getUChar("like", 0);
  dislike = prefs.getUChar("dlike", 0);
  friendLv = prefs.getUChar("frlv", 0);
  favSpot = prefs.getUChar("fspot", 0);
  favToy = prefs.getUChar("ftoy", 0);
  tricks = prefs.getUChar("trk", 0);
  if (prefs.isKey("trkx")) prefs.getBytes("trkx", trickXp, sizeof(trickXp));
  bdayYear = prefs.getUShort("bdy", 0);
  found = prefs.getUChar("fnd", 0);
  sick = prefs.getBool("sick", false);
  if (!uid && speciesId >= 1) rollPersonality();  // guardado anterior a la compañia
  if (prefs.isKey("trait")) {
    trait = prefs.getUChar("trait", 0);
    recFlags = prefs.getUChar("rflg", 0);
    bornDay = prefs.getUInt("born", 0);
  } else if (speciesId >= 1) {
    // guardado anterior a la Navidad: el compañero actual es el fundador
    trait = (uint8_t)random(TRAIT_COUNT);
    recFlags = PR_FOUNDER;
  }
  // siembra: la mascota actual cuenta como criada (guardados antiguos)
  if (speciesId >= 1) registerSpecies(speciesId);
}

// ---------- coleccion (Santuario) ----------
void Pet::toRecord(PetRecord &r) const {
  r = PetRecord();
  r.species = speciesId;
  r.flags = recFlags & ~PR_NEW;
  if (shiny) r.flags |= PR_SHINY;
  if (berryKnown) r.flags |= PR_BERRY;
  r.trait = trait;
  r.geneAtk = geneAtk; r.geneDef = geneDef; r.geneSpe = geneSpe;
  r.trAtk = trAtk; r.trDef = trDef; r.trSpe = trSpe;
  r.bond = bond;
  r.weight = weight;
  r.careMistakes = careMistakes;
  r.medals = medals;
  r.petBestWave = petBestWave;
  r.ageMinutes = ageMinutes;
  r.growth = growth;
  r.growthFloor = growthFloor;
  r.xpBonus = xpBonus;
  r.bornDay = bornDay;
  r.uid = uid;
  r.adventures = adventures;
  memcpy(r.interest, interest, sizeof(interest));
  r.favFood = favFood;
  r.like = like;
  r.dislike = dislike;
  r.friendLv = friendLv;
  r.favSpot = favSpot;
  r.favToy = favToy;
  r.tricks = tricks;
  memcpy(r.trickXp, trickXp, sizeof(trickXp));
  r.bdayYear = bdayYear;
  r.found = found;
  strncpy(r.nick, nick, sizeof(r.nick) - 1);
  r.nick[sizeof(r.nick) - 1] = 0;
}

void Pet::fromRecord(const PetRecord &r) {
  ceremony = CER_NONE;
  neglectTicks = 0;
  goodTicks = 0;
  mistakeCooldown = 0;
  speciesId = r.species;
  prevSpeciesId = -1;
  shiny = r.flags & PR_SHINY;
  berryKnown = r.flags & PR_BERRY;
  recFlags = r.flags & PR_FOUNDER;
  trait = r.trait;
  geneAtk = r.geneAtk; geneDef = r.geneDef; geneSpe = r.geneSpe;
  trAtk = r.trAtk; trDef = r.trDef; trSpe = r.trSpe;
  bond = r.bond;
  bondToday = 0;
  weight = r.weight;
  careMistakes = r.careMistakes;
  medals = r.medals;
  newMedal = 0;
  petBestWave = r.petBestWave;
  ageMinutes = r.ageMinutes;
  growth = recGrowth(r);
  growthFloor = r.growth == 0xFFFFFFFFUL ? 0 : r.growthFloor;
  xpBonus = r.xpBonus;
  bornDay = r.bornDay;
  uid = r.uid;
  adventures = r.adventures;
  memcpy(interest, r.interest, sizeof(interest));
  favFood = r.favFood;
  like = r.like;
  dislike = r.dislike;
  friendLv = r.friendLv;
  favSpot = r.favSpot;
  favToy = r.favToy;
  tricks = r.tricks;
  memcpy(trickXp, r.trickXp, sizeof(trickXp));
  bdayYear = r.bdayYear;
  found = r.found;
  sick = false;  // en el Santuario la cuidan: vuelve sana
  if (!uid) rollPersonality();
  memcpy(nick, r.nick, sizeof(nick));
  nick[sizeof(nick) - 1] = 0;
  // vuelve descansado y contento del Santuario
  fullness = 80;
  joy = 90;
  energy = 80;
  hygiene = 100;
  poops = 0;
  sleeping = false;
  eggTaps = 0;
  evoDeclinedLv = 0;
  farDeclinedAge = ageMinutes + 1440;  // no ofrece despedirse nada mas volver
  learnedMove = -1;
  movesLv = 0;
  registerSpecies(speciesId);
  save();
}

void Pet::registerHatched(int16_t dex, bool sh) {
  if (dex < 1 || dex > DEX_COUNT) return;
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (sh) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  save();
}

void Pet::applyBoost(int8_t dFull, int8_t dJoy, int8_t dEne, int8_t dHyg) {
  if (isEgg() || ceremony != CER_NONE) return;
  auto add = [](uint8_t &v, int8_t d) {
    int n = (int)v + d;
    v = (uint8_t)(n < 0 ? 0 : n > 100 ? 100 : n);
  };
  add(fullness, dFull);
  add(joy, dJoy);
  add(energy, dEne);
  add(hygiene, dHyg);
  if (dHyg >= 100) poops = 0;
  heartUntil = millis() + HEART_MS;
  addBond(1);
  pendingSave = true;  // se vuelca al atenuar: jugando se llama a menudo y la flash congela
}

// gustos del individuo (las listas de nombres estan en finch.h)
void Pet::rollPersonality() {
  uid = (uint16_t)(1 + random(65535));
  adventures = 0;
  memset(interest, 0, sizeof(interest));
  interest[random(6)] = 1;  // nace con una pequeña inclinacion
  favFood = (uint8_t)random(8);
  like = (uint8_t)random(10);
  dislike = (uint8_t)random(8);
  friendLv = 0;
  favSpot = (uint8_t)random(3);
  favToy = (uint8_t)random(4);
  tricks = 0;
  memset(trickXp, 0, sizeof(trickXp));
  bdayYear = 0;
  found = 0;
  sick = false;
}

void Pet::giveMedicine() {
  if (isEgg() || ceremony != CER_NONE) return;
  sick = false;
  joy = clamp100(joy + 5);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
  save();
}

// una pasada del dedo; las del sitio favorito valen mas (el tope diario del
// vinculo lo pone addBond)
void Pet::strokePet(bool favourite) {
  if (ceremony != CER_NONE || isEgg() || sleeping) return;
  // las primeras 6 pasadas de cada 10 min alegran; luego solo corazones (los
  // mimos no sustituyen a jugar, pasear o comer)
  uint32_t now = millis();
  if (!strokeWinOn || now - strokeWinAt > 600000UL) { strokeWinOn = true; strokeWinAt = now; strokeWinN = 0; }
  if (strokeWinN < 6) {
    strokeWinN++;
    joy = clamp100(joy + (favourite ? 2 : 1));
  }
  heartUntil = millis() + HEART_MS;
  if (favourite || random(3) == 0) addBond(1);
  registerCare();
  pendingSave = true;
}

// la pala: una caca menos (la higiene deja de caer tan deprisa)
void Pet::scoopPoop() {
  if (ceremony != CER_NONE || !poops) return;
  poops--;
  hygiene = clamp100(hygiene + 8);
  registerCare();
  pendingSave = true;
}

// cepillo: algo mas limpio y contento, sin el baño completo
void Pet::brushCoat() {
  if (ceremony != CER_NONE || isEgg()) return;
  hygiene = clamp100(hygiene + 20);
  joy = clamp100(joy + 4);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
  pendingSave = true;
}

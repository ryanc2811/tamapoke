#pragma once
#include <stdint.h>

// GENERADO por tools/gen_moves.py - no editar

#define NUM_TYPES 16
enum : uint8_t { TY_NORMAL, TY_FUEGO, TY_AGUA, TY_PLANTA, TY_ELECTRICO, TY_HIELO, TY_LUCHA, TY_VENENO, TY_TIERRA, TY_ROCA, TY_BICHO, TY_FANTASMA, TY_PSIQUICO, TY_DRAGON, TY_ACERO, TY_SINIESTRO };
enum : uint8_t { MV_DMG = 0, MV_ATK_UP, MV_DEF_UP, MV_FOE_ATK_DN, MV_FOE_DEF_DN, MV_HEAL, MV_DRAIN, MV_SPE_UP, MV_FOE_SPE_DN };

struct MoveDef { const char *name; uint8_t type, power, acc, effect, prio; };
#define NUM_MOVES 90
static const MoveDef MOVE_TBL[NUM_MOVES] = {
  { "Tackle", 0, 40, 100, 0, 0 },  // 0
  { "Growl", 0, 0, 100, 3, 0 },  // 1
  { "Quick Attack", 0, 40, 100, 0, 1 },  // 2
  { "Headbutt", 0, 70, 100, 0, 0 },  // 3
  { "Body Slam", 0, 85, 100, 0, 0 },  // 4
  { "Swords Dance", 0, 0, 100, 1, 0 },  // 5
  { "Hyper Beam", 0, 150, 90, 0, 0 },  // 6
  { "Ember", 1, 40, 100, 0, 0 },  // 7
  { "Flame Wheel", 1, 60, 100, 0, 0 },  // 8
  { "Flamethrower", 1, 90, 100, 0, 0 },  // 9
  { "Fire Blast", 1, 120, 85, 0, 0 },  // 10
  { "Smokescreen", 0, 0, 100, 3, 0 },  // 11
  { "Bubble", 2, 40, 100, 0, 0 },  // 12
  { "Bubble Beam", 2, 65, 100, 0, 0 },  // 13
  { "Surf", 2, 90, 100, 0, 0 },  // 14
  { "Hydro Pump", 2, 120, 80, 0, 0 },  // 15
  { "Withdraw", 0, 0, 100, 2, 0 },  // 16
  { "Absorb", 3, 40, 100, 6, 0 },  // 17
  { "Razor Leaf", 3, 55, 95, 0, 0 },  // 18
  { "Giga Drain", 3, 75, 100, 6, 0 },  // 19
  { "Solar Beam", 3, 120, 100, 0, 0 },  // 20
  { "Synthesis", 0, 0, 100, 5, 0 },  // 21
  { "Thunder Shock", 4, 40, 100, 0, 0 },  // 22
  { "Spark", 4, 65, 100, 0, 0 },  // 23
  { "Thunderbolt", 4, 90, 100, 0, 0 },  // 24
  { "Thunder", 4, 120, 70, 0, 0 },  // 25
  { "Agility", 0, 0, 100, 7, 0 },  // 26
  { "Powder Snow", 5, 40, 100, 0, 0 },  // 27
  { "Icy Wind", 5, 55, 95, 0, 0 },  // 28
  { "Ice Beam", 5, 90, 100, 0, 0 },  // 29
  { "Blizzard", 5, 120, 70, 0, 0 },  // 30
  { "Mist", 0, 0, 100, 2, 0 },  // 31
  { "Karate Chop", 6, 50, 100, 0, 0 },  // 32
  { "Rolling Kick", 6, 60, 90, 0, 0 },  // 33
  { "Submission", 6, 85, 80, 0, 0 },  // 34
  { "Cross Chop", 6, 100, 80, 0, 0 },  // 35
  { "Bulk Up", 0, 0, 100, 1, 0 },  // 36
  { "Acid", 7, 40, 100, 0, 0 },  // 37
  { "Sludge", 7, 65, 100, 0, 0 },  // 38
  { "Sludge Bomb", 7, 90, 100, 0, 0 },  // 39
  { "Gunk Shot", 7, 120, 80, 0, 0 },  // 40
  { "Acid Armor", 0, 0, 100, 2, 0 },  // 41
  { "Mud-Slap", 8, 40, 100, 0, 0 },  // 42
  { "Bone Club", 8, 65, 85, 0, 0 },  // 43
  { "Dig", 8, 80, 100, 0, 0 },  // 44
  { "Earthquake", 8, 100, 100, 0, 0 },  // 45
  { "Sand Attack", 0, 0, 100, 3, 0 },  // 46
  { "Rock Throw", 9, 50, 90, 0, 0 },  // 47
  { "Rollout", 9, 60, 90, 0, 0 },  // 48
  { "Rock Slide", 9, 75, 90, 0, 0 },  // 49
  { "Stone Edge", 9, 100, 80, 0, 0 },  // 50
  { "Harden", 0, 0, 100, 2, 0 },  // 51
  { "Leech Life", 10, 40, 100, 6, 0 },  // 52
  { "Pin Missile", 10, 60, 95, 0, 0 },  // 53
  { "Signal Beam", 10, 75, 100, 0, 0 },  // 54
  { "Megahorn", 10, 120, 85, 0, 0 },  // 55
  { "String Shot", 0, 0, 100, 8, 0 },  // 56
  { "Lick", 11, 40, 100, 0, 0 },  // 57
  { "Night Shade", 11, 60, 100, 0, 0 },  // 58
  { "Shadow Ball", 11, 80, 100, 0, 0 },  // 59
  { "Phantom Force", 11, 100, 100, 0, 0 },  // 60
  { "Scary Face", 0, 0, 100, 8, 0 },  // 61
  { "Confusion", 12, 50, 100, 0, 0 },  // 62
  { "Psybeam", 12, 65, 100, 0, 0 },  // 63
  { "Psychic", 12, 90, 100, 0, 0 },  // 64
  { "Future Sight", 12, 120, 90, 0, 0 },  // 65
  { "Recover", 0, 0, 100, 5, 0 },  // 66
  { "Twister", 13, 40, 100, 0, 0 },  // 67
  { "Dragon Breath", 13, 60, 100, 0, 0 },  // 68
  { "Dragon Claw", 13, 80, 100, 0, 0 },  // 69
  { "Outrage", 13, 120, 90, 0, 0 },  // 70
  { "Dragon Dance", 0, 0, 100, 1, 0 },  // 71
  { "Metal Claw", 14, 50, 95, 0, 0 },  // 72
  { "Steel Wing", 14, 70, 90, 0, 0 },  // 73
  { "Iron Head", 14, 80, 100, 0, 0 },  // 74
  { "Meteor Mash", 14, 100, 90, 0, 0 },  // 75
  { "Iron Defense", 0, 0, 100, 2, 0 },  // 76
  { "Pursuit", 15, 40, 100, 0, 0 },  // 77
  { "Bite", 15, 60, 100, 0, 0 },  // 78
  { "Crunch", 15, 80, 100, 0, 0 },  // 79
  { "Dark Pulse", 15, 100, 100, 0, 0 },  // 80
  { "Leer", 0, 0, 100, 4, 0 },  // 81
  { "Fluff Tackle", 0, 40, 100, 0, 0 },  // 82
  { "Cozy Ember", 1, 40, 100, 0, 0 },  // 83
  { "Wool Guard", 0, 0, 100, 2, 0 },  // 84
  { "Cotton Flare", 1, 65, 100, 0, 0 },  // 85
  { "Sweet Donut", 0, 0, 100, 5, 0 },  // 86
  { "Ram Charge", 0, 80, 95, 0, 0 },  // 87
  { "Blazing Ram", 1, 100, 90, 0, 0 },  // 88
  { "Inferno Stampede", 1, 130, 85, 0, 0 },  // 89
};

// eficacia [atacante][defensor]: 0 inmune, 1 = x0.5, 2 = x1, 4 = x2
static const uint8_t TYPE_EFF[NUM_TYPES][NUM_TYPES] = {
  { 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 0, 2, 2, 1, 2 },
  { 2, 1, 1, 4, 2, 4, 2, 2, 2, 1, 4, 2, 2, 1, 4, 2 },
  { 2, 4, 1, 1, 2, 2, 2, 2, 4, 4, 2, 2, 2, 1, 2, 2 },
  { 2, 1, 4, 1, 2, 2, 2, 1, 4, 4, 1, 2, 2, 1, 1, 2 },
  { 2, 2, 4, 1, 1, 2, 2, 2, 0, 2, 2, 2, 2, 1, 2, 2 },
  { 2, 1, 1, 4, 2, 1, 2, 2, 4, 2, 2, 2, 2, 4, 1, 2 },
  { 4, 2, 2, 2, 2, 4, 2, 1, 2, 4, 1, 0, 1, 2, 4, 4 },
  { 2, 2, 2, 4, 2, 2, 2, 1, 1, 1, 2, 1, 2, 2, 0, 2 },
  { 2, 4, 2, 1, 4, 2, 2, 4, 2, 4, 1, 2, 2, 2, 4, 2 },
  { 2, 4, 2, 2, 2, 4, 1, 2, 1, 2, 4, 2, 2, 2, 1, 2 },
  { 2, 1, 2, 4, 2, 2, 1, 1, 2, 2, 2, 1, 4, 2, 1, 4 },
  { 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 2, 1, 1 },
  { 2, 2, 2, 2, 2, 2, 4, 4, 2, 2, 2, 2, 1, 2, 1, 0 },
  { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 1, 2 },
  { 2, 1, 1, 2, 1, 4, 2, 2, 2, 4, 2, 2, 2, 2, 1, 2 },
  { 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 4, 4, 2, 1, 1 },
};

// color de cada tipo (botones de movimiento)
static const uint16_t TYPE_COL[NUM_TYPES] = { 0x8C4D, 0xEA87, 0x4C98, 0x3C49, 0xBCA1, 0x4DB8, 0xA2A5, 0x8A73, 0xB447, 0x9407, 0x7CC4, 0x6AD3, 0xD28F, 0x5A98, 0x8CB4, 0x5A47 };

struct LearnDef { uint8_t level, move; };
static const LearnDef LEARN_NORMAL[] = { { 1, 0 }, { 1, 1 }, { 8, 2 }, { 18, 3 }, { 30, 4 }, { 38, 5 }, { 50, 6 } };
static const LearnDef LEARN_FUEGO[] = { { 1, 0 }, { 1, 1 }, { 1, 7 }, { 10, 11 }, { 14, 8 }, { 20, 3 }, { 28, 9 }, { 44, 10 } };
static const LearnDef LEARN_AGUA[] = { { 1, 0 }, { 1, 1 }, { 1, 12 }, { 10, 16 }, { 14, 13 }, { 20, 3 }, { 28, 14 }, { 44, 15 } };
static const LearnDef LEARN_PLANTA[] = { { 1, 0 }, { 1, 1 }, { 1, 17 }, { 14, 18 }, { 20, 3 }, { 22, 21 }, { 28, 19 }, { 44, 20 } };
static const LearnDef LEARN_ELECTRICO[] = { { 1, 0 }, { 1, 1 }, { 1, 22 }, { 14, 23 }, { 20, 3 }, { 22, 26 }, { 28, 24 }, { 44, 25 } };
static const LearnDef LEARN_HIELO[] = { { 1, 0 }, { 1, 1 }, { 1, 27 }, { 10, 31 }, { 14, 28 }, { 20, 3 }, { 28, 29 }, { 44, 30 } };
static const LearnDef LEARN_LUCHA[] = { { 1, 0 }, { 1, 1 }, { 1, 32 }, { 14, 33 }, { 20, 3 }, { 22, 36 }, { 28, 34 }, { 44, 35 } };
static const LearnDef LEARN_VENENO[] = { { 1, 0 }, { 1, 1 }, { 1, 37 }, { 14, 38 }, { 20, 3 }, { 22, 41 }, { 28, 39 }, { 44, 40 } };
static const LearnDef LEARN_TIERRA[] = { { 1, 0 }, { 1, 1 }, { 1, 42 }, { 10, 46 }, { 14, 43 }, { 20, 3 }, { 28, 44 }, { 44, 45 } };
static const LearnDef LEARN_ROCA[] = { { 1, 0 }, { 1, 1 }, { 1, 47 }, { 10, 51 }, { 14, 48 }, { 20, 3 }, { 28, 49 }, { 44, 50 } };
static const LearnDef LEARN_BICHO[] = { { 1, 0 }, { 1, 1 }, { 1, 52 }, { 10, 56 }, { 14, 53 }, { 20, 3 }, { 28, 54 }, { 44, 55 } };
static const LearnDef LEARN_FANTASMA[] = { { 1, 0 }, { 1, 1 }, { 1, 57 }, { 10, 61 }, { 14, 58 }, { 20, 3 }, { 28, 59 }, { 44, 60 } };
static const LearnDef LEARN_PSIQUICO[] = { { 1, 0 }, { 1, 1 }, { 1, 62 }, { 14, 63 }, { 20, 3 }, { 22, 66 }, { 28, 64 }, { 44, 65 } };
static const LearnDef LEARN_DRAGON[] = { { 1, 0 }, { 1, 1 }, { 1, 67 }, { 14, 68 }, { 20, 3 }, { 28, 69 }, { 34, 71 }, { 44, 70 } };
static const LearnDef LEARN_ACERO[] = { { 1, 0 }, { 1, 1 }, { 1, 72 }, { 10, 76 }, { 14, 73 }, { 20, 3 }, { 28, 74 }, { 44, 75 } };
static const LearnDef LEARN_SINIESTRO[] = { { 1, 0 }, { 1, 1 }, { 1, 77 }, { 10, 81 }, { 14, 78 }, { 20, 3 }, { 28, 79 }, { 44, 80 } };
static const LearnDef LEARN_BUMPY[] = { { 1, 82 }, { 1, 1 }, { 1, 83 }, { 8, 84 }, { 16, 85 }, { 22, 86 }, { 30, 87 }, { 36, 88 }, { 48, 89 } };
static const LearnDef *const LEARN_TYPE_TBL[NUM_TYPES] = { LEARN_NORMAL, LEARN_FUEGO, LEARN_AGUA, LEARN_PLANTA, LEARN_ELECTRICO, LEARN_HIELO, LEARN_LUCHA, LEARN_VENENO, LEARN_TIERRA, LEARN_ROCA, LEARN_BICHO, LEARN_FANTASMA, LEARN_PSIQUICO, LEARN_DRAGON, LEARN_ACERO, LEARN_SINIESTRO };
static const uint8_t LEARN_TYPE_N[NUM_TYPES] = { 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 };
#define LEARN_BUMPY_N 9

static const uint8_t DEX_TYPE[255] = {
  0, 3, 3, 3, 1, 1, 1, 2, 2, 2, 10, 10, 10, 10, 10, 10, 0, 0, 0, 0, 0,
  0, 0, 7, 7, 4, 4, 8, 8, 7, 7, 7, 7, 7, 7, 0, 0, 1, 1, 0, 0,
  7, 7, 3, 3, 3, 10, 10, 10, 10, 8, 8, 0, 0, 2, 2, 6, 6, 1, 1, 2,
  2, 2, 12, 12, 12, 6, 6, 6, 3, 3, 3, 2, 2, 9, 9, 9, 1, 1, 2, 2,
  4, 4, 0, 0, 0, 2, 2, 7, 7, 2, 2, 11, 11, 11, 9, 12, 12, 2, 2, 4,
  4, 3, 3, 8, 8, 6, 6, 0, 7, 7, 8, 8, 0, 3, 0, 2, 2, 2, 2, 2,
  2, 12, 10, 5, 4, 1, 10, 0, 2, 2, 2, 0, 0, 2, 4, 1, 0, 9, 9, 9,
  9, 9, 0, 5, 4, 1, 13, 13, 13, 12, 12, 3, 3, 3, 1, 1, 1, 2, 2, 2,
  0, 0, 0, 0, 10, 10, 10, 10, 7, 2, 2, 4, 0, 0, 0, 0, 12, 12, 4, 4,
  4, 3, 2, 2, 9, 2, 3, 3, 3, 0, 3, 3, 10, 2, 2, 12, 15, 15, 2, 11,
  12, 12, 0, 10, 10, 0, 8, 14, 0, 0, 2, 10, 10, 10, 15, 0, 0, 1, 1, 5,
  5, 2, 2, 2, 5, 2, 14, 15, 15, 2, 8, 8, 0, 0, 0, 6, 6, 5, 4, 1,
  0, 0, 4, 1, 2, 9, 9, 9, 12, 1, 12, 1, 1, 1,
};
static const uint8_t DEX_MIN_LV[255] = {
  1, 1, 16, 32, 1, 16, 36, 1, 16, 36, 1, 7, 10, 1, 7, 10, 1, 18, 36, 1, 20,
  1, 20, 1, 22, 15, 30, 1, 22, 1, 16, 30, 1, 16, 30, 15, 30, 1, 30, 15, 30,
  1, 22, 1, 21, 36, 1, 24, 1, 31, 1, 26, 1, 28, 1, 33, 1, 28, 1, 30, 1,
  25, 36, 1, 16, 40, 1, 28, 40, 1, 21, 36, 1, 30, 1, 25, 40, 1, 40, 1, 37,
  1, 30, 1, 1, 31, 1, 34, 1, 38, 1, 30, 1, 25, 40, 1, 1, 26, 1, 28, 1,
  30, 1, 30, 1, 28, 20, 20, 1, 1, 35, 1, 42, 1, 1, 1, 1, 32, 1, 33, 1,
  30, 1, 1, 30, 30, 30, 1, 1, 1, 20, 1, 1, 1, 30, 30, 30, 1, 1, 40, 1,
  40, 1, 1, 1, 1, 1, 1, 30, 55, 1, 1, 1, 16, 32, 1, 14, 36, 1, 18, 30,
  1, 15, 1, 20, 1, 18, 1, 22, 35, 1, 27, 1, 1, 1, 1, 15, 1, 25, 1, 15,
  30, 36, 1, 18, 1, 36, 1, 18, 27, 1, 1, 30, 1, 1, 20, 30, 30, 1, 37, 1,
  1, 1, 1, 1, 31, 1, 1, 40, 1, 23, 1, 40, 1, 1, 1, 1, 30, 1, 38, 1,
  33, 1, 1, 25, 1, 1, 1, 1, 24, 40, 1, 25, 40, 1, 1, 1, 20, 1, 1, 1,
  1, 35, 1, 1, 1, 1, 30, 55, 1, 1, 1, 1, 16, 36,
};
#define DEX_CUSTOM_LEARN_FIRST 252  // linea de Bumpy: LEARN_BUMPY

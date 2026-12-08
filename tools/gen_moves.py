#!/usr/bin/env python3
"""Genera moves.h: movimientos, tabla de tipos y aprendizaje por nivel para los combates.

  python3 tools/gen_moves.py

Cada especie aprende los movimientos de su tipo (mas los normales) al subir de
nivel y se queda con los 4 ultimos aprendidos, como en los juegos. La linea de
Bumpy tiene su propia lista. La eficacia de tipos sigue la tabla de gen 2 (sin
tipo volador: la Pokedex de este juego guarda solo el tipo principal).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from dex_data import DEX, BRANCHES, CUSTOM, TYPE_ACCENTS  # noqa: E402

TYPES = ['normal', 'fuego', 'agua', 'planta', 'electrico', 'hielo', 'lucha', 'veneno',
         'tierra', 'roca', 'bicho', 'fantasma', 'psiquico', 'dragon', 'acero', 'siniestro']
T = {t: i for i, t in enumerate(TYPES)}

# efecto: 0 dano, 1 sube ATK propio, 2 sube DEF propio, 3 baja ATK rival, 4 baja DEF rival,
#         5 cura la mitad, 6 dano que cura la mitad de lo hecho, 7 sube VEL propio, 8 baja VEL rival
DMG, ATK_UP, DEF_UP, FOE_ATK_DN, FOE_DEF_DN, HEAL, DRAIN, SPE_UP, FOE_SPE_DN = range(9)

# (nombre, tipo, potencia, precision, efecto, prioridad)
MOVES = []
IDX = {}


def mv(name, typ, power, acc, eff=DMG, prio=0):
    IDX[name] = len(MOVES)
    MOVES.append((name, T[typ], power, acc, eff, prio))


# comunes
mv('Tackle', 'normal', 40, 100)
mv('Growl', 'normal', 0, 100, FOE_ATK_DN)
mv('Quick Attack', 'normal', 40, 100, DMG, 1)
mv('Headbutt', 'normal', 70, 100)
mv('Body Slam', 'normal', 85, 100)
mv('Swords Dance', 'normal', 0, 100, ATK_UP)
mv('Hyper Beam', 'normal', 150, 90)

# por tipo: 4 de dano (niveles 1, 14, 28, 44) + uno de apoyo
TYPE_MOVES = {
    'fuego':     [('Ember', 40, 100), ('Flame Wheel', 60, 100), ('Flamethrower', 90, 100), ('Fire Blast', 120, 85)],
    'agua':      [('Bubble', 40, 100), ('Bubble Beam', 65, 100), ('Surf', 90, 100), ('Hydro Pump', 120, 80)],
    'planta':    [('Absorb', 40, 100, DRAIN), ('Razor Leaf', 55, 95), ('Giga Drain', 75, 100, DRAIN), ('Solar Beam', 120, 100)],
    'electrico': [('Thunder Shock', 40, 100), ('Spark', 65, 100), ('Thunderbolt', 90, 100), ('Thunder', 120, 70)],
    'hielo':     [('Powder Snow', 40, 100), ('Icy Wind', 55, 95), ('Ice Beam', 90, 100), ('Blizzard', 120, 70)],
    'lucha':     [('Karate Chop', 50, 100), ('Rolling Kick', 60, 90), ('Submission', 85, 80), ('Cross Chop', 100, 80)],
    'veneno':    [('Acid', 40, 100), ('Sludge', 65, 100), ('Sludge Bomb', 90, 100), ('Gunk Shot', 120, 80)],
    'tierra':    [('Mud-Slap', 40, 100), ('Bone Club', 65, 85), ('Dig', 80, 100), ('Earthquake', 100, 100)],
    'roca':      [('Rock Throw', 50, 90), ('Rollout', 60, 90), ('Rock Slide', 75, 90), ('Stone Edge', 100, 80)],
    'bicho':     [('Leech Life', 40, 100, DRAIN), ('Pin Missile', 60, 95), ('Signal Beam', 75, 100), ('Megahorn', 120, 85)],
    'fantasma':  [('Lick', 40, 100), ('Night Shade', 60, 100), ('Shadow Ball', 80, 100), ('Phantom Force', 100, 100)],
    'psiquico':  [('Confusion', 50, 100), ('Psybeam', 65, 100), ('Psychic', 90, 100), ('Future Sight', 120, 90)],
    'dragon':    [('Twister', 40, 100), ('Dragon Breath', 60, 100), ('Dragon Claw', 80, 100), ('Outrage', 120, 90)],
    'acero':     [('Metal Claw', 50, 95), ('Steel Wing', 70, 90), ('Iron Head', 80, 100), ('Meteor Mash', 100, 90)],
    'siniestro': [('Pursuit', 40, 100), ('Bite', 60, 100), ('Crunch', 80, 100), ('Dark Pulse', 100, 100)],
}
SUPPORT = {  # tipo: (nombre, efecto, nivel)
    'fuego': ('Smokescreen', FOE_ATK_DN, 10), 'agua': ('Withdraw', DEF_UP, 10),
    'planta': ('Synthesis', HEAL, 22), 'electrico': ('Agility', SPE_UP, 22),
    'hielo': ('Mist', DEF_UP, 10), 'lucha': ('Bulk Up', ATK_UP, 22),
    'veneno': ('Acid Armor', DEF_UP, 22), 'tierra': ('Sand Attack', FOE_ATK_DN, 10),
    'roca': ('Harden', DEF_UP, 10), 'bicho': ('String Shot', FOE_SPE_DN, 10),
    'fantasma': ('Scary Face', FOE_SPE_DN, 10), 'psiquico': ('Recover', HEAL, 22),
    'dragon': ('Dragon Dance', ATK_UP, 34), 'acero': ('Iron Defense', DEF_UP, 10),
    'siniestro': ('Leer', FOE_DEF_DN, 10),
}
for typ, lst in TYPE_MOVES.items():
    for m in lst:
        mv(m[0], typ, m[1], m[2], m[3] if len(m) > 3 else DMG)
    s = SUPPORT[typ]
    mv(s[0], typ if s[1] in (DMG, DRAIN) else 'normal', 0, 100, s[1])

# la linea de Bumpy (oveja de fuego)
mv('Fluff Tackle', 'normal', 40, 100)
mv('Cozy Ember', 'fuego', 40, 100)
mv('Wool Guard', 'normal', 0, 100, DEF_UP)
mv('Cotton Flare', 'fuego', 65, 100)
mv('Sweet Donut', 'normal', 0, 100, HEAL)
mv('Ram Charge', 'normal', 80, 95)
mv('Blazing Ram', 'fuego', 100, 90)
mv('Inferno Stampede', 'fuego', 130, 85)

LEARN_BY_TYPE = {}
for typ in TYPES:
    if typ == 'normal':
        L = [(1, 'Tackle'), (1, 'Growl'), (8, 'Quick Attack'), (18, 'Headbutt'), (30, 'Body Slam'),
             (38, 'Swords Dance'), (50, 'Hyper Beam')]
    else:
        d = TYPE_MOVES[typ]
        s = SUPPORT[typ]
        L = [(1, 'Tackle'), (1, 'Growl'), (1, d[0][0]), (14, d[1][0]), (20, 'Headbutt'),
             (28, d[2][0]), (44, d[3][0]), (s[2], s[0])]
    LEARN_BY_TYPE[typ] = sorted(L, key=lambda x: x[0])
LEARN_BUMPY = [(1, 'Fluff Tackle'), (1, 'Growl'), (1, 'Cozy Ember'), (8, 'Wool Guard'), (16, 'Cotton Flare'),
               (22, 'Sweet Donut'), (30, 'Ram Charge'), (36, 'Blazing Ram'), (48, 'Inferno Stampede')]

# eficacia [atacante][defensor]: 0 inmune, 1 = x0.5, 2 = x1, 4 = x2
SE = {
    'normal':    ({}, ['roca', 'acero'], ['fantasma']),
    'fuego':     (['planta', 'hielo', 'bicho', 'acero'], ['fuego', 'agua', 'roca', 'dragon'], []),
    'agua':      (['fuego', 'tierra', 'roca'], ['agua', 'planta', 'dragon'], []),
    'electrico': (['agua'], ['electrico', 'planta', 'dragon'], ['tierra']),
    'planta':    (['agua', 'tierra', 'roca'], ['fuego', 'planta', 'veneno', 'bicho', 'dragon', 'acero'], []),
    'hielo':     (['planta', 'tierra', 'dragon'], ['fuego', 'agua', 'hielo', 'acero'], []),
    'lucha':     (['normal', 'hielo', 'roca', 'siniestro', 'acero'], ['veneno', 'bicho', 'psiquico'], ['fantasma']),
    'veneno':    (['planta'], ['veneno', 'tierra', 'roca', 'fantasma'], ['acero']),
    'tierra':    (['fuego', 'electrico', 'veneno', 'roca', 'acero'], ['planta', 'bicho'], []),
    'roca':      (['fuego', 'hielo', 'bicho'], ['lucha', 'tierra', 'acero'], []),
    'bicho':     (['planta', 'psiquico', 'siniestro'], ['fuego', 'lucha', 'veneno', 'fantasma', 'acero'], []),
    'fantasma':  (['psiquico', 'fantasma'], ['siniestro', 'acero'], ['normal']),
    'psiquico':  (['lucha', 'veneno'], ['psiquico', 'acero'], ['siniestro']),
    'dragon':    (['dragon'], ['acero'], []),
    'acero':     (['hielo', 'roca'], ['fuego', 'agua', 'electrico', 'acero'], []),
    'siniestro': (['psiquico', 'fantasma'], ['lucha', 'siniestro', 'acero'], []),
}


def main():
    eff = [[2] * len(TYPES) for _ in TYPES]
    for a, (sup, nve, imm) in SE.items():
        for d in sup:
            eff[T[a]][T[d]] = 4
        for d in nve:
            eff[T[a]][T[d]] = 1
        for d in imm:
            eff[T[a]][T[d]] = 0
    count = max(d[0] for d in DEX)
    typ = {d[0]: d[3] for d in DEX}
    # nivel minimo al que puede existir cada especie (para elegir rivales creibles)
    minlv = {d[0]: 1 for d in DEX}
    changed = True
    while changed:
        changed = False
        for n, _s, _d, _t, evo, lvl in DEX:
            targets = BRANCHES.get(n, [evo] if evo else [])
            for t in targets:
                v = max(minlv[n], lvl or 1)
                if minlv[t] < v:
                    minlv[t] = v
                    changed = True

    o = []
    o.append('#pragma once\n#include <stdint.h>\n\n// GENERADO por tools/gen_moves.py - no editar\n\n')
    o.append(f'#define NUM_TYPES {len(TYPES)}\n')
    o.append('enum : uint8_t { ' + ', '.join(f'TY_{t.upper()}' for t in TYPES) + ' };\n')
    o.append('enum : uint8_t { MV_DMG = 0, MV_ATK_UP, MV_DEF_UP, MV_FOE_ATK_DN, MV_FOE_DEF_DN, MV_HEAL, MV_DRAIN, '
             'MV_SPE_UP, MV_FOE_SPE_DN };\n\n')
    o.append('struct MoveDef { const char *name; uint8_t type, power, acc, effect, prio; };\n')
    o.append(f'#define NUM_MOVES {len(MOVES)}\n')
    o.append('static const MoveDef MOVE_TBL[NUM_MOVES] = {\n')
    for i, (n, t, p, a, e, pr) in enumerate(MOVES):
        o.append(f'  {{ "{n}", {t}, {p}, {a}, {e}, {pr} }},  // {i}\n')
    o.append('};\n\n')
    o.append('// eficacia [atacante][defensor]: 0 inmune, 1 = x0.5, 2 = x1, 4 = x2\n')
    o.append('static const uint8_t TYPE_EFF[NUM_TYPES][NUM_TYPES] = {\n')
    for row in eff:
        o.append('  { ' + ', '.join(map(str, row)) + ' },\n')
    o.append('};\n\n')
    def rgb565(h):
        r, g, b = int(h[1:3], 16), int(h[3:5], 16), int(h[5:7], 16)
        return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
    o.append('// color de cada tipo (botones de movimiento)\n')
    o.append('static const uint16_t TYPE_COL[NUM_TYPES] = { ' +
             ', '.join(f'0x{rgb565(TYPE_ACCENTS[t]):04X}' for t in TYPES) + ' };\n\n')
    o.append('struct LearnDef { uint8_t level, move; };\n')
    for t in TYPES:
        L = LEARN_BY_TYPE[t]
        o.append(f'static const LearnDef LEARN_{t.upper()}[] = {{ ' +
                 ', '.join(f'{{ {lv}, {IDX[m]} }}' for lv, m in L) + ' };\n')
    o.append('static const LearnDef LEARN_BUMPY[] = { ' +
             ', '.join(f'{{ {lv}, {IDX[m]} }}' for lv, m in LEARN_BUMPY) + ' };\n')
    o.append('static const LearnDef *const LEARN_TYPE_TBL[NUM_TYPES] = { ' +
             ', '.join(f'LEARN_{t.upper()}' for t in TYPES) + ' };\n')
    o.append('static const uint8_t LEARN_TYPE_N[NUM_TYPES] = { ' +
             ', '.join(str(len(LEARN_BY_TYPE[t])) for t in TYPES) + ' };\n')
    o.append(f'#define LEARN_BUMPY_N {len(LEARN_BUMPY)}\n\n')
    o.append(f'static const uint8_t DEX_TYPE[{count + 1}] = {{\n  0,')
    for n in range(1, count + 1):
        o.append(f' {T[typ[n]]},' + ('\n ' if n % 20 == 0 else ''))
    o.append('\n};\n')
    o.append(f'static const uint8_t DEX_MIN_LV[{count + 1}] = {{\n  1,')
    for n in range(1, count + 1):
        o.append(f' {minlv[n]},' + ('\n ' if n % 20 == 0 else ''))
    o.append('\n};\n')
    o.append(f'#define DEX_CUSTOM_LEARN_FIRST {min(CUSTOM) if CUSTOM else 0}  // linea de Bumpy: LEARN_BUMPY\n')
    path = os.path.join(os.path.dirname(__file__), '..', 'moves.h')
    open(path, 'w').write(''.join(o))
    print(f'guardado {os.path.normpath(path)}: {len(MOVES)} movimientos')


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Genera tools/dex_gen2.py: los 100 Pokemon de gen 2 (152-251) para TamaPoke.

Lee las tablas CSV de PokeAPI (repo PokeAPI/pokeapi en GitHub) y las convierte al
mismo formato que dex_data.py / dex_stats.py / dex_names.py:

  python3 tools/gen_gen2.py [carpeta_csv]

Sin carpeta, las baja de raw.githubusercontent.com a tools/.pokeapi_cache/.
Reglas de evolucion (igual que gen 1): nivel real; piedra ~30; intercambio ~40;
amistad: bebes 15, resto 35. Las ramas (Eevee, Gloom, Poliwhirl, Slowpoke,
Tyrogue) van en BRANCHES y el juego elige la que falte en la Pokedex.
"""
import csv, os, sys, urllib.request
sys.path.insert(0, os.path.dirname(__file__))
from gen_names import ascii_up, sin_genero

RAW = 'https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/'
TABLES = ('pokemon_species', 'pokemon_evolution', 'pokemon_types', 'pokemon_stats', 'pokemon_species_names')
TYPE_KEY = {1: 'normal', 2: 'lucha', 3: 'normal', 4: 'veneno', 5: 'tierra', 6: 'roca', 7: 'bicho',
            8: 'fantasma', 9: 'acero', 10: 'fuego', 11: 'agua', 12: 'planta', 13: 'electrico',
            14: 'psiquico', 15: 'hielo', 16: 'dragon', 17: 'siniestro', 18: 'normal'}  # hada -> normal (como en gen 2)
LANG_ID = {1: 'ja', 3: 'ko', 5: 'fr', 6: 'de', 9: 'en'}
LAST = 251
# ramas: la base y todas sus evoluciones posibles (el juego elige la que falte)
BRANCHES = {133: [134, 135, 136, 196, 197], 44: [45, 182], 61: [62, 186], 79: [80, 199], 236: [106, 107, 237]}
RARE2 = {201, 203, 206, 213, 214, 222, 225, 227, 234, 235, 236, 238, 239, 240, 241, 246}
LEGENDARY2 = {243, 244, 245, 249, 250, 251}


def load(folder):
    os.makedirs(folder, exist_ok=True)
    out = {}
    for t in TABLES:
        p = os.path.join(folder, t + '.csv')
        if not os.path.exists(p):
            urllib.request.urlretrieve(RAW + t + '.csv', p)
        with open(p, encoding='utf-8') as f:
            out[t] = list(csv.DictReader(f))
    return out


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '.pokeapi_cache')
    T = load(folder)
    sp = {int(r['id']): r for r in T['pokemon_species'] if int(r['id']) <= LAST}
    typ = {}
    for r in T['pokemon_types']:
        pid = int(r['pokemon_id'])
        if pid <= LAST and r['slot'] == '1':
            typ[pid] = TYPE_KEY[int(r['type_id'])]
    stats = {}
    for r in T['pokemon_stats']:
        pid = int(r['pokemon_id'])
        if pid <= LAST:
            stats.setdefault(pid, {})[int(r['stat_id'])] = int(r['base_stat'])
    evo = {}  # evolved_species -> fila (la primera)
    for r in T['pokemon_evolution']:
        e = int(r['evolved_species_id'])
        if e <= LAST and e not in evo:
            evo[e] = r
    names = {}
    for r in T['pokemon_species_names']:
        sid, lid = int(r['pokemon_species_id']), int(r['local_language_id'])
        if sid <= LAST and lid in LANG_ID:
            names.setdefault(sid, {})[LANG_ID[lid]] = r['name']

    def level_for(child):
        r = evo[child]
        trig = int(r['evolution_trigger_id'])
        if r['minimum_level']:
            return int(r['minimum_level'])
        if trig == 2:
            return 40   # intercambio
        if trig == 3:
            return 30   # piedra / objeto
        if r['minimum_happiness']:
            parent = int(sp[child]['evolves_from_species_id'])
            return 15 if sp[parent]['is_baby'] == '1' else 35
        return 30

    # siguiente evolucion de cada especie (la primera; las ramas van aparte)
    nxt = {}
    for c in sorted(sp):
        p = sp[c]['evolves_from_species_id']
        if p and int(p) <= LAST:
            p = int(p)
            if p not in nxt:
                nxt[p] = (c, level_for(c))
    for base, opts in BRANCHES.items():
        nxt[base] = (opts[0], level_for(opts[0]) if base != 133 else 30)

    dex2 = []
    for n in range(152, LAST + 1):
        en = ascii_up(names[n]['en'])
        e, lv = nxt.get(n, (0, 0))
        dex2.append((n, sp[n]['identifier'], en, typ[n], e, lv))
    # gen 1 que ahora evoluciona a gen 2 (Golbat->Crobat, Onix->Steelix...)
    cross = {p: v for p, v in nxt.items() if p <= 151 and v[0] > 151 and p not in BRANCHES}
    stats2 = {n: (stats[n][1], stats[n][2], stats[n][3], stats[n][6]) for n in range(152, LAST + 1)}
    names2 = {}
    for n in range(152, LAST + 1):
        en = ascii_up(names[n]['en'])
        d = {}
        for lg in ('fr', 'de'):
            v = ascii_up(names[n].get(lg, names[n]['en']))
            if v != en:
                d[lg] = v
        for lg in ('ja', 'ko'):
            if names[n].get(lg):
                d[lg] = sin_genero(names[n][lg], lg)
        if d:
            names2[n] = d

    path = os.path.join(os.path.dirname(__file__), 'dex_gen2.py')
    with open(path, 'w', encoding='utf-8') as f:
        f.write('# -*- coding: utf-8 -*-\n"""GENERADO por tools/gen_gen2.py desde PokeAPI - no editar a mano."""\n\n')
        f.write('GEN2_DEX = [\n' + ''.join(f'    {t!r},\n' for t in dex2) + ']\n\n')
        f.write(f'# gen 1 que evoluciona a gen 2: num -> (evolucionaA, nivel)\nCROSS_EVOS = {cross!r}\n\n')
        f.write(f'# ramas: base -> evoluciones posibles (el juego elige la que falte)\nBRANCHES = {BRANCHES!r}\n\n')
        f.write(f'RARE2 = {sorted(RARE2)!r}\nLEGENDARY2 = {sorted(LEGENDARY2)!r}\n\n')
        f.write('GEN2_STATS = {\n' + ''.join(f'    {n}: {v!r},\n' for n, v in stats2.items()) + '}\n\n')
        f.write('GEN2_NAMES = {\n' + ''.join(f'    {n}: {v!r},\n' for n, v in names2.items()) + '}\n')
    print(f'guardado {path}: {len(dex2)} especies, cross={cross}')


if __name__ == '__main__':
    main()

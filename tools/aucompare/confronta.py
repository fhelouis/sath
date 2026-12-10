# FCP SATH - confronto con gli altri de-esser a TAGLIO PARI (strumento di sviluppo, non distribuito).
# Per ogni de-esser cerca (bisezione) il valore del comando principale che abbassa le esse della voce di prova di
# RED dB (mediana, misura indipendente `sath measure`), poi confronta quello che conta per la voce:
# baricentro della s (lisp), t dopo le esse, vocali. Lanciare dal Terminale (gli AU con iLok non partono nel sandbox):
#   python3 -I SATH/tools/aucompare/confronta.py [VOCE.wav] [--red 6.5] [--only nome,nome]
# Risultati: SATH/ascolto/confronto/<RED> dB/RISULTATI.md e .json, e il render di ognuno per l'ascolto.
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
import json, os, re, shutil, subprocess, sys

H = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SATH, AUR = os.path.join(H, 'build/sath'), os.path.join(H, 'build/aurender')
PREC = os.path.join(os.path.dirname(H), 'PRECISION/build/precision')
OUT = os.path.join(H, 'ascolto/confronto')
TMP = os.path.join(H, 'build/confronto')
os.makedirs(OUT, exist_ok=True); os.makedirs(TMP, exist_ok=True)
args = [a for a in sys.argv[1:]]
RED = 6.5
if '--red' in args: i = args.index('--red'); RED = float(args[i + 1]); del args[i:i + 2]
ONLY = None
REMEASURE = '--remeasure' in args
if REMEASURE: args.remove('--remeasure')
if '--only' in args: i = args.index('--only'); ONLY = args[i + 1].split(','); del args[i:i + 2]
SRC = args[0] if args else os.path.join(H, 'ascolto/voce-rap.wav')

def comp(name):
    for d in (os.path.expanduser('~/Library/Audio/Plug-Ins/Components'), '/Library/Audio/Plug-Ins/Components'):
        p = os.path.join(d, name + '.component')
        if os.path.isdir(p): return p
    return None

# nome, tipo, sorgente, parametri fissi, parametri cercati (tutti allo stesso valore), intervallo
C = [
    ('SATH', 'sath', None, {'amount': 80, 'range': 12}, ['target'], (-30, 20)),
    ('PRECISION 1.5 de-esser', 'prec', None, {'deessOn': 1, 'deessMode': 1, 'deessRange': 12, 'deessFreq': 6500}, ['deessAmount'], (0, 100)),
    ('FabFilter Pro-DS wide', 'au', 'FabFilter Pro-DS', {0: 0, 2: 12, 3: 0, 7: 1}, [1], (0, 1)),
    ('FabFilter Pro-DS split', 'au', 'FabFilter Pro-DS', {0: 0, 2: 12, 3: 1, 7: 1}, [1], (0, 1)),
    ('Eiosis E2Deesser', 'au', 'Eiosis E2Deesser', {5: 1, 10: 0}, [3], (0, 1)),
    ('SSL DeEss', 'au', 'SSL DeEss', {}, [458490955], (0, 1)),
    # IK T-RackS De Esser: fuori dalla DAW (senza T-RackS che lo autorizza) restituisce solo silenzio, escluso
    ('SPL De-Esser', 'au', 'SPL De-Esser', {}, [3], (0, 1)),
    ('SPL De-Esser Dual-Band', 'au', 'SPL De-Esser Dual-Band', {}, [4, 5], (0, 1)),
    ('Accusonus ERA De-Esser Pro', 'au', 'ERA6_DeEsserPro', {}, [952144203], (0, 1)),
    ('Accusonus ERA De-Esser', 'au', 'ERA6_DeEsser', {}, [952144203], (0, 1)),
    ('iZotope RX 11 De-ess classic', 'au', 'iZRX11De-essAUHook', {0: 0}, [1], (-60, 0)),
    ('iZotope RX 11 De-ess spectral', 'au', 'iZRX11De-essAUHook', {0: 1}, [1], (-60, 0)),
]

def render(c, v, out):
    name, kind, src, fixed, search, rng = c
    if kind == 'sath':
        cmd = [SATH, 'render', SRC, out, '--bits', '32'] + sum([['--' + k, str(x)] for k, x in fixed.items()], []) + sum([['--' + k, str(v)] for k in search], [])
    elif kind == 'prec':
        cmd = [PREC, 'master', SRC, out, '--mode', 'manual', '--bits', '32'] + sum([['--set', f'{k}=0'] for k in ('eqOn', 'compOn', 'widthOn', 'limiterOn', 'msOn')], []) + \
              sum([['--set', f'{k}={x}'] for k, x in fixed.items()], []) + sum([['--set', f'{k}={v}'] for k in search], [])
    else:
        cmd = [AUR, comp(src), 'render', SRC, out] + [f'{k}={x}' for k, x in fixed.items()] + [f'{k}={v}' for k in search]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
    if not os.path.exists(out): raise RuntimeError((r.stderr or r.stdout)[-400:])

def measure(out):
    r = subprocess.run([SATH, 'measure', SRC, out, '--json'], capture_output=True, text=True)
    t = r.stdout.strip().splitlines()[-1]
    return json.loads(re.sub(r'(?<![A-Za-z"])-?(nan|inf)', 'NaN', t))

def excerpt(src, dst): shutil.copyfile(src, dst)

res = []
TAG = f'{RED:g} dB'
OUT = os.path.join(OUT, TAG); os.makedirs(OUT, exist_ok=True)
jf = os.path.join(OUT, 'RISULTATI.json')
if os.path.exists(jf) and ONLY:
    old = json.load(open(jf)); order = [c[0] for c in C]
    res = [x for x in old if x['name'] not in ONLY]
for c in C:
    name, kind, src = c[0], c[1], c[2]
    if ONLY and name not in ONLY: continue
    if kind == 'au' and not comp(src): print('manca', name); continue
    if kind == 'prec' and not os.path.exists(PREC): print('manca', name); continue
    tmp = os.path.join(TMP, 'r.wav')
    try:
        lo, hi = c[5]
        cache = {}
        def f(v):
            if v not in cache:
                if os.path.exists(tmp): os.remove(tmp)
                render(c, v, tmp); cache[v] = measure(tmp)
                print(f'  {name}: {v:.4f} -> esse {cache[v]["red"]:.2f} dB', flush=True)
            return cache[v]['red']
        flo, fhi = f(lo), f(hi)
        inc = fhi > flo           # cresce il taglio salendo?
        best = hi if inc else lo
        reach = max(flo, fhi) >= RED
        if reach:
            a, b = lo, hi
            for _ in range(9):
                m = (a + b) / 2
                if (f(m) < RED) == inc: a = m
                else: b = m
            best = min([a, b, (a + b) / 2], key=lambda x: abs(f(x) - RED))
        if os.path.exists(tmp): os.remove(tmp)
        render(c, best, tmp)
        m = measure(tmp)
        safe = name.replace('/', '-')
        excerpt(tmp, os.path.join(OUT, f'{safe}.wav'))
        res.append({'name': name, 'value': best, 'reached': reach, **m})
        print(f'{name}: valore {best:.4f}, esse {m["red"]:.2f} dB, baricentro {m["shift"]:+.0f} Hz (peggiore {m["shiftWorst"]:+.0f}), '
              f't {m["tMed"]:+.2f} dB (peggiore {m["tWorst"]:+.2f}, oltre -2 dB: {m["tBad"]}), vocali acuti {m["vowelHi"]:+.2f} dB', flush=True)
    except Exception as e:
        print('ERRORE', name, e, flush=True)
        res.append({'name': name, 'error': str(e)[:300]})
    json.dump(res, open(jf, 'w'), indent=1)
# --remeasure: rimisura i render gia' salvati degli altri (senza rifarli)
if REMEASURE:
    for r in res:
        f = os.path.join(OUT, r['name'].replace('/', '-') + '.wav')
        if 'error' not in r and os.path.exists(f) and (not ONLY or r['name'] not in ONLY): r.update(measure(f))
    json.dump(res, open(jf, 'w'), indent=1)
excerpt(SRC, os.path.join(OUT, '0 - originale.wav'))

L = [f'# SATH contro gli altri de-esser a taglio pari ({RED} dB sulle esse)', '',
     f'Voce: `{os.path.basename(SRC)}`. Ogni de-esser e\' regolato (bisezione sul comando principale) per abbassare le esse di '
     f'{RED} dB di mediana; il resto delle impostazioni e\' quello di partenza (Dry/Wet al 100 %). Misure di `sath measure`.', '',
     '| de-esser | esse giu\' (mediana, p10..p90) | esse sulla voce dopo (p90 / la piu\' forte) | baricentro della s (mediana / p10 / peggiore) | t dopo le esse (mediana / peggiore / oltre -2 dB) | vocali (acuti) |',
     '|---|---|---|---|---|---|']
res.sort(key=lambda r: [c[0] for c in C].index(r['name']) if r['name'] in [c[0] for c in C] else 99)
for r in res:
    if 'error' in r: L.append(f'| {r["name"]} | errore: {r["error"][:80]} | | | | |'); continue
    L.append(f'| {r["name"]}{"" if r["reached"] else " (non arriva)"} | {r["red"]:.1f} dB ({r["redP10"]:.1f}..{r["redP90"]:.1f}) | '
             f'{r["promW90"]:+.1f} / {r["promWmax"]:+.1f} dB | {r["shift"]:+.0f} / {r["shiftP10"]:+.0f} / {r["shiftWorst"]:+.0f} Hz | {r["tMed"]:+.2f} / {r["tWorst"]:+.2f} dB / {r["tBad"]} di {r["t"]} | {r["vowelHi"]:+.2f} dB |')
if res and 'promD90' in res[0]: L += ['', f'Originale: esse sulla voce p90 {res[0]["promD90"]:+.1f} dB, la piu\' forte {res[0]["promDmax"]:+.1f} dB.']
open(os.path.join(OUT, 'RISULTATI.md'), 'w').write('\n'.join(L) + '\n')
print('\n'.join(L))

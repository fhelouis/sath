# FCP SATH · brand kit (10/12/2026), nello stile dei plugin FCP (BODY, DHRON, HUMAN, SHAPEZ, PRECISION, HOMER, SISSY):
# simbolo disegnato a sinistra, logotipo a tratto continuo arrotondato, riga di famiglia "FELICIANO CHIRIACO PLUGINS".
# SATH satura il corpo della voce. Simbolo: una valvola (bulbo di vetro, zoccolo con piedini) con dentro un'onda che si
# squadra in cima e in fondo (la saturazione) e un bagliore ambra. Disegnato qui, niente font.
# Palette calda: Ambra e Brace (sfumatura dell'onda), Rame, Noce, Crema; Fumo per le scritte e i fondi scuri.
# uso (da VIXER): python3 -I brand/sath/genera-brand.py
import math, os, sys; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(D)); from _kit import svg, build, CREAM
AMBRA, BRACE, RAME, NOCE, CREMA, FUMO, MIST = '#FFB347', '#E8552B', '#C8743A', '#5A3A22', '#F6E7D0', '#2B1D14', '#B49A80'
def GR(i='sag', deep=False):
    a, b = ('#F08A1C', '#C2381A') if deep else (AMBRA, BRACE)
    return (f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="0" y1="70" x2="0" y2="170"><stop offset="0" stop-color="{a}"/>'
            f'<stop offset="1" stop-color="{b}"/></linearGradient>'
            f'<radialGradient id="{i}g" cx="100" cy="118" r="62" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="{AMBRA}" stop-opacity=".55"/>'
            f'<stop offset="1" stop-color="{AMBRA}" stop-opacity="0"/></radialGradient>')
def wave():  # onda saturata: tanh(3 sin), un periodo e mezzo dentro il bulbo
    pts = []
    for k in range(121):
        t = k / 120; x = 62 + 76 * t
        y = 120 - 30 * math.tanh(3.2 * math.sin(2 * math.pi * 1.5 * t)) / math.tanh(3.2)
        pts.append(f'{x:.1f} {y:.1f}')
    return 'M' + ' L'.join(pts)
def sym(glass, wv, base, gid='sag'):  # simbolo 200 x 210
    return (f'<circle cx="100" cy="118" r="62" fill="url(#{gid}g)"/>'
            f'<path d="M46 178V86C46 34 154 34 154 86V178" fill="none" stroke="{glass}" stroke-width="12" stroke-linecap="round"/>'
            f'<path d="{wave()}" fill="none" stroke="{wv}" stroke-width="12" stroke-linecap="round" stroke-linejoin="round"/>'
            f'<rect x="36" y="172" width="128" height="22" rx="9" fill="{base}"/>'
            f'<g stroke="{base}" stroke-width="8" stroke-linecap="round"><path d="M68 196V206M100 196V206M132 196V206"/></g>')
def word(c):  # SATH, tratto 24, altezza 12..148
    S = 'M98 30C88 18 72 12 56 12C30 12 14 26 14 46C14 92 104 70 104 112C104 134 86 148 58 148C38 148 20 140 10 126'
    return (f'<g fill="none" stroke="{c}" stroke-width="24" stroke-linecap="round" stroke-linejoin="round">'
            f'<path d="{S}"/><path d="M140 148L190 12L240 148M160 100H220"/><path d="M282 12H382M332 12V148"/>'
            '<path d="M426 12V148M426 80H514M514 12V148"/></g>')
FAM = '<text x="14" y="200" fill="{c}" font-family="Raleway, Inter, Helvetica, Arial, sans-serif" font-weight="700" font-size="18" letter-spacing="5">FELICIANO CHIRIACO PLUGINS</text>'
def logo(glass, wv, base, w, fam, bg=None, deep=False):
    return svg(860, 250, f'<g transform="translate(24 22)">{sym(glass, wv, base)}</g><g transform="translate(270 30)">{word(w)}{FAM.format(c=fam)}</g>', bg, GR(deep=deep))
def panel(w, glass, base, deep):  # titolo del pannello: simbolo + scritta, senza riga di famiglia
    return svg(800, 212, f'<g>{sym(glass, "url(#sagP)", base, "sagP")}</g><g transform="translate(232 30)">{word(w)}</g>', None, GR('sagP', deep=deep))
ICO = f'<linearGradient id="ib" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#3A2618"/><stop offset="1" stop-color="{FUMO}"/></linearGradient>'
files = {
 'sath-logo-dark.svg': logo(CREMA, 'url(#sag)', RAME, CREMA, MIST, FUMO),
 'sath-logo-light.svg': logo(NOCE, 'url(#sag)', RAME, FUMO, '#7A6250', CREMA, True),
 'sath-logo-mono-light.svg': logo(CREAM, CREAM, CREAM, CREAM, CREAM), 'sath-logo-mono-dark.svg': logo(FUMO, FUMO, FUMO, FUMO, FUMO),
 'sath-symbol.svg': svg(200, 212, sym(CREMA, 'url(#sag)', RAME), None, GR()),
 'sath-logo-panel.svg': panel(CREMA, CREMA, RAME, False),
 'sath-logo-panel-engraved.svg': panel(FUMO, NOCE, NOCE, True),   # inciso sul pannello della grafica
 'sath-icon.svg': svg(1024, 1024, '<filter id="ks" x="-10%" y="-10%" width="120%" height="130%"><feDropShadow dx="0" dy="10" stdDeviation="14" flood-color="#000" flood-opacity=".35"/></filter>'
                  '<rect x="100" y="100" width="824" height="824" rx="185" fill="url(#ib)" filter="url(#ks)"/>'
                  f'<g transform="translate(222 196) scale(2.9)">{sym(CREMA, "url(#sag)", RAME)}</g>', None, ICO + GR()),
}
build(D, 'sath', 'FCP SATH', files, [('Ambra', AMBRA, 'inizio dell\'onda, bagliore, LED'), ('Brace', BRACE, 'fine dell\'onda, HOT'),
  ('Rame', RAME, 'zoccolo, manopole'), ('Noce', NOCE, 'pannello, vetro su chiaro'), ('Crema', CREMA, 'vetro, scritte su scuro'),
  ('Fumo', FUMO, 'scritte, display, fondo scuro'), ('Mist', MIST, 'testo secondario')],
 'SATH satura il corpo della voce (200-250 Hz). Simbolo: una valvola (bulbo di vetro e zoccolo con tre piedini) con dentro '
 'un\'onda che si squadra in cima e in fondo, cioe\' la saturazione, e un bagliore ambra. Logotipo SATH a tratto continuo '
 'arrotondato come gli altri plugin FCP; riga di famiglia Raleway 700 maiuscola. Palette calda: Ambra -> Brace per l\'onda, '
 'Rame, Noce, Crema, Fumo per le scritte. Grafica: pannello in noce e rame, manopole rame, VU ambra, LED ambra (HOT).', ink=FUMO)

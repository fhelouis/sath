# FCP SATH

FCP SATH, the vocal body saturator by Feliciano Chiriaco Plugins (AU / VST3, Mac; Windows and Linux VST3 Beta): saturates only the body zone of the voice (200-250 Hz, adjustable), in parallel, at the same loudness. Five curves with 4x oversampling, Ride, Harmonics, Match and Delta, up to 7.1.4. C++ engine, web interface.

Part of **Feliciano Chiriaco Plugins (FCP)** · https://felicianochiriaco.it/software-sath.html · all FCP software: **FCP Factory** (https://felicianochiriaco.it/software-factory.html).

## License
GNU AGPL-3.0-only (see `LICENSE.txt`), with the additional terms of AGPL §7 (see `NOTICE.txt`): visible attribution to Feliciano Chiriaco; the names and logos FCP and FCP SATH are not licensed as trademarks.

## Notes
- This repository contains the source code only, published without the private development history.
- Private services (license server, download storage, tester lists) are not included; release scripts that use them are omitted.
- Third-party SDKs (Steinberg VST3 SDK, WebView2 and the others listed below) are not included: download them as described in the project notes.
- The project notes below are in Italian.

---


**Feliciano Chiriaco Plugins** · saturatore del corpo della voce: satura solo la zona 200-250 Hz (regolabile), in
parallelo, e restituisce la voce allo stesso volume. Licenza AGPL-3.0-only. Plugin AU e VST3 per Mac (Apple Silicon e
Intel); VST3 per Windows 10/11 e Linux a 64 bit (Beta).

Stato (10/12/2026, versione 1.0.0 uscita): motore, riga di comando, prove, plugin AU/VST3, GUI, brand kit, manuale
IT/EN e guida rapida (`docs/manuale`), installer pkg Mac (Apple Silicon e Intel), setup Windows e archivio Linux
(compilati dal Mac con Zig 0.13, `tools/cross-build.sh`, e NSIS 3.0.4.1, `installer/build-xplat.sh`), tutti su Drive.
Sito (`tools/sito-sath.py`), FCP Factory e server (`Code.gs`, prodotto `sath`) aggiornati. Windows e Linux non provati
su computer veri: controllati i simboli esportati (GetPluginFactory, InitDll/ExitDll, ModuleEntry/ModuleExit) e le
librerie richieste.

## Perche'

Per dare carattere a una voce si satura la zona del corpo, "intorno ai 200/250 Hz", spesso con un saturatore tirato
"a cannone" in parallelo. Di solito si fa con una mandata, un EQ e un saturatore generico: funziona, ma il saturatore
lavora su tutta la voce (le armoniche finiscono anche su presenza ed esse, dove poi serve il de-esser), la quantita'
cambia con il livello di ogni take e il volume sale. SATH fa solo quella cosa, in un plugin:

1. Separa la voce in tre bande con un crossover Linkwitz-Riley del 4° ordine (somma piatta). La banda del corpo e'
   centrata su FOCUS (120-600 Hz, 230 di partenza) e larga WIDTH ottave (0,5-3). La banda bassa passa per un
   allpass che la rimette in fase: il segnale saturato si somma all'originale senza buchi tra 500 Hz e 1 kHz.
2. Solo la banda del corpo entra nella curva, a 4x (oversampling a fase lineare, latenza 16 campioni) per non
   avere aliasing. Cinque curve, tutte a pendenza 1 sul piccolo segnale: TUBE (asimmetrica, pari), TAPE (morbida),
   IRON (il basso satura prima, come un trasformatore), CONSOLE (cubica), FUZZ (dura, il "cannone").
3. RIDE porta la banda a un livello fisso (-18 dBFS RMS) prima della curva e poi la riporta indietro: DRIVE fa
   lo stesso effetto su una take bassa e su una alta. Sale lento (250 ms) e scende veloce (30 ms), cosi' la prima
   sillaba dopo una pausa non entra troppo calda; nelle pause non sale piu' di 12 dB sopra il livello delle frasi,
   a riposo resta a 0 dB e sotto -70 dBFS si ferma.
4. Le armoniche passano da un passa-basso a 24 dB/ott (HARMONICS, 2,5 kHz di partenza): niente sporco sulla
   presenza e sulle esse. Un passa-alto sul bagnato toglie i prodotti di intermodulazione sotto la banda.
5. Il bagnato si somma alla voce intera (MIX, in parallelo). LOW CUT pulisce sotto, MATCH
   riporta la loudness (K-weighting) a quella d'ingresso, cosi' ACTIVE confronta il suono e non il volume.
6. DELTA fa sentire solo quello che SATH aggiunge.

## Misure

Voce rap di prova (`ascolto/voce-rap.wav`, `build/sath measure`, fotogrammi da 50 ms con voce), preset
**GEDEM body**: zona 200-300 Hz +0,9 dB con MATCH acceso (p10 +0,6, p90 +1,2: costante lungo il brano grazie a
RIDE) e +1,4 dB con MATCH spento. Con MATCH acceso la loudness resta uguale (-29,9 LUFS prima e dopo), quindi il
resto della voce scende di circa 0,7 dB: la voce diventa piu' piena a parita' di volume, non piu' forte. Con MATCH
spento sopra 1 kHz cambia di 0,2 dB al massimo. Prove del motore (`make test`, 13 controlli): Mix 0 piatto
(0,0000 dB), Active spento identico bit per bit, 3 kHz intatto, armoniche sopra 3,7 kHz sotto -67 dB, Ride uguale
su take a livelli diversi (+2,32 dB a -36 e a -12 dBFS), Ride a 0 dB nel silenzio e al massimo circa 12 dB sopra le
frasi nelle pause, Match entro 0,05 dB, LFE del 5.1 intatto, 44,1/96 kHz.

Prove nelle DAW (10/12/2026, Mac): REAPER VST3 e AU (render uguale alla riga di comando, -95 / -135 dB), Ableton
Live 12 AU (preset, salvataggio e riapertura del set, latenza 16 campioni letta), Logic Pro AU mono (finestra,
preset, latenza). Non provati: VST3 in Ableton, automazione in Logic, Windows, Linux.

## Comandi

| id | campo (partenza) | cosa fa |
|---|---|---|
| `drive` | 0..36 dB (12) | quanto forte la banda entra nella curva; 12 = la saturazione comincia, 30+ = cannone |
| `style` | Tube / Tape / Iron / Console / Fuzz | la curva |
| `focus` | 120..600 Hz (230) | centro della zona del corpo |
| `width` | 0,5..3 ott (1,2) | larghezza della zona |
| `harmonics` | 600..12000 Hz (2500) | fin dove arrivano le armoniche aggiunte |
| `mix` | 0..100 % (30) | quanto saturato si somma alla voce |
| `lowCut` | 20..300 Hz (20 = spento) | passa-alto 12 dB/ott sull'uscita |
| `ride` | on | livello fisso della banda prima della curva |
| `match` | on | stessa loudness in ingresso e in uscita |
| `delta` | off | solo quello che SATH aggiunge |
| `output` | -18..+18 dB (0) | volume d'uscita |
| `active` | on | spento = ingresso ritardato di 16 campioni, identico |

## Preset (`presets.json`, 11 compreso Init)

- Rap: **GEDEM body** (Tube, Drive 15, 230 Hz, 1,2 ott, Harmonics 1,8k, Mix 35, Low Cut 110), **Parallel cannon**
  (Fuzz, Drive 30, Mix 22: il saturatore "a cannone" in parallelo), Rap vocal warm, Doubles and ad-libs grit
- Vocals: Thin voice fix (Iron), Sung vocal warmth (Tape), Podcast chest
- Character: Tube body, Console body, Fuzz body

`make` lancia `tools/gen-presets.py`, che ne ricava `engine/include/sath/Presets.h` e `ui/presets-data.js`.

## Dove sta nella catena

Sulla traccia della voce, dopo EQ e compressore e prima del de-esser (DESY) e di PRECISION sul master. Prende il
posto di una mandata di saturazione; NASTRO (colore del nastro su tutta la voce) e HOMER (enhancer sul mix) fanno
altro e restano.

## Uso

```
make            # build/sath
make test       # prove del motore
make plugin-test
make plugins    # build/plugins/FCP SATH.component e .vst3
make install-plugins
build/sath render IN.wav OUT.wav [--preset "GEDEM body"] [--drive 15 --mix 35 ...] [--bits 24]
build/sath measure DRY.wav WET.wav     # per "aggiunto" usare come DRY un render con --mix 0 (stessa fase)
bash tests/daw/prova-mac.sh            # dal Terminale: installa, auval, render in REAPER (VST3 e AU) e confronto
make pkg                               # dal Terminale: build/FCP-SATH-1.0.0-AppleSilicon.pkg e -Intel.pkg
ZIG=/percorso/zig tools/cross-build.sh all                      # VST3 per Windows e Linux in build/win-x64 e build/linux-x64
NSIS=/percorso/nsis-3.0.4.1 zsh installer/build-xplat.sh all     # setup Windows e archivio Linux con README e FCP Factory
<Electron di VIXER> docs/manuale/genera-pdf.js                   # PDF del manuale e della guida rapida IT/EN
python3 -I tools/sito-sath.py          # pagine del sito, menu, scheda, banner e notizia (link da installer/drive-links.json)
```

Schermate della GUI (per sito, Factory e controlli): dal Terminale
`SATH_LANGS=it SATH_SHOTS=main,help,presets,small,about,email <Electron di VIXER> tools/screenshots.js build/shots`.

## Cartelle

- `engine/` motore C++17 senza dipendenze (`Sath.h/.cpp`, `Dsp.h`, `Presets.h`, `Wav.h/.cpp`)
- `plugin/` AU (API C) e VST3 (SDK di PRECISION), nucleo comune `SathCore`, email obbligatoria (`Account`, la stessa
  di tutto FCP, prodotto `sath`)
- `ui/` pannello da rack in noce e rame, accenti ambra (brand kit: `VIXER/brand/sath/genera-brand.py`)
- `tests/daw/` prove in REAPER
- `docs/manuale/` manuale e guida rapida IT/EN in HTML, `genera-pdf.js` fa i PDF (schermate in `shots/`, da `tools/screenshots.js`)
- `installer/` pkg Mac (`build-pkg.sh`), setup Windows e archivio Linux (`build-xplat.sh`), README/LEGGIMI
- `ascolto/` voce di prova per le prove d'ascolto (fuori da git)

## Da fare

1. VST3 in Ableton e automazione in Logic; Windows e Linux su computer veri.

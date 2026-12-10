// FCP SATH - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
'use strict';
const FC_PRESETS = [
 {
  "name": [
   "Rap",
   "Rap"
  ],
  "items": [
   {
    "fc": true,
    "name": "GEDEM body",
    "d": [
     "Body at 200-250 Hz, clean mids and highs, high-pass 110 Hz",
     "Corpo a 200-250 Hz, medio-alte pulite, passa-alto a 110 Hz"
    ],
    "p": {
     "style": 0,
     "drive": 15,
     "focus": 230,
     "width": 1.2,
     "harmonics": 1800,
     "mix": 35,
     "lowCut": 110
    }
   },
   {
    "fc": true,
    "name": "Parallel cannon",
    "d": [
     "Saturator pushed to the limit and blended in parallel, only in the body zone",
     "Saturatore tirato a cannone e mescolato in parallelo, solo nella zona del corpo"
    ],
    "p": {
     "style": 4,
     "drive": 30,
     "focus": 250,
     "width": 1.5,
     "harmonics": 3000,
     "mix": 22,
     "lowCut": 100
    }
   },
   {
    "fc": true,
    "name": "Rap vocal warm",
    "d": [
     "Warm tube character on a rap lead",
     "Carattere caldo da valvola sulla voce rap"
    ],
    "p": {
     "style": 0,
     "drive": 12,
     "focus": 220,
     "width": 1.3,
     "harmonics": 2500,
     "mix": 30,
     "lowCut": 90
    }
   },
   {
    "name": "Doubles and ad-libs grit",
    "d": [
     "More grit on doubles and ad-libs, wider zone",
     "Più grana su doppie e ad-lib, zona più larga"
    ],
    "p": {
     "style": 3,
     "drive": 20,
     "focus": 300,
     "width": 2,
     "harmonics": 5000,
     "mix": 40,
     "lowCut": 150
    }
   }
  ]
 },
 {
  "name": [
   "Vocals",
   "Voce"
  ],
  "items": [
   {
    "fc": true,
    "name": "Thin voice fix",
    "d": [
     "Iron thickness for a thin voice",
     "Spessore da trasformatore per una voce sottile"
    ],
    "p": {
     "style": 2,
     "drive": 14,
     "focus": 200,
     "width": 1,
     "harmonics": 1500,
     "mix": 45,
     "lowCut": 70
    }
   },
   {
    "fc": true,
    "name": "Sung vocal warmth",
    "d": [
     "Gentle tape warmth on sung vocals",
     "Calore leggero da nastro sulla voce cantata"
    ],
    "p": {
     "style": 1,
     "drive": 9,
     "focus": 250,
     "width": 1.5,
     "harmonics": 3500,
     "mix": 25,
     "lowCut": 80
    }
   },
   {
    "name": "Podcast chest",
    "d": [
     "Chest and presence for spoken word",
     "Petto e presenza per il parlato"
    ],
    "p": {
     "style": 1,
     "drive": 8,
     "focus": 180,
     "width": 1.2,
     "harmonics": 1500,
     "mix": 30,
     "lowCut": 70
    }
   }
  ]
 },
 {
  "name": [
   "Character",
   "Carattere"
  ],
  "items": [
   {
    "name": "Tube body",
    "d": [
     "Even harmonics, the classic",
     "Armoniche pari, il classico"
    ],
    "p": {
     "style": 0,
     "drive": 18,
     "mix": 35
    }
   },
   {
    "name": "Console body",
    "d": [
     "Soft odd harmonics, console style",
     "Armoniche dispari morbide, stile console"
    ],
    "p": {
     "style": 3,
     "drive": 16,
     "mix": 35
    }
   },
   {
    "name": "Fuzz body",
    "d": [
     "Aggressive, almost square: use a low Mix",
     "Aggressivo, quasi squadrato: Mix basso"
    ],
    "p": {
     "style": 4,
     "drive": 24,
     "mix": 18
    }
   }
  ]
 }
];

// FCP SATH - codici dell'Audio Unit (devono coincidere con Info.plist del bundle .component).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

#define kSathAUType 'aufx'
#define kSathAUSubtype 'Sath'
#define kSathAUManufacturer 'Fcpl'
#define SATH_AU_BUNDLE_ID "it.felicianochiriaco.sath.au"
#define SATH_AU_VIEW_CLASS "FCPSathAUViewFactory"
// Proprieta' privata: puntatore al nucleo, per la finestra (stesso processo)
#define kSathAUPropertyCore 64000

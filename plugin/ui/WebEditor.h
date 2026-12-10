// FCP SATH - finestra del plugin: l'interfaccia HTML (ui/) in una WKWebView collegata al nucleo (SathCore).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

namespace sath { class SathCore; }

// Crea la vista (NSView*, +1: chi la riceve la rilascia con sathReleaseEditor o CFRelease).
void* sathCreateEditor(sath::SathCore* core, const char* uiDir, double width, double height);
void sathReleaseEditor(void* view);
void sathAttachEditor(void* view, void* parent);
void sathResizeEditor(void* view, double width, double height);
// Cartella Resources/ui del bundle che contiene questo codice (vuota se non trovata).
const char* sathUiDir();

// Dimensioni predefinite della finestra (il rack si scala sempre intero, vedi fit() in ui/app.js)
constexpr double kSathEditorWidth = 1116, kSathEditorHeight = 567;  // 0,9 x il rack 1240 x 630

-- FCP SATH: apre in REAPER la voce di prova su una traccia stereo con SATH (VST3) e una 5.1 con SATH (AU),
-- mostra le finestre del plugin e fa partire la riproduzione in loop (per vedere misure e scope).
-- Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
local dir = ({reaper.get_action_context()})[2]:match("^(.*)/")
local src = dir .. "/../../ascolto/voce-rap.wav"
reaper.InsertTrackAtIndex(0, true)
local tr = reaper.GetTrack(0, 0)
reaper.SetOnlyTrackSelected(tr)
reaper.InsertMedia(src, 0)
local a = reaper.TrackFX_AddByName(tr, "VST3:FCP SATH (FCP Plugins)", false, -1)
reaper.InsertTrackAtIndex(1, true)
local t2 = reaper.GetTrack(0, 1)
reaper.SetMediaTrackInfo_Value(t2, "I_NCHAN", 6)
local b = reaper.TrackFX_AddByName(t2, "AU:FCP SATH (FCP Plugins)", false, -1)
reaper.TrackFX_Show(t2, b, 3)
reaper.TrackFX_Show(tr, a, 3)
reaper.GetSetRepeat(1)
reaper.OnPlayButton()

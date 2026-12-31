#pragma once

// PS Vita platform layer.
//
// The whole platform implementation lives in StarMainApplication_vita.cpp,
// mirroring the structure of StarMainApplication_sdl.cpp: a VitaPlatform
// class owning the vitaGL context, the SceAudioOut playback thread and the
// input translation from SceCtrl/SceTouch into Star InputEvents, plus a
// nested Controller implementing ApplicationController.
//
// runMainApplication() is declared in StarMainApplication.hpp.

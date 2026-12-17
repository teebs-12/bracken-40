#pragma once
#include <juce_graphics/juce_graphics.h>
// What makes this edition itself: its name, where it keeps its notes, and the colours of the IR list
namespace edition {
static constexpr const char* name = "Bracken 40";              // also the folder the last-used IR folder is remembered in
static constexpr const char* olderName = nullptr;
static constexpr const char* stateTag = "Bracken40";           // in every saved project: never change it
static constexpr bool macFontsOnMac = false;
namespace list { const juce::Colour panel (0xff2a2825), gold (0xffe0b04a), back (0xff1d1c1a), text (0xffece5d6), dim (0xffa59d8d), line (0xff48443d), thumb (0xff6b6557); }
}

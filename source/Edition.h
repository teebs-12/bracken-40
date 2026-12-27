#pragma once
#include <juce_graphics/juce_graphics.h>
// The plugin's name, and the colours of the IR list (the skin sets them when it loads)
namespace edition {
static constexpr const char* name = "Bracken 40";              // also the folder the last-used IR folder, skins and the chosen skin are kept in
static constexpr const char* olderName = nullptr;
static constexpr const char* stateTag = "Bracken40";           // in every saved project: never change it
static constexpr bool macFontsOnMac = false;
namespace list { inline juce::Colour panel (0xff2a2825), gold (0xffe0b04a), back (0xff1d1c1a), text (0xffece5d6), dim (0xffa59d8d), line (0xff48443d), thumb (0xff6b6557); }
}

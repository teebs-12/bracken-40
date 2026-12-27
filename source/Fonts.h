#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Edition.h"
#include "PluginData.h"
// The window's lettering. Lato is built in, so the plugin looks the same on every computer.
namespace ui {
#if JUCE_MAC
static constexpr bool onMac = true;
#else
static constexpr bool onMac = false;
#endif
inline bool ownFonts() { return ! onMac || ! edition::macFontsOnMac || juce::SystemStats::getEnvironmentVariable ("PLUGIN_OWN_FONTS", {}).isNotEmpty(); }
inline juce::Typeface::Ptr lato (bool bold) {
    static const auto r = juce::Typeface::createSystemTypefaceFor (PluginData::LatoRegular_ttf, PluginData::LatoRegular_ttfSize), b = juce::Typeface::createSystemTypefaceFor (PluginData::LatoBold_ttf, PluginData::LatoBold_ttfSize); return bold ? b : r;
}
inline juce::Typeface::Ptr& skinFace (bool bold) { static juce::Typeface::Ptr r, b; return bold ? b : r; }      // the skin's own lettering, set when a skin loads
inline juce::FontOptions font (float h, bool bold = false) { if (auto t = skinFace (bold)) return juce::FontOptions (t).withHeight (h); return ownFonts() ? juce::FontOptions (lato (bold)).withHeight (h) : juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain); }
inline void useFonts() { if (ownFonts()) juce::LookAndFeel::getDefaultLookAndFeel().setDefaultSansSerifTypeface (lato (false)); }      // for the text JUCE draws itself
// what each system calls its file window
#if JUCE_MAC
static constexpr const char *filesButton = "Finder...", *filesTip = "Finder\nUses the Mac's own file window instead of this list.", *filesIn = "in Finder";
#elif JUCE_WINDOWS
static constexpr const char *filesButton = "Explorer...", *filesTip = "File Explorer\nUses the Windows file window instead of this list.", *filesIn = "in File Explorer";
#else
static constexpr const char *filesButton = "Files...", *filesTip = "Files\nUses your system's own file window instead of this list.", *filesIn = "in your file manager";
#endif
static constexpr int chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | (onMac ? juce::FileBrowserComponent::canSelectDirectories : 0);      // only the Mac's window can pick either a file or a folder
}

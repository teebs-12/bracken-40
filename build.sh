#!/bin/zsh
# Builds the plugin on a Mac:  ./build.sh [folder with the window] [what to build...]
# The first word is the edition's folder (default: skin). Uses the tools in tools/ if they're there.
P="${0:A:h}"; [ -d "$P/tools/ninja" ] && export PATH="$P/tools/ninja:$P/tools/cmake/CMake.app/Contents/bin:$PATH"
E="${1:-skin}"; (( $# )) && shift; [ -f "$P/$E/edition.cmake" ] || { print "No edition called $E"; exit 2; }
T=("$@"); (( $#T )) || T=(AmpPlugin_VST3 AmpPlugin_AU rigtest); B="$P/build/$E"; G=(); command -v ninja > /dev/null && G=(-G Ninja)
cmake -S "$P" -B "$B" $G -DCMAKE_BUILD_TYPE=Release -DEDITION="$E" > /dev/null && cmake --build "$B" --config Release --target "${T[@]}" || exit 1
# add the credits and licence, and sign last (a rebuild can write the info file after JUCE's own signing)
for f in "$B"/AmpPlugin_artefacts/Release/{VST3/*.vst3,AU/*.component}(N); do mkdir -p "$f/Contents/Resources" && cp "$P/CREDITS.md" "$P/LICENSE" "$f/Contents/Resources/" && { [ ! -f "$P/$E/NOTES.md" ] || cp "$P/$E/NOTES.md" "$f/Contents/Resources/"; } && codesign --force --sign - "$f" || exit 1; done

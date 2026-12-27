# Credits

## Built-in room
Made from **RSoANU: RIR Dataset** (version 2, 2024) by Grace Chesworth, Amy Bastine and Thushara Abhayapala, Australian National University.
https://doi.org/10.5281/zenodo.10720345

Licence: Creative Commons Attribution 4.0 International (CC BY 4.0), https://creativecommons.org/licenses/by/4.0/

Changes made: one recording was turned from B-format into stereo, the direct sound was taken out, the two sides were balanced, the end of the tail was faded, and the level was changed. The authors haven't endorsed this plugin.

## Valve models
- **12AX7:** the formulas and one set of measured values come from Kristjan Dempwolf and Udo Zölzer, *A physically-motivated triode model for circuit simulations*, Proc. of the 14th International Conference on Digital Audio Effects (DAFx-11), Paris, 2011.
- **6DQ6A:** a new formula, fitted to curves in General Electric's data sheet ET-T1449 (1956).

## Real-time engine
- The network design (one recurrent layer with a linear output, trained on error-to-signal ratio with pre-emphasis) follows Alec Wright et al., *Real-time black-box modelling with recurrent neural networks*, Proc. of the 22nd International Conference on Digital Audio Effects (DAFx-19), Birmingham, 2019.
- Running one trained network at any sample rate follows Alistair Carson et al., *Sample rate independent recurrent neural networks for audio effects processing*, Proc. of the 27th International Conference on Digital Audio Effects (DAFx24), Guildford, 2024.
- The networks were trained on this plugin's own circuit simulation. No recordings or captures of an amplifier were used.

## Software
- **JUCE 9** by Raw Material Software, used under the AGPLv3. https://juce.com
- **VST 3 SDK** by Steinberg Media Technologies. VST is a trade mark of Steinberg Media Technologies GmbH.

## Lettering
All under the SIL Open Font License 1.1. The licence texts are in `fonts/` and `skins/fonts/`, and inside each built-in skin.
- **Lato** by Łukasz Dziedzic (`fonts/Lato-OFL.txt`).
- **PT Sans** by ParaType: buttons and boxes in Fern green and Dark combo.
- **Crimson Text** by the Crimson Text Project Authors: buttons and boxes in Pressed specimen.
- **Arvo** by Anton Koovit: the "Bracken 40" lettering drawn into Fern green and Dark combo.

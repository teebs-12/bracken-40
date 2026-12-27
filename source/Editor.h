#pragma once
#include "Browser.h"
#include "SkinFile.h"
#include <optional>

// Where skins come from: three are built in, imported ones are kept in the plugin's own folder
namespace skins {
juce::File folder();                                         // imported skins
juce::StringArray builtIn();                                 // names of the built-in skins, the default first
juce::StringArray imported();                                // file names in the folder
Skin builtInSkin (int);
Skin load (const juce::String& choice, juce::String* problem = nullptr);  // a built-in name or an imported file name. A damaged or missing one gives the default, and says why
juce::String chosen(); void choose (const juce::String&);    // remembered for every project
}

class SkinLook : public juce::LookAndFeel_V4 {
public:
    const skins::Skin* skin = nullptr; juce::Colour warn { 0xffc8452c };
    void use (const skins::Skin&);
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override; void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override; juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override { auto l = LookAndFeel_V4::getSliderLayout (s); if (! s.isRotary()) l.sliderBounds = s.getLocalBounds().reduced (6, 0); return l; }
    juce::TextLayout noteLayout (const juce::String&) const; juce::FontOptions uiFont (float size, bool bold = false) const;
    void paintButton (juce::Graphics&, const skins::Style&, juce::Rectangle<float>, const juce::String&, bool on, bool over, bool down, std::optional<juce::Colour> ink = {}) const;
};

class AmpEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit AmpEditor (AmpProcessor&); ~AmpEditor() override; void paint (juce::Graphics&) override; void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override;
    void useSkin (const juce::String& choice); void setScale (float);       // also used by the tests
    juce::String importSkin (const juce::File&);                            // returns a problem, or nothing
    static constexpr float minScale = .55f, maxScale = 2.f;      // window size limits, as a share of the skin's own size
    const skins::Skin& currentSkin() const { return skin; } juce::Component& face() { return faceComp; } float scale() const { return scaleNow; }
    void showMenu();
    void openTuner (bool);  bool tunerShowing() const;  juce::String tunerReading() const;       // the reading is for the tests: note, octave and cents, or empty
private:
    struct Face : juce::Component { AmpEditor& e; explicit Face (AmpEditor& o) : e (o) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; } faceComp { *this };
    struct Knob : juce::Slider { AmpEditor& e; juce::String id; Knob (AmpEditor& o, const char* i) : juce::Slider (RotaryHorizontalVerticalDrag, NoTextBox), e (o), id (i) {} void paint (juce::Graphics&) override; };
    struct Button : juce::Button { AmpEditor& e; juce::String id; std::optional<juce::Colour> ink; Button (AmpEditor& o, const char* i, const char* text = "") : juce::Button (i), e (o), id (i) { setButtonText (text); } void paintButton (juce::Graphics&, bool, bool) override; };
    struct Slide : juce::Slider { AmpEditor& e; juce::String id; Slide (AmpEditor& o, const char* i) : juce::Slider (LinearHorizontal, NoTextBox), e (o), id (i) {} void paint (juce::Graphics&) override; };
    struct Selector : juce::Component, juce::SettableTooltipClient { AmpEditor& e; int from = 0; bool moved = false; explicit Selector (AmpEditor& o) : e (o) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; };
    struct Value : juce::Label { juce::Slider* s = nullptr; juce::String format; void update(); };
    void timerCallback() override; void layout(); void choose (int slot); void chooseElsewhere(); void say (const juce::String&); void pick (const char*, int); void toggleRoom(); void importAsk();
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    AmpProcessor& p; skins::Skin skin; SkinLook look; juce::TooltipWindow tips { this, 500 }; float scaleNow = 1; bool sizing = false;
    // The window takes any size the host gives it: the face scales to fit, centred, and any spare edge is the skin's own border colour.
    // Only the corner grip keeps the skin's shape exactly (a host dragging its own window edge would otherwise leave gaps)
    juce::Colour edge { edition::list::back }; juce::ComponentBoundsConstrainer cornerShape; std::unique_ptr<juce::ResizableCornerComponent> corner;
    Knob vol { *this, "volume" }, tre { *this, "treble" }, bass { *this, "bass" }, in { *this, "in" }, out { *this, "out" };
    Value values[5];
    Button bassIn { *this, "bassIn", "Bass" }, rhythmIn { *this, "rhythmIn", "Rhythm" };
    Button circuit[3] { { *this, "circuit0", "Vintage" }, { *this, "circuit1", "Cream" }, { *this, "circuit2", "Modern" } };
    Button cab { *this, "cab" }, load { *this, "load", "Amp loads pickup" }, hq { *this, "hq", "High quality" }, roomB { *this, "roomOn" }, version { *this, "version" };
    struct Slot { Button name, prev, next, clear; };
    Slot slot[3] { { { *this, "irA" }, { *this, "irAPrev", "<" }, { *this, "irANext", ">" }, { *this, "irAClear", "Clear" } }, { { *this, "irB" }, { *this, "irBPrev", "<" }, { *this, "irBNext", ">" }, { *this, "irBClear", "Clear" } },
                   { { *this, "irRoom" }, { *this, "irRoomPrev", "<" }, { *this, "irRoomNext", ">" }, { *this, "irRoomClear", "Clear" } } };
    Slide room { *this, "room" }, blend { *this, "blend" };
    Selector selector { *this };             // a pointer knob for the circuit, in skins that have one
    // The true-circuit switch: a small red jewel lamp beside each circuit's name. The one for the circuit you're on glows while the true circuit plays
    struct Lamp : juce::Button { AmpEditor& e; int i; bool lit = false; Lamp (AmpEditor& o, int k) : juce::Button ("trueLamp" + juce::String (k)), e (o), i (k) {} void paintButton (juce::Graphics&, bool over, bool down) override; bool hitTest (int, int) override; };
    Lamp lamps[3] { { *this, 0 }, { *this, 1 }, { *this, 2 } }; void toggleTrue (int circuit);
    struct Icon : juce::Button { AmpEditor& e; int kind; Icon (AmpEditor& o, int k, const char* n) : juce::Button (n), e (o), kind (k) {} void paintButton (juce::Graphics&, bool, bool) override; };
    Icon forkB { *this, 0, "tuner" }, skinsB { *this, 1, "skins" };       // beside the version number: the tuner, and the skins menu
    struct TunerPanel; std::unique_ptr<TunerPanel> tunerPanel; juce::Rectangle<float> noteArea;
    std::unique_ptr<SA> volA, treA, bassA, inA, outA, roomA, blendA; std::unique_ptr<BA> cabA, loadA, hqA;
    std::unique_ptr<juce::FileChooser> chooser; IRBrowser browser { p }; juce::String note; juce::uint32 noteUntil = 0; juce::String cabNote; float inM = 0, outM = 0; int pictureKey = -1;
};

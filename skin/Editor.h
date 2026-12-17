#pragma once
#include "Browser.h"
class Look : public juce::LookAndFeel_V4 {
public:
    Look(); void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override; void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    // pop-up notes: first line is the name, a line starting with ">" is a tip
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override; void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
};
// the three-position circuit switch: click a name, click the lever to step, or drag it
class CircuitSwitch : public juce::Component {
public:
    static constexpr int count = 3; std::function<void (int)> onPick; CircuitSwitch(); void setPosition (int); int position() const { return now; } void resized() override;
    struct Name : juce::Button { Name() : juce::Button ({}) {} void paintButton (juce::Graphics&, bool, bool) override; } names[count];
    struct Lever : juce::Component, juce::SettableTooltipClient { CircuitSwitch& s; int from = 0; bool moved = false; explicit Lever (CircuitSwitch& o) : s (o) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; } lever { *this };
private:
    int now = -1;
};
class AmpEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit AmpEditor (AmpProcessor&); ~AmpEditor() override; void paint (juce::Graphics&) override; void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override;
private:
    void timerCallback() override; void choose (int slot); void chooseElsewhere(); void say (const juce::String&); void setInput (int); void pick (const char*, int); void toggleRoom();
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Knob { juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow }; juce::Label l; std::unique_ptr<SA> a; };
    struct Slot { juce::TextButton name, prev { "<" }, next { ">" }, clear { "Clear" }; };
    AmpProcessor& p; Look look; juce::TooltipWindow tips { this, 500 }; Knob vol, tre, bass, in, out; juce::Slider blend { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox }; std::unique_ptr<SA> blendA; Slot slot[3]; juce::Slider room { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox }; juce::TextButton roomB { "Room" }; std::unique_ptr<SA> roomA;
    CircuitSwitch circuit; juce::TextButton bassIn { "Bass" }, rhythmIn { "Rhythm" }, cab { "Cab" }, load { "Amp loads pickup" }, hq { "High quality" }; std::unique_ptr<BA> cabA, loadA, hqA; std::unique_ptr<juce::FileChooser> chooser; IRBrowser browser { p }; juce::String note; juce::uint32 noteUntil = 0; juce::String cabNote; float inM = 0, outM = 0; juce::Rectangle<int> inBar, outBar, ampBox, cabBox;
};

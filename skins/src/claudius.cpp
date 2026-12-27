// Makes the Claudius skin's folder: the plain dark-and-gold window of v0.3.1, the first one, drawn as a skin.
// Every place and colour is the one v0.3.1's window used (780 by 496, two panels, gold rings round black knobs).
// claudiusskin <out folder> <fonts folder>      then: python3 skins/pack.py <out folder> skins/built/Claudius.brackenskin
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

static constexpr float S = 3;                                   // pictures at 3 times the design size
namespace col { const juce::Colour back (0xff1d1c1a), panel (0xff2a2825), line (0xff48443d), text (0xffece5d6), dim (0xffa59d8d), gold (0xffe0b04a), red (0xffe5694f), black (0xff111010); }
static juce::String hex (juce::Colour c) { return "#" + c.toDisplayString (false).toLowerCase(); }
static juce::var arr (std::initializer_list<double> v) { juce::Array<juce::var> a; for (double x : v) a.add (x); return a; }
static juce::var arr (juce::Rectangle<float> r) { return arr ({ r.getX(), r.getY(), r.getWidth(), r.getHeight() }); }
static juce::var obj (std::initializer_list<std::pair<const char*, juce::var>> kv) { auto* o = new juce::DynamicObject(); for (auto& [k, v] : kv) o->setProperty (k, v); return juce::var (o); }
static juce::Image picture (float w, float h, std::function<void (juce::Graphics&)> draw) { juce::Image im (juce::Image::ARGB, juce::roundToInt (w * S), juce::roundToInt (h * S), true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (S)); draw (g); return im; }
static void save (const juce::Image& im, const juce::File& f) { f.deleteFile(); if (auto o = f.createOutputStream()) juce::PNGImageFormat().writeImageToStream (im, *o); }

int main (int argc, char** argv) {
    if (argc < 3) { std::cout << "claudiusskin <out folder> <fonts folder>\n"; return 2; }
    juce::ScopedJuceInitialiser_GUI gui; const auto cwd = juce::File::getCurrentWorkingDirectory();
    const auto out = cwd.getChildFile (juce::String::fromUTF8 (argv[1])), fonts = cwd.getChildFile (juce::String::fromUTF8 (argv[2])); out.createDirectory();
    for (auto n : { "Lato-Regular.ttf", "Lato-Bold.ttf", "Lato-OFL.txt" }) if (! fonts.getChildFile (n).copyFileTo (out.getChildFile (n))) { std::cout << "can't copy " << n << "\n"; return 1; }
    auto face = [&] (const char* n) { juce::MemoryBlock m; fonts.getChildFile (n).loadFileAsData (m); return juce::Typeface::createSystemTypefaceFor (m.getData(), m.getSize()); };
    const auto regular = face ("Lato-Regular.ttf"), bold = face ("Lato-Bold.ttf");
    auto lato = [&] (float h, bool b = false) { return juce::FontOptions (b ? bold : regular).withHeight (h); };     // v0.3.1 sized its lettering by full height
    auto points = [&] (float h) { return (double) juce::Font (lato (h)).getHeightInPoints(); };                     // skins size theirs in points

    // where things go: v0.3.1's layout worked out (its resized(), at 780 by 496)
    const juce::Rectangle<float> ampBox (16, 50, 748, 218), cabBox (16, 280, 748, 200);
    const float bigX[] = { 206, 338, 470 }, bigY = 160, bigR = 56, bigDisc = 48, smallX[] = { 597, 699 }, smallY = 155, smallR = 39, smallDisc = 31;
    const juce::Rectangle<float> lever (30, 177, 28, 75);

    // ---- the background: panels, the title, every label and the knobs' black discs
    auto bg = picture (780, 496, [&] (juce::Graphics& g) {
        g.fillAll (col::back); for (auto b : { ampBox, cabBox }) { g.setColour (col::panel); g.fillRoundedRectangle (b, 8); }
        g.setColour (col::text); g.setFont (lato (24, true)); g.drawText ("Bracken 40", juce::Rectangle<float> (20, 12, 200, 30), juce::Justification::centredLeft);
        g.setColour (col::dim); g.setFont (lato (13)); g.drawText ("Input", juce::Rectangle<float> (30, 64, 96, 18), juce::Justification::centredLeft); g.drawText ("Circuit", juce::Rectangle<float> (30, lever.getY() - 20, 96, 18), juce::Justification::centredLeft);
        g.setColour (col::text); g.setFont (lato (15)); const char* big[] = { "Volume", "Treble", "Bass" };
        for (int i = 0; i < 3; ++i) { g.drawText (big[i], juce::Rectangle<float> (144 + 132.f * i, 72, 124, 22), juce::Justification::centred); g.setColour (col::black); g.fillEllipse (juce::Rectangle<float> (2 * bigDisc, 2 * bigDisc).withCentre ({ bigX[i], bigY })); g.setColour (col::text); }
        const char* small[] = { "Input level", "Output level" };
        for (int i = 0; i < 2; ++i) { g.drawText (small[i], juce::Rectangle<float> (548 + 102.f * i, 88, 98, 22), juce::Justification::centred); g.setColour (col::black); g.fillEllipse (juce::Rectangle<float> (2 * smallDisc, 2 * smallDisc).withCentre ({ smallX[i], smallY })); g.setColour (col::text); }
        g.setColour (col::line); g.fillRect (cabBox.getX() + 14, 414.f, cabBox.getWidth() - 28, 1.f);
    });
    save (bg, out.getChildFile ("background.png"));

    // ---- the knobs' pointers, which turn; the ring round each knob is drawn by the plugin, lit up to the value
    auto pointer = [&] (float r) { const float d = 2 * (r + 2); return picture (d, d, [&] (juce::Graphics& g) { juce::Path n; n.addRoundedRectangle (-1.75f, -r + 11, 3.5f, r * .4f, 1.5f); g.setColour (col::text); g.fillPath (n, juce::AffineTransform::translation (d / 2, d / 2)); }); };
    save (pointer (bigR), out.getChildFile ("pointer-big.png")); save (pointer (smallR), out.getChildFile ("pointer-small.png"));

    // ---- the circuit lever in each of its three places
    for (int now = 0; now < 3; ++now) save (picture (lever.getWidth(), lever.getHeight(), [&] (juce::Graphics& g) {
        const auto r = juce::Rectangle<float> (lever.getWidth(), lever.getHeight()).reduced (1, 2); const float h = lever.getHeight() / 3;
        g.setColour (col::black); g.fillRoundedRectangle (r, 6); g.setColour (col::line); g.drawRoundedRectangle (r, 6, 1);
        for (int i = 0; i < 3; ++i) g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ r.getCentreX(), h * (i + .5f) }));
        const auto b = juce::Rectangle<float> (r.getWidth() - 6, h - 5).withCentre ({ r.getCentreX(), h * (now + .5f) }); g.setColour (col::gold); g.fillRoundedRectangle (b, 4);
        g.setColour (col::black.withAlpha (.55f)); for (int k = -1; k <= 1; ++k) g.fillRect (juce::Rectangle<float> (b.getWidth() - 8, 1.5f).withCentre ({ b.getCentreX(), b.getCentreY() + k * 4.f }));
    }), out.getChildFile ("lever" + juce::String (now) + ".png"));

    // ---- skin.json
    auto button = [&] (float h) { return obj ({ { "kind", "button" }, { "flat", true }, { "font", "Lato 400" }, { "size", points (h) }, { "corner", 5 }, { "off", hex (col::back) }, { "on", hex (col::gold) }, { "offInk", hex (col::text) }, { "onInk", hex (col::back) }, { "line", hex (col::line) } }); };
    auto slider = obj ({ { "kind", "slider" }, { "thumbShape", "round" }, { "track", 5.5 }, { "thumbSize", 11 }, { "well", hex (col::line) }, { "fill", "#e0b04a80" }, { "thumb", hex (col::gold) } });
    auto styles = obj ({ { "button", button (16) }, { "buttonSmall", button (13.2f) }, { "slider", slider },
        { "value", obj ({ { "kind", "text" }, { "font", "Lato 400" }, { "size", points (15) }, { "ink", hex (col::text) } }) },
        { "small", obj ({ { "kind", "text" }, { "font", "Lato 400" }, { "size", points (13) }, { "ink", hex (col::dim) } }) },
        { "circuitName", obj ({ { "kind", "text" }, { "font", "Lato 400" }, { "onFont", "Lato 700" }, { "size", points (15) }, { "ink", hex (col::dim) }, { "overInk", hex (col::text) }, { "onInk", hex (col::gold) }, { "noUnderline", true } }) },
        { "meter", obj ({ { "kind", "meter" }, { "well", hex (col::line) }, { "fill", hex (col::gold) } }) },
        { "knobBig", obj ({ { "kind", "knob" }, { "layers", juce::Array<juce::var> { obj ({ { "file", "pointer-big.png" }, { "turns", true } }) } } }) },
        { "knobSmall", obj ({ { "kind", "knob" }, { "layers", juce::Array<juce::var> { obj ({ { "file", "pointer-small.png" }, { "turns", true } }) } } }) } });
    auto* controls = new juce::DynamicObject();
    auto add = [&] (const char* id, juce::var v) { controls->setProperty (id, v); };
    auto knob = [&] (const char* id, float x, float y, float r, const char* style) { add (id, obj ({ { "type", "knob" }, { "centre", arr ({ x, y }) }, { "radius", r + 2 }, { "style", style }, { "sweep", arr ({ -144, 144 }) },
        { "arc", obj ({ { "r", r }, { "w", 4 }, { "track", hex (col::line) }, { "fill", hex (col::gold) } }) } })); };
    auto text = [&] (const char* id, juce::Rectangle<float> r, const char* style, const char* align, const char* format = nullptr) { auto v = obj ({ { "type", "text" }, { "rect", arr (r) }, { "style", style }, { "align", align } }); if (format) v.getDynamicObject()->setProperty ("format", format); add (id, v); };
    auto btn = [&] (const char* id, juce::Rectangle<float> r, const char* t, const char* style = "button") { add (id, obj ({ { "type", "button" }, { "rect", arr (r) }, { "style", style }, { "text", t } })); };
    const char* bigId[] = { "volume", "treble", "bass" }; const char* bigValue[] = { "volumeValue", "trebleValue", "bassValue" };
    for (int i = 0; i < 3; ++i) { knob (bigId[i], bigX[i], bigY, bigR, "knobBig"); text (bigValue[i], { 171 + 132.f * i, 226, 70, 20 }, "value", "center", "%.1f"); }
    knob ("in", smallX[0], smallY, smallR, "knobSmall"); knob ("out", smallX[1], smallY, smallR, "knobSmall");
    text ("inValue", { 562, 200, 70, 20 }, "value", "center", "%.1f"); text ("outValue", { 664, 200, 70, 20 }, "value", "center", "%.1f");
    add ("inMeter", obj ({ { "type", "meter" }, { "rect", arr ({ 554, 224, 86, 6 }) }, { "style", "meter" } })); add ("outMeter", obj ({ { "type", "meter" }, { "rect", arr ({ 656, 224, 86, 6 }) }, { "style", "meter" } }));
    btn ("bassIn", { 30, 84, 96, 30 }, "Bass"); btn ("rhythmIn", { 30, 119, 96, 30 }, "Rhythm");
    const char* names[] = { "Vintage", "Cream", "Modern" };
    for (int i = 0; i < 3; ++i) add (("circuit" + juce::String (i)).toRawUTF8(), obj ({ { "type", "text" }, { "rect", arr ({ 66, lever.getY() + 25.f * i, 60, 25 }) }, { "style", "circuitName" }, { "align", "left" }, { "text", names[i] } }));
    add ("circuitLever", obj ({ { "type", "picture" }, { "rect", arr (lever) }, { "param", "sag" }, { "pictures", juce::Array<juce::var> { "lever0.png", "lever1.png", "lever2.png" } } }));
    add ("circuit", obj ({ { "type", "selector" }, { "rect", arr (lever) }, { "axis", "down" } }));
    btn ("cab", { 30, 294, 150, 32 }, "Cab: built-in"); btn ("load", { 30, 334, 150, 28 }, "Amp loads pickup"); btn ("hq", { 30, 370, 150, 28 }, "High quality");
    btn ("roomOn", { 30, 422, 150, 22 }, "Room: 35%", "buttonSmall"); add ("room", obj ({ { "type", "slider" }, { "rect", arr ({ 38, 444, 133, 22 }) }, { "style", "slider" } }));
    const char* slots[] = { "irA", "irB", "irRoom" }; const char* empty[] = { "Load IR A...", "Load IR B (optional, to blend with A)...", "Built-in studio room. Click to load your own..." }; const float rowY[] = { 294, 334, 428 };
    for (int i = 0; i < 3; ++i) { const juce::String s (slots[i]); const float y = rowY[i];
        btn (slots[i], { 198, y, 412, 32 }, empty[i]); btn ((s + "Prev").toRawUTF8(), { 616, y, 32, 32 }, "<"); btn ((s + "Next").toRawUTF8(), { 652, y, 32, 32 }, ">"); btn ((s + "Clear").toRawUTF8(), { 690, y, 60, 32 }, "Clear"); }
    add ("blend", obj ({ { "type", "slider" }, { "rect", arr ({ 228, 374, 492, 28 }) }, { "style", "slider" } }));
    text ("note", { 198, 374, 552, 28 }, "small", "left");
    text ("version", { 684, 12, 46, 30 }, "small", "right");
    add ("tuner", obj ({ { "type", "area" }, { "rect", arr ({ 660, 17, 20, 20 }) } }));
    add ("skinMenu", obj ({ { "type", "area" }, { "rect", arr ({ 738, 19, 24, 16 }) } }));
    const auto colours = obj ({ { "listPanel", hex (col::panel) }, { "listBack", hex (col::back) }, { "listText", hex (col::text) }, { "listGold", hex (col::gold) }, { "listDim", hex (col::dim) }, { "listLine", hex (col::line) }, { "listThumb", "#6b6557" }, { "warn", hex (col::red) } });
    juce::Array<juce::var> files { "pointer-big.png", "pointer-small.png", "lever0.png", "lever1.png", "lever2.png" };
    const auto skin = obj ({ { "name", "Claudius" }, { "size", arr ({ 780, 496 }) }, { "scale", S }, { "background", "background.png" }, { "files", files }, { "colours", colours },
        { "fonts", obj ({ { "Lato 400", "Lato-Regular.ttf" }, { "Lato 700", "Lato-Bold.ttf" } }) }, { "styles", styles }, { "controls", juce::var (controls) } });
    out.getChildFile ("skin.json").replaceWithText (juce::JSON::toString (skin));
    std::cout << out.getFullPathName() << "\n"; return 0;
}

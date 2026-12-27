#include "Editor.h"
#include "Tuner.h"
// The window: a skin's picture with the controls on top. It's drawn at the skin's own size, then scaled as a whole,
// so dragging the corner (55% to 200%) keeps every skin's shape and stays sharp.

// ---- where skins come from
namespace skins {
static juce::File home() { if (IRBrowser::notesFolder() != juce::File()) return IRBrowser::notesFolder(); auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory); if (ui::onMac) d = d.getChildFile ("Application Support"); return d.getChildFile (edition::name); }
juce::File folder() { return home().getChildFile ("Skins"); }
struct Built { const char* name; const char* data; int size; };
static const Built built[] = { { "Fern green", PluginData::FernGreen_brackenskin, PluginData::FernGreen_brackenskinSize }, { "Pressed specimen", PluginData::PressedSpecimen_brackenskin, PluginData::PressedSpecimen_brackenskinSize }, { "Dark combo", PluginData::DarkCombo_brackenskin, PluginData::DarkCombo_brackenskinSize }, { "Claudius", PluginData::Claudius_brackenskin, PluginData::Claudius_brackenskinSize } };
juce::StringArray builtIn() { juce::StringArray a; for (auto& b : built) a.add (b.name); return a; }
juce::StringArray imported() {
    juce::StringArray a; for (auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.brackenskin")) if (! f.getFileName().startsWithChar ('.')) a.add (f.getFileName()); a.sortNatural(); return a;
}
Skin builtInSkin (int i) { auto& b = built[juce::jlimit (0, (int) std::size (built) - 1, i)]; return Skin::fromZip (new juce::MemoryInputStream (b.data, (size_t) b.size, false), b.name); }
Skin load (const juce::String& choice, juce::String* problem) {
    const int i = builtIn().indexOf (choice); if (i >= 0) return builtInSkin (i);
    Skin s; const auto f = folder().getChildFile (choice);
    if (choice.isEmpty() || juce::File::createLegalFileName (choice) != choice || ! f.existsAsFile()) s.problem = "it's no longer in the skins folder";
    else s = Skin::fromZip (f.createInputStream().release(), f.getFileNameWithoutExtension());
    if (s.ok()) return s; if (problem != nullptr) *problem = s.problem.isNotEmpty() ? s.problem : juce::String ("it can't be read"); return builtInSkin (0);
}
static juce::File choiceFile() { return home().getChildFile ("skin.txt"); }
juce::String chosen() { const auto s = choiceFile().loadFileAsString().trim(); return s.isNotEmpty() ? s : builtIn()[0]; }
void choose (const juce::String& s) { if (chosen() != s && home().createDirectory()) choiceFile().replaceWithText (s); }
}

// ---- drawing helpers
static juce::Colour mul (juce::Colour c, float f) { auto ch = [f] (juce::uint8 v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (v * f)); }; return juce::Colour (ch (c.getRed()), ch (c.getGreen()), ch (c.getBlue()), c.getAlpha()); }
static juce::Justification justify (const juce::String& a) { return a == "left" ? juce::Justification::centredLeft : a == "right" ? juce::Justification::centredRight : juce::Justification::centred; }
// a skin's value format: text with one %f in it, such as "VOLUME  %.1f". Only that is read, so a skin can't misuse it
static juce::String formatValue (const juce::String& f, double v) {
    int places = 1; juce::String before, after; const int i = f.indexOfChar ('%');
    if (i >= 0) { int j = i + 1; if (f[j] == '.' && juce::CharacterFunctions::isDigit (f[j + 1])) { places = f[j + 1] - '0'; j += 2; } if (f[j] == 'f') { before = f.substring (0, i); after = f.substring (j + 1); } else before = f; } else before = f.isEmpty() ? juce::String() : f;
    places = juce::jlimit (0, 3, places); if (std::abs (v) < .5 * std::pow (10.0, -places)) v = 0; return before + juce::String (v, places) + after;
}

// ---- the look: buttons, notes and menus in the skin's colours and lettering
void SkinLook::use (const skins::Skin& s) {
    skin = &s; const auto& b = s.style (s.get ("irA") != nullptr ? s.get ("irA")->style : juce::String());
    const auto off = b.col ("off", juce::Colour (0xff1d1c1a)), offInk = b.col ("offInk", juce::Colour (0xffece5d6)), on = b.col ("on", juce::Colour (0xffe0b04a)), line = b.col ("line", juce::Colour (0xff48443d));
    namespace L = edition::list; L::panel = s.colour ("listPanel", mul (off, 1.15f)); L::back = s.colour ("listBack", mul (off, .8f)); L::text = s.colour ("listText", offInk); L::gold = s.colour ("listGold", on); L::dim = s.colour ("listDim", offInk.withAlpha (.62f)); L::line = s.colour ("listLine", line); L::thumb = s.colour ("listThumb", line.brighter (.2f));
    warn = s.colour ("warn", juce::Colour (0xffc8452c));
    setColour (juce::TextButton::textColourOffId, offInk); setColour (juce::TextButton::textColourOnId, b.col ("onInk", juce::Colour (0xff1d1c1a))); setColour (juce::Label::textColourId, offInk);
    setColour (juce::TooltipWindow::backgroundColourId, L::back); setColour (juce::TooltipWindow::textColourId, L::text);
    setColour (juce::PopupMenu::backgroundColourId, L::back); setColour (juce::PopupMenu::textColourId, L::text); setColour (juce::PopupMenu::headerTextColourId, L::gold); setColour (juce::PopupMenu::highlightedBackgroundColourId, L::gold); setColour (juce::PopupMenu::highlightedTextColourId, L::back);
    setColour (juce::ScrollBar::thumbColourId, L::thumb); setColour (juce::TextEditor::backgroundColourId, L::back); setColour (juce::TextEditor::textColourId, L::text); setColour (juce::TextEditor::highlightColourId, L::gold.withAlpha (.4f)); setColour (juce::TextEditor::outlineColourId, L::gold); setColour (juce::TextEditor::focusedOutlineColourId, L::gold); setColour (juce::CaretComponent::caretColourId, L::text);
    // the skin's lettering for everything else in the window
    auto face = [&] (bool bold) -> juce::Typeface::Ptr { const auto key = b.v.getProperty ("font", {}).toString(); const auto family = key.upToLastOccurrenceOf (" ", false, false);
        for (auto k : bold ? juce::StringArray { family + " 700", family + " 600", key } : juce::StringArray { family + " 400", key }) if (auto i = s.fonts.find (k); i != s.fonts.end()) return i->second; return nullptr; };
    ui::skinFace (false) = face (false); ui::skinFace (true) = face (true);
    setDefaultSansSerifTypeface (ui::skinFace (false));
}
juce::FontOptions SkinLook::uiFont (float size, bool bold) const { return ui::font (size, bold); }
void SkinLook::paintButton (juce::Graphics& g, const skins::Style& st, juce::Rectangle<float> r, const juce::String& text, bool on, bool over, bool down, std::optional<juce::Colour> ink) const {
    auto c = on ? st.col ("on", edition::list::gold) : st.col ("off", edition::list::back); if (over) c = mul (c, 1.07f); if (down) c = mul (c, .9f); const float corner = st.num ("corner", 3.5f);
    if ((bool) st.v.getProperty ("flat", false)) {      // plain: one colour and a thin line, as in the original window
        if (over && ! on) c = c.brighter (.12f); g.setColour (c); g.fillRoundedRectangle (r.reduced (.5f), corner); g.setColour (on ? c : st.col ("line", edition::list::line)); g.drawRoundedRectangle (r.reduced (.5f), corner, 1.f);
    } else {
    if (on) { juce::Path p; p.addRoundedRectangle (r, corner); juce::DropShadow (juce::Colours::black.withAlpha (.4f), 4, { 0, 1 }).drawForPath (g, p); }
    g.setGradientFill (juce::ColourGradient (mul (c, on ? 1.12f : .9f), 0, r.getY(), mul (c, on ? .86f : 1.05f), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, corner);
    g.setColour (on ? mul (c, .6f).withMultipliedAlpha (.9f) : st.col ("line", edition::list::line)); g.drawRoundedRectangle (r.reduced (.5f), corner, 1.f);
    if (on) { g.setColour (juce::Colours::white.withAlpha (.28f)); g.drawLine (r.getX() + 4, r.getY() + 1.6f, r.getRight() - 4, r.getY() + 1.6f, 1.f); } }
    if (text.isEmpty() || skin == nullptr) return;
    const auto shown = (bool) st.v.getProperty ("upper", false) ? text.toUpperCase() : text; auto f = juce::Font (skin->font (st)); const float w = juce::GlyphArrangement::getStringWidth (f, shown); if (w > r.getWidth() - 14) f = juce::Font (skin->font (st).withPointHeight (st.num ("size", 13) * (r.getWidth() - 14) / w));
    g.setFont (f); g.setColour (ink ? *ink : on ? st.col ("onInk", edition::list::back) : st.col ("offInk", edition::list::text)); g.drawText (shown, r.translated (0, .5f), juce::Justification::centred, false);
}
void SkinLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    if (skin == nullptr) return LookAndFeel_V4::drawButtonBackground (g, b, {}, over, down);
    const auto* c = skin->get ("irA"); paintButton (g, skin->style (c ? c->style : juce::String()), b.getLocalBounds().toFloat(), {}, b.getToggleState(), over, down);
}
juce::Font SkinLook::getTextButtonFont (juce::TextButton& b, int h) { if (skin != nullptr) if (const auto* c = skin->get ("irA")) return juce::Font (skin->font (skin->style (c->style))); return LookAndFeel_V4::getTextButtonFont (b, h); }
juce::TextLayout SkinLook::noteLayout (const juce::String& t) const {
    juce::AttributedString a; a.setWordWrap (juce::AttributedString::byWord); a.setLineSpacing (2.f); const auto lines = juce::StringArray::fromLines (t);
    for (int i = 0; i < lines.size(); ++i) { const bool tip = lines[i].startsWithChar ('>'); a.append ((i ? "\n" : "") + (tip ? lines[i].substring (1).trim() : lines[i]), uiFont (i == 0 ? 16.f : 15.f, i == 0), tip ? edition::list::gold : edition::list::text); }
    juce::TextLayout l; l.createLayout (a, 300.f); return l;
}
juce::Rectangle<int> SkinLook::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> area) {
    const auto l = noteLayout (t); const int w = (int) std::ceil (l.getWidth()) + 26, h = (int) std::ceil (l.getHeight()) + 20;
    const int x = at.x + 14 + w > area.getRight() ? at.x - 14 - w : at.x + 14, y = at.y + 20 + h > area.getBottom() ? at.y - 12 - h : at.y + 20; return juce::Rectangle<int> (x, y, w, h).constrainedWithin (area.reduced (6));
}
void SkinLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) {
    auto r = juce::Rectangle<int> (w, h).toFloat(); g.setColour (edition::list::back); g.fillRect (r); g.setColour (edition::list::gold); g.drawRect (r, 1.f); noteLayout (t).draw (g, r.reduced (13, 10));
}

// ---- the controls
void AmpEditor::Knob::paint (juce::Graphics& g) {
    const auto* c = e.skin.get (id); if (c == nullptr) return; auto k = e.skin.knobs.find (c->style); if (k == e.skin.knobs.end()) return;
    const float pos = (float) valueToProportionOfLength (getValue()), a = juce::degreesToRadians (c->sweep0 + pos * (c->sweep1 - c->sweep0)); const auto mid = getLocalBounds().toFloat().getCentre();
    if (const auto arc = c->v["arc"]; arc.isObject()) {      // optional: a ring around the knob, lit up to the value
        const float r = (float) (double) arc.getProperty ("r", c->radius), w = (float) (double) arc.getProperty ("w", 4.0), a0 = juce::degreesToRadians (c->sweep0); const juce::PathStrokeType st (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path t; t.addCentredArc (mid.x, mid.y, r, r, 0, a0, juce::degreesToRadians (c->sweep1), true); g.setColour (skins::parseColour (arc["track"].toString(), edition::list::line)); g.strokePath (t, st);
        juce::Path v; v.addCentredArc (mid.x, mid.y, r, r, 0, a0, a, true); g.setColour (skins::parseColour (arc["fill"].toString(), edition::list::gold)); g.strokePath (v, st); }
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    for (auto& l : k->second) { if (! l.image.isValid()) continue; const float s = 1.f / e.skin.scale; auto t = juce::AffineTransform::translation (-l.image.getWidth() / 2.f, -l.image.getHeight() / 2.f).scaled (s); if (l.turns) t = t.rotated (a); g.drawImageTransformed (l.image, t.translated (mid)); }
}
void AmpEditor::Button::paintButton (juce::Graphics& g, bool over, bool down) {
    const auto* c = e.skin.get (id); if (c == nullptr) return;
    if (c->type == "jack") { auto i = e.skin.images.find (getToggleState() ? c->plugged : c->empty); if (i == e.skin.images.end() || ! i->second.isValid()) return; const auto& im = i->second; const float s = 1.f / e.skin.scale;
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImageTransformed (im, juce::AffineTransform::translation (-im.getWidth() / 2.f, -im.getHeight() / 2.f).scaled (s).translated (getLocalBounds().toFloat().getCentre()));
        if (over && ! getToggleState()) { g.setColour (juce::Colours::white.withAlpha (.08f)); g.fillEllipse (getLocalBounds().toFloat().withSizeKeepingCentre (c->radius * 1.9f, c->radius * 1.9f)); } return; }
    const auto& st = e.skin.style (c->style);
    if (c->type == "text") { const bool lit = getToggleState() && st.v.hasProperty ("onInk"); auto f = e.skin.font (st); if (lit && st.v.hasProperty ("onFont")) if (auto i = e.skin.fonts.find (st.v["onFont"].toString()); i != e.skin.fonts.end()) f = f.withTypeface (i->second);
        g.setFont (f); g.setColour (lit ? st.col ("onInk") : over && st.v.hasProperty ("overInk") ? st.col ("overInk") : st.col ("ink", edition::list::text).withMultipliedAlpha (over || st.v.hasProperty ("overInk") ? 1.f : .85f)); g.drawText (getButtonText(), getLocalBounds(), justify (c->align), false);
        if (over && ! (bool) st.v.getProperty ("noUnderline", false)) { const auto f = juce::Font (e.skin.font (st)); const float w = juce::GlyphArrangement::getStringWidth (f, getButtonText()); const auto r = getLocalBounds().toFloat(); const float x = c->align == "right" ? r.getRight() - w : c->align == "left" ? r.getX() : r.getCentreX() - w / 2; g.fillRect (x, r.getCentreY() + f.getAscent() * .55f, w, .8f); } return; }
    e.look.paintButton (g, st, getLocalBounds().toFloat(), getButtonText(), getToggleState(), over && isEnabled(), down, ink);
}
void AmpEditor::Slide::paint (juce::Graphics& g) {
    const auto* c = e.skin.get (id); if (c == nullptr) return; const auto& st = e.skin.style (c->style);
    const auto r = getLocalBounds().toFloat().reduced (6, 0); const float v = (float) valueToProportionOfLength (getValue()), y = r.getCentreY(), x = r.getX() + r.getWidth() * v;
    if (st.v.getProperty ("thumbShape", {}).toString() == "round") {      // a round thumb on a thin track, as in the original window
        const float t = st.num ("track", 5.5f), d = st.num ("thumbSize", 12); g.setColour (st.col ("well", edition::list::line)); g.fillRoundedRectangle (r.getX(), y - t / 2, r.getWidth(), t, t / 2);
        g.setColour (st.col ("fill", edition::list::gold)); g.fillRoundedRectangle (r.getX(), y - t / 2, x - r.getX(), t, t / 2); g.setColour (st.col ("thumb", edition::list::gold)); g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ x, y })); return; }
    g.setColour (st.col ("well", edition::list::back)); g.fillRoundedRectangle (r.getX(), y - 2.5f, r.getWidth(), 5, 2.5f); g.setColour (st.col ("fill", edition::list::gold)); g.fillRoundedRectangle (r.getX(), y - 2.5f, r.getWidth() * v, 5, 2.5f);
    juce::Path t; t.addRoundedRectangle (x - 5, y - 9, 10, 18, 3); juce::DropShadow (juce::Colours::black.withAlpha (.6f), 3, { 0, 1 }).drawForPath (g, t); g.setColour (st.col ("thumb", edition::list::text)); g.fillPath (t);
    g.setColour (st.col ("thumbLine", edition::list::back)); g.fillRect (x - .8f, y - 6, 1.6f, 12.f);
}
static int circuitNow (AmpProcessor& p) { return juce::jlimit (0, 2, juce::roundToInt (p.params.getRawParameterValue ("sag")->load())); }
void AmpEditor::Selector::paint (juce::Graphics& g) {
    const auto* c = e.skin.get ("circuit"); if (c == nullptr || c->stops.empty()) return; auto k = e.skin.knobs.find (c->style); if (k == e.skin.knobs.end()) return;
    const float a = juce::degreesToRadians (c->stops[(size_t) juce::jmin ((int) c->stops.size() - 1, circuitNow (e.p))]); const auto mid = getLocalBounds().toFloat().getCentre(); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    for (auto& l : k->second) { if (! l.image.isValid()) continue; auto t = juce::AffineTransform::translation (-l.image.getWidth() / 2.f, -l.image.getHeight() / 2.f).scaled (1.f / e.skin.scale); if (l.turns) t = t.rotated (a); g.drawImageTransformed (l.image, t.translated (mid)); }
}
void AmpEditor::Selector::mouseDown (const juce::MouseEvent&) { from = circuitNow (e.p); moved = false; }
void AmpEditor::Selector::mouseDrag (const juce::MouseEvent& m) { const auto* c = e.skin.get ("circuit"); const bool down = c != nullptr && c->v["axis"].toString() == "down";      // "down": a lever, Vintage at the top
    const int d = down ? m.getDistanceFromDragStartY() : m.getDistanceFromDragStartX() - m.getDistanceFromDragStartY(); if (! moved && std::abs (d) < 8) return; moved = true; const int i = juce::jlimit (0, 2, from + juce::roundToInt (d / 26.f)); if (i != circuitNow (e.p)) { e.pick ("sag", i); e.timerCallback(); } }
void AmpEditor::Selector::mouseUp (const juce::MouseEvent& m) { if (! moved && m.mouseWasClicked()) { e.pick ("sag", (from + 1) % 3); e.timerCallback(); } }
bool AmpEditor::Lamp::hitTest (int x, int y) { return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= 8.5f; }
void AmpEditor::Lamp::paintButton (juce::Graphics& g, bool over, bool) {      // a pilot-light jewel in a chrome rim; lit, it glows
    using C = juce::Colour; const auto c = getLocalBounds().toFloat().getCentre(); const float r = 3.6f; auto disc = [&] (float rad) { return juce::Rectangle<float> (2 * rad, 2 * rad).withCentre (c); };
    if (lit) { juce::ColourGradient h (C (255, 80, 45).withAlpha (.95f), c, C (255, 40, 20).withAlpha (0.f), c.translated (r * 5.5f, 0), true); h.addColour (.3, C (255, 55, 30).withAlpha (.5f)); g.setGradientFill (h); g.fillEllipse (disc (r * 5.5f)); }
    if (over) { g.setColour (C (255, 236, 220).withAlpha (lit ? .5f : .35f)); g.drawEllipse (disc (r + 2.4f), .8f); }
    juce::ColourGradient b (C (0xfff4f1ea), c.x - r, c.y - r, C (0xff4a463f), c.x + r, c.y + r, false); b.addColour (.5, C (0xff9b968c)); g.setGradientFill (b); g.fillEllipse (disc (r + 1.1f));
    const juce::Point<float> hi (c.x - r * .3f, c.y - r * .35f);
    juce::ColourGradient j (lit ? C (0xfffffaf2) : C (0xffd0675a), hi, lit ? C (0xffff2a12) : C (0xff3e0906), hi.translated (r * 1.3f, 0), true); j.addColour (lit ? .45 : .4, lit ? C (0xffff7a55) : C (0xff8e2117));
    g.setGradientFill (j); g.fillEllipse (disc (r));
    if (! lit) { g.setColour (C (255, 190, 170).withAlpha (.22f)); for (int k = 0; k < 3; ++k) { const float a = k * juce::MathConstants<float>::pi / 3, dx = std::cos (a) * r * .8f, dy = std::sin (a) * r * .8f; g.drawLine (c.x - dx, c.y - dy, c.x + dx, c.y + dy, .5f); } }
    g.setColour (juce::Colours::white.withAlpha (.85f)); g.fillEllipse (juce::Rectangle<float> (r * .44f, r * .44f).withCentre ({ c.x - r * .35f, c.y - r * .4f }));
}
void AmpEditor::toggleTrue (int i) {      // the lamp of the circuit you're on switches it; another circuit's lamp goes to that circuit in the true circuit
    auto* t = p.params.getRawParameterValue ("trueCircuit"); if (t == nullptr) return; const bool on = t->load() > .5f;
    if (i == circuitNow (p)) pick ("trueCircuit", on ? 0 : 1); else { pick ("sag", i); if (! on) pick ("trueCircuit", 1); }
    timerCallback();
}
void AmpEditor::Value::update() { if (s != nullptr && ! isBeingEdited()) setText (formatValue (format, s->getValue()), juce::dontSendNotification); }

// ---- the window
// ---- the tuner, full-window over the skin (as in many amp plugins: click the fork, tune, click it again)
static juce::File tunerDefault() { return skins::folder().getParentDirectory().getChildFile ("tuner.txt"); }      // the last reference pitch used, for new copies
struct AmpEditor::TunerPanel : juce::Component, private juce::Timer {
    AmpEditor& e; juce::TextButton minus { "-" }, plus { "+" }, presets[3] { juce::TextButton ("432"), juce::TextButton ("440"), juce::TextButton ("444") }, mute { "Mute while tuning" }, close { "Close" };
    static constexpr float preset[3] { 432, 440, 444 };
    std::vector<float> raw, x; float hz = 0, cents = 0, recent[3] {}; int nRecent = 0; bool have = false; juce::uint32 lastSeen = 0; juce::Rectangle<float> valueArea, labelArea; float shownA4 = 0;
    explicit TunerPanel (AmpEditor& o) : e (o) {
        for (auto* b : { &minus, &plus, &mute, &close }) addAndMakeVisible (*b); for (auto& b : presets) addAndMakeVisible (b);
        minus.onClick = [this] { setA4 (a4() - 1); }; plus.onClick = [this] { setA4 (a4() + 1); };
        for (int i = 0; i < 3; ++i) presets[i].onClick = [this, i] { setA4 (preset[i]); };
        mute.onClick = [this] { e.p.tunerMute = ! e.p.tunerMute.load(); e.p.params.state.setProperty ("tunerMute", e.p.tunerMute.load(), nullptr); refresh(); };
        close.onClick = [this] { e.openTuner (false); };
        minus.setTooltip ("Lower\nThe reference pitch, 1 Hz at a time."); plus.setTooltip ("Higher\nThe reference pitch, 1 Hz at a time.");
        presets[0].setTooltip ("A = 432 Hz\nAn alternative some players prefer."); presets[1].setTooltip ("A = 440 Hz\nThe usual standard."); presets[2].setTooltip ("A = 444 Hz\nA little higher, as some orchestras and players use.");
        mute.setTooltip ("Mute while tuning\nSilences the amp while the tuner is open.\n> The sound comes back when you close the tuner."); close.setTooltip ("Close the tuner\n> Esc, or the fork button, closes it too.");
        setWantsKeyboardFocus (true);
    }
    float a4() const { return (float) (double) e.p.params.state.getProperty ("tunerA4", 440.0); }
    void setA4 (float v) { v = juce::jlimit (tuner::lowestA4, tuner::highestA4, std::round (v)); e.p.params.state.setProperty ("tunerA4", v, nullptr); if (tunerDefault().getParentDirectory().createDirectory()) tunerDefault().replaceWithText (juce::String (v, 0)); refresh(); }
    void refresh() { for (int i = 0; i < 3; ++i) presets[i].setToggleState (a4() == preset[i], juce::dontSendNotification); mute.setToggleState (e.p.tunerMute.load(), juce::dontSendNotification); repaint(); }
    void start() { have = false; nRecent = 0; refresh(); startTimerHz (20); }
    void stop() { stopTimer(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { e.openTuner (false); return true; } return false; }
    void timerCallback() override { if (a4() != shownA4 || e.p.tunerMute.load() != mute.getToggleState()) { shownA4 = a4(); refresh(); } read(); }
    void read() {          // about 85 ms of the input, brought to about 24 kHz, then YIN
        const double sr = e.p.tunerRate.load(); const int d = std::max (1, (int) std::lround (sr / 24000)), n = 2048; raw.resize ((size_t) (n * d)); x.resize ((size_t) n); e.p.tunerLatest (raw.data(), n * d);
        for (int i = 0; i < n; ++i) { float s = 0; for (int k = 0; k < d; ++k) s += raw[(size_t) (i * d + k)]; x[(size_t) i] = s / (float) d; }
        const auto r = tuner::detect (x.data(), n, sr / d); const auto now = juce::Time::getMillisecondCounter();
        if (r.hz > 0) {
            recent[nRecent++ % 3] = r.hz; float m = r.hz; if (nRecent >= 3) { float a = recent[0], b = recent[1], c = recent[2]; m = std::max (std::min (a, b), std::min (std::max (a, b), c)); }      // the middle of the last three readings
            const auto was = have ? tuner::noteFor (hz, a4()) : tuner::Note(); hz = m; const auto nt = tuner::noteFor (hz, a4());
            cents = have && was.name == nt.name && was.octave == nt.octave ? cents + .45f * (nt.cents - cents) : nt.cents; have = true; lastSeen = now;
        } else if (have && now - lastSeen > 700) { have = false; nRecent = 0; }
        repaint();
    }
    juce::String reading() const { if (! have) return {}; const auto nt = tuner::noteFor (hz, a4()); return nt.name + juce::String (nt.octave) + " " + juce::String (cents, 1); }
    void resized() override {
        const auto r = getLocalBounds().toFloat().reduced (22); close.setBounds (juce::Rectangle<float> (r.getRight() - 104, r.getY() + 12, 90, 28).toNearestInt());
        const float h = 30, y = r.getBottom() - 22 - h, cx = r.getCentreX(); float at = cx - 320;
        auto next = [&] (float w) { const juce::Rectangle<float> b (at, y, w, h); at += w; return b; };
        labelArea = next (92); minus.setBounds (next (34).toNearestInt()); valueArea = next (80); plus.setBounds (next (34).toNearestInt()); at += 24;
        for (auto& b : presets) { b.setBounds (next (56).toNearestInt()); at += 8; } at += 16; mute.setBounds (next (170).toNearestInt());
    }
    void paint (juce::Graphics& g) override {
        namespace L = edition::list; const auto r = getLocalBounds().toFloat(); const auto green = juce::Colour (0xff6fd16f); const auto& lf = e.look;
        g.setColour (L::back.withAlpha (1.f)); g.fillRect (r); const auto box = r.reduced (22); g.setColour (L::line); g.drawRoundedRectangle (box, 8, 1.5f);
        g.setColour (L::gold); g.setFont (lf.uiFont (19, true)); g.drawText ("Tuner", box.reduced (22, 12).removeFromTop (30), juce::Justification::centredLeft);
        const bool tuned = have && std::abs (cents) < 3; const float cx = r.getCentreX();
        const juce::Rectangle<float> noteBox (cx - 160, r.getY() + r.getHeight() * .13f, 320, r.getHeight() * .32f);
        if (have) { const auto nt = tuner::noteFor (hz, a4()); g.setColour (tuned ? green : L::text); g.setFont (lf.uiFont (noteBox.getHeight() * .8f, true)); g.drawText (nt.name, noteBox, juce::Justification::centred);
                    const float w = juce::GlyphArrangement::getStringWidth (juce::Font (lf.uiFont (noteBox.getHeight() * .8f, true)), nt.name); g.setColour (L::dim); g.setFont (lf.uiFont (noteBox.getHeight() * .22f));
                    g.drawText (juce::String (nt.octave), juce::Rectangle<float> (cx + w / 2 + 4, noteBox.getY(), 60, noteBox.getHeight() * .92f), juce::Justification::bottomLeft); }
        else { g.setColour (L::dim); g.setFont (lf.uiFont (21)); g.drawText ("Play one string at a time", noteBox, juce::Justification::centred); }
        const float mw = std::min (640.f, r.getWidth() - 140), my = r.getY() + r.getHeight() * .58f; auto X = [&] (float c) { return cx + c / 50.f * mw / 2; };
        g.setColour (green.withAlpha (tuned ? .4f : .14f)); g.fillRoundedRectangle (X (-3), my - 28, X (3) - X (-3), 56, 3);
        g.setColour (L::line); g.fillRect (X (-50), my - .75f, mw, 1.5f);
        for (int c = -50; c <= 50; c += 5) { const float th = c == 0 ? 40.f : c % 25 == 0 ? 24.f : c % 10 == 0 ? 15.f : 8.f; g.setColour (c == 0 ? L::text : L::dim); g.fillRect (X ((float) c) - .75f, my - th / 2, 1.5f, th); }
        g.setColour (L::dim); g.setFont (lf.uiFont (13)); for (int c : { -50, -25, 25, 50 }) g.drawText ((c > 0 ? "+" : "") + juce::String (c), juce::Rectangle<float> (X ((float) c) - 30, my + 22, 60, 18), juce::Justification::centred);
        g.drawText ("flat", juce::Rectangle<float> (X (-50) - 70, my - 9, 60, 18), juce::Justification::centredRight); g.drawText ("sharp", juce::Rectangle<float> (X (50) + 10, my - 9, 60, 18), juce::Justification::centredLeft);
        if (have) { const float nx = X (juce::jlimit (-50.f, 50.f, cents)); g.setColour (tuned ? green : L::gold); g.fillRoundedRectangle (nx - 3, my - 34, 6, 68, 3);
                    g.setColour (tuned ? green : L::text); g.setFont (lf.uiFont (17)); const int c = juce::roundToInt (cents);
                    g.drawText ((tuned ? juce::String ("In tune") : (c > 0 ? "+" : "") + juce::String (c) + " cents") + "     " + juce::String (hz, 1) + " Hz", juce::Rectangle<float> (cx - 200, my + 48, 400, 24), juce::Justification::centred); }
        g.setColour (L::dim); g.setFont (lf.uiFont (15)); g.drawText ("A4 =", labelArea.withTrimmedRight (8), juce::Justification::centredRight);
        g.setColour (L::text); g.setFont (lf.uiFont (17, true)); g.drawText (juce::String (a4(), 0) + " Hz", valueArea, juce::Justification::centred);
    }
};
AmpEditor::AmpEditor (AmpProcessor& pr) : AudioProcessorEditor (pr), p (pr) {
    setLookAndFeel (&look); addAndMakeVisible (faceComp);
    auto knob = [&] (Knob& k, std::unique_ptr<SA>& a, const char* name, const char* tip, double home) { k.setTitle (name); k.setTooltip (tip); k.setDoubleClickReturnValue (true, home); faceComp.addAndMakeVisible (k); a = std::make_unique<SA> (p.params, k.id, k); };
    knob (vol, volA, "Volume", "Volume\nHow hard the amp is driven. Clean at the bottom, breaking up around 3 to 5, thick and compressed from 7.\n> Turn up for fuller mids.", 4); knob (tre, treA, "Treble", "Treble\nMostly even around 5. Lower only softens the very top. Higher gets bright quickly.\n> More mids: 4 to 5. Less mids: above 7.", 6); knob (bass, bassA, "Bass", "Bass\nWorks inside the power amp, so it changes the feel too. Low is tighter and a little brighter. High is fuller and looser.\n> More mids: 2 to 4.", 4);
    knob (in, inA, "Input level", "Input level\nHow loud your guitar hits the amp. More gives earlier breakup.\n> Leave at 0 if your guitar peaks around -12 to -6 dB.", 0); knob (out, outA, "Output level", "Output level\nFinal loudness only. It doesn't change the tone.", 0);
    { Knob* ks[] = { &vol, &tre, &bass, &in, &out }; for (int i = 0; i < 5; ++i) { auto& v = values[i]; v.s = ks[i]; v.setTooltip (ks[i]->getTooltip() + "\n> Double-click the number to type one."); v.setEditable (false, true, false); v.setBorderSize ({});
        v.onTextChange = [&v] { const auto t = v.getText().retainCharacters ("-0123456789.,").replaceCharacter (',', '.'); if (t.containsAnyOf ("0123456789")) v.s->setValue (t.getDoubleValue(), juce::sendNotificationSync); v.update(); };
        v.onEditorShow = [&v] { if (auto* ed = v.getCurrentTextEditor()) { ed->setText (juce::String (v.s->getValue(), 1), false); ed->selectAll(); ed->setJustification (juce::Justification::centred); } };
        ks[i]->onValueChange = [&v] { v.update(); }; faceComp.addAndMakeVisible (v); } }
    for (auto* b : { &bassIn, &rhythmIn }) { b->setMouseCursor (juce::MouseCursor::PointingHandCursor); faceComp.addAndMakeVisible (b); } bassIn.onClick = [this] { pick ("input", 0); }; rhythmIn.onClick = [this] { pick ("input", 1); };
    bassIn.setTitle ("Bass input"); rhythmIn.setTitle ("Rhythm input"); bassIn.setTooltip ("Bass input\nThe full, loud input. Thicker, and breaks up sooner.\n> Use this for strong mids."); rhythmIn.setTooltip ("Rhythm input\nLeaner, brighter and much quieter.\n> Good for clean parts, or to thin out a dark guitar.");
    { static const char* tip[] = { "Vintage\nThe circuit as it was drawn, with all its sag and its raw edge.", "Cream\nHolds together near full volume. Smoother and creamier than Vintage.", "Modern\nBreaks up earlier and more gradually, with rounder soft notes." };
      for (int i = 0; i < 3; ++i) { auto& b = circuit[i]; b.setTitle (b.getButtonText()); b.setTooltip (tip[i]); b.onClick = [this, i] { pick ("sag", i); timerCallback(); }; faceComp.addAndMakeVisible (b); } }
    for (auto& l : lamps) { l.setTitle ("True circuit"); l.setMouseCursor (juce::MouseCursor::PointingHandCursor); l.onClick = [this, &l] { toggleTrue (l.i); }; faceComp.addChildComponent (l); }
    for (auto* b : { &cab, &load, &hq }) { b->setClickingTogglesState (true); faceComp.addAndMakeVisible (b); } cabA = std::make_unique<BA> (p.params, "cab", cab); loadA = std::make_unique<BA> (p.params, "load", load); hqA = std::make_unique<BA> (p.params, "hq", hq);
    cab.setTitle ("Cab"); cab.setTooltip ("Cab\nThe speaker sound. With your IR loaded, that IR is the whole cab. With none, the built-in cab plays.\n> Turn off only if you use another IR loader after this."); load.setTooltip ("Amp loads pickup\nCopies how an old amp's input softens a guitar's top end, so the mids stand out more.\n> Turn off if you recorded through a buffered pedal, wireless or active pickups."); hq.setTooltip ("High quality\nCleaner distortion, especially on high notes.\n> Leave it on. It uses very little processor now.");
    for (int i = 0; i < 3; ++i) { auto& s = slot[i]; for (auto* b : { &s.name, &s.prev, &s.next, &s.clear }) faceComp.addAndMakeVisible (b); s.name.onClick = [this, i] { choose (i); }; s.prev.onClick = [this, i] { p.stepIR (i, -1); }; s.next.onClick = [this, i] { p.stepIR (i, 1); }; s.clear.onClick = [this, i] { p.clearIR (i); };
        s.name.setTitle (i == 0 ? "IR A" : i == 1 ? "IR B" : "Room file"); s.prev.setTitle ("Previous IR"); s.next.setTitle ("Next IR"); s.clear.setTitle ("Clear");
        s.prev.setTooltip ("Previous IR\nSteps back through the IRs in the same folder.\n> Play while you click to compare."); s.next.setTooltip ("Next IR\nSteps through the IRs in the same folder.\n> Play while you click to compare."); s.clear.setTooltip (i == 2 ? "Clear\nGoes back to the built-in room." : "Clear\nRemoves this IR. With both empty, the built-in cab plays.");
        s.name.setTooltip (i == 2 ? "Room file\nBuilt in: a recording studio at the Australian National University. Click to load a room IR of your own.\n> From RSoANU by Chesworth, Bastine and Abhayapala, CC BY 4.0, adapted." : i == 0 ? "IR A\nThe speaker and mic you hear the amp through.\n> Click to browse, or drop a file here." : "IR B\nOptional second IR to mix with A.\n> Leave empty to let A do all the work."); }
    faceComp.addAndMakeVisible (blend); blend.setTitle ("Blend"); blend.setTooltip ("Blend\nThe mix of your two IRs. Left is all A, right is all B."); blend.setDoubleClickReturnValue (true, 50); blendA = std::make_unique<SA> (p.params, "blend", blend);
    room.setTitle ("Room"); room.setTooltip ("Room\nBlends a room in behind the amp. The amp itself stays at full level.\n> Start around 25 to 40. At 0 there's no room."); roomB.setTooltip ("Room on or off\nCompares the amp with and without the room. The slider keeps its place.\n> Play while you click.");
    room.setDoubleClickReturnValue (true, 0); roomB.onClick = [this] { toggleRoom(); }; room.onDragStart = [this] { if (*p.params.getRawParameterValue ("roomOn") < .5f) pick ("roomOn", 1); }; faceComp.addAndMakeVisible (room); faceComp.addAndMakeVisible (roomB); roomA = std::make_unique<SA> (p.params, "room", room);
    selector.setRepaintsOnMouseActivity (true); selector.setMouseCursor (juce::MouseCursor::PointingHandCursor); selector.setTitle ("Circuit"); faceComp.addAndMakeVisible (selector);
    version.setButtonText (juce::String ("v") + PLUGIN_VERSION); version.setTitle ("Skins and window size"); version.setTooltip ("Skins and size\nChoose a skin, import one, or set the window size.\n> You can also drag the window's corner, or right-click anywhere."); version.setMouseCursor (juce::MouseCursor::PointingHandCursor); version.onClick = [this] { showMenu(); }; faceComp.addAndMakeVisible (version);
    browser.onElsewhere = [this] { chooseElsewhere(); }; faceComp.addChildComponent (browser);
    tunerPanel = std::make_unique<TunerPanel> (*this); faceComp.addChildComponent (*tunerPanel);
    forkB.setTitle ("Tuner"); forkB.setTooltip ("Tuner\nShows the note you're playing and how far off it is. A4 can be set to 440, 432, 444 or anything between 400 and 480 Hz.\n> Click again, or press Esc, to close it."); forkB.onClick = [this] { openTuner (! tunerShowing()); };
    skinsB.setTitle ("Skins and window size"); skinsB.setTooltip ("Skins and window size\nChoose a skin, import one, or set the window size.\n> You can also right-click anywhere in the window."); skinsB.onClick = [this] { showMenu(); };
    for (auto* b : { &forkB, &skinsB }) { b->setMouseCursor (juce::MouseCursor::PointingHandCursor); faceComp.addAndMakeVisible (*b); }
    scaleNow = juce::jlimit (minScale, maxScale, (float) (double) p.params.state.getProperty ("uiScale", 1.0)); setResizable (true, false); corner = std::make_unique<juce::ResizableCornerComponent> (this, &cornerShape); addAndMakeVisible (*corner);
    useSkin (skins::chosen()); startTimerHz (24); timerCallback();
}
AmpEditor::~AmpEditor() { p.tunerOpen = false; setLookAndFeel (nullptr); }

void AmpEditor::useSkin (const juce::String& choice) {
    juce::String problem; auto s = skins::load (choice, &problem);
    if (problem.isNotEmpty()) say ("Couldn't use the skin \"" + juce::File::createFileWithoutCheckingPath (choice).getFileNameWithoutExtension() + "\": " + problem + ". " + s.name + " is showing instead.");
    skin = std::move (s); look.use (skin); sendLookAndFeelChange(); layout();
    const auto z = skin.size.isEmpty() ? juce::Rectangle<int> (900, 560) : skin.size; faceComp.setBounds (z); tunerPanel->setBounds (faceComp.getLocalBounds());
    sizing = true; setResizeLimits (juce::roundToInt (z.getWidth() * minScale), juce::roundToInt (z.getHeight() * minScale), juce::roundToInt (z.getWidth() * maxScale), juce::roundToInt (z.getHeight() * maxScale)); cornerShape.setSizeLimits (getConstrainer()->getMinimumWidth(), getConstrainer()->getMinimumHeight(), getConstrainer()->getMaximumWidth(), getConstrainer()->getMaximumHeight()); cornerShape.setFixedAspectRatio ((double) z.getWidth() / z.getHeight()); sizing = false;
    {   // the spare edge, when the host's window isn't the skin's shape: the average colour round the background's border
        const auto& im = skin.background; double r = 0, gg = 0, b = 0; int n = 0; auto add = [&] (int x, int y) { const auto c = im.getPixelAt (x, y); r += c.getFloatRed(); gg += c.getFloatGreen(); b += c.getFloatBlue(); ++n; };
        if (im.isValid()) { for (int x = 0; x < im.getWidth(); x += 4) { add (x, 0); add (x, im.getHeight() - 1); } for (int y = 0; y < im.getHeight(); y += 4) { add (0, y); add (im.getWidth() - 1, y); } }
        edge = n > 0 ? juce::Colour::fromFloatRGBA ((float) (r / n), (float) (gg / n), (float) (b / n), 1.f) : edition::list::back; }
    setScale (scaleNow); repaint();
}
void AmpEditor::setScale (float f) {
    scaleNow = juce::jlimit (minScale, maxScale, f); p.params.state.setProperty ("uiScale", scaleNow, nullptr); const auto z = faceComp.getBounds();
    setSize (juce::roundToInt (z.getWidth() * scaleNow), juce::roundToInt (z.getHeight() * scaleNow)); resized();
}
void AmpEditor::resized() {
    const auto z = faceComp.getLocalBounds(); if (z.isEmpty() || sizing) return;
    scaleNow = juce::jlimit (minScale, maxScale, std::min ((float) getWidth() / z.getWidth(), (float) getHeight() / z.getHeight())); p.params.state.setProperty ("uiScale", scaleNow, nullptr);
    faceComp.setTransform (juce::AffineTransform::scale (scaleNow).translated ((getWidth() - z.getWidth() * scaleNow) / 2, (getHeight() - z.getHeight() * scaleNow) / 2));
    if (corner != nullptr) { corner->setBounds (getWidth() - 16, getHeight() - 16, 16, 16); corner->toFront (false); }
}
void AmpEditor::paint (juce::Graphics& g) { g.fillAll (edge); }
void AmpEditor::layout() {
    auto put = [&] (juce::Component& c, const juce::String& id, float growX = 0, float growY = 0) { const auto* k = skin.get (id); c.setVisible (k != nullptr); if (k != nullptr) c.setBounds (k->rect.expanded (growX, growY).getSmallestIntegerContainer()); };
    for (auto* k : { &vol, &tre, &bass, &in, &out }) { put (*k, k->id); if (const auto* c = skin.get (k->id)) k->setRotaryParameters (juce::degreesToRadians (360.f + c->sweep0), juce::degreesToRadians (360.f + c->sweep1), true); }
    { const char* ids[] = { "volumeValue", "trebleValue", "bassValue", "inValue", "outValue" };
      for (int i = 0; i < 5; ++i) { auto& v = values[i]; put (v, ids[i]); if (const auto* c = skin.get (ids[i])) { const auto& st = skin.style (c->style); v.format = c->format; v.setJustificationType (justify (c->align)); v.setColour (juce::Label::textColourId, st.col ("ink", edition::list::text)); v.setColour (juce::Label::textWhenEditingColourId, edition::list::text); v.setColour (juce::Label::backgroundWhenEditingColourId, edition::list::back); v.setColour (juce::Label::outlineWhenEditingColourId, edition::list::gold); const float h = st.num ("size", 12); v.setFont (juce::Font (skin.font (st).withKerningFactor (c->track / std::max (1.f, h)))); } v.update(); } }
    for (auto* b : { &bassIn, &rhythmIn, &cab, &load, &hq, &roomB, &version }) put (*b, b->id); for (auto& b : circuit) put (b, b.id);
    for (auto& s : slot) for (auto* b : { &s.name, &s.prev, &s.next, &s.clear }) put (*b, b->id);
    put (room, "room", 6); put (blend, "blend", 6);
    put (selector, "circuit");
    for (auto& l : lamps) {      // just inside the right end of each circuit button, or just after a circuit name written as text
        const auto* k = skin.get ("circuit" + juce::String (l.i)); const bool show = k != nullptr && p.params.getRawParameterValue ("trueCircuit") != nullptr; l.setVisible (show); if (! show) continue;
        const auto r = k->rect; const float x = k->type == "text" ? r.getRight() + 2 : r.getRight() - (r.getWidth() < 85 ? 8.f : 11.f);
        l.setBounds (juce::Rectangle<float> (44, 44).withCentre ({ x, r.getCentreY() }).getSmallestIntegerContainer()); }
    {   // the tuner and skins buttons: where the skin says, or else the fork just left of the version number (which shrinks to its text), and the skins menu in the top right corner
        juce::Rectangle<float> f, sk; if (const auto* c = skin.get ("tuner")) f = c->rect; if (const auto* c = skin.get ("skinMenu")) sk = c->rect;
        if (const auto* v = skin.get ("version"); v != nullptr && (f.isEmpty() || sk.isEmpty())) {
            const auto& st = skin.style (v->style); const float tw = juce::GlyphArrangement::getStringWidth (juce::Font (skin.font (st)), version.getButtonText()) + 6, s = juce::jlimit (18.f, 26.f, v->rect.getHeight() + 4);
            auto vr = v->rect; if (v->align == "right") vr = vr.withLeft (std::max (vr.getX(), vr.getRight() - tw)); version.setBounds (vr.getSmallestIntegerContainer());
            f = { vr.getX() - 4 - s, vr.getCentreY() - s / 2, s, s }; }
        if (sk.isEmpty()) sk = { (float) skin.size.getWidth() - 34, 3, 24, 16 };
        forkB.setVisible (! f.isEmpty()); skinsB.setVisible (! sk.isEmpty()); forkB.setBounds (f.getSmallestIntegerContainer()); skinsB.setBounds (sk.getSmallestIntegerContainer());
        noteArea = skin.get ("note") ? skin.get ("note")->rect : juce::Rectangle<float>(); const float stop = std::min (f.isEmpty() ? 1e9f : f.getX(), sk.isEmpty() ? 1e9f : sk.getX()) - 8;
        auto overlaps = [&] (juce::Rectangle<float> a) { return a.getRight() > stop && a.getY() < std::max (f.getBottom(), sk.getBottom()) && a.getBottom() > std::min (f.isEmpty() ? 1e9f : f.getY(), sk.isEmpty() ? 1e9f : sk.getY()); };
        if (overlaps (noteArea)) noteArea.setRight (stop); if (blend.isVisible() || skin.get ("blend")) { auto bb = blend.getBounds().toFloat(); if (overlaps (bb)) { bb.setRight (stop); blend.setBounds (bb.getSmallestIntegerContainer()); } }
    }
    if (const auto* b = skin.get ("browser")) browser.setBounds (b->rect.getSmallestIntegerContainer());
    else { const auto* a = skin.get ("irA"); const int bottom = a ? (int) a->rect.getY() - 24 : skin.size.getHeight() / 2; browser.setBounds (juce::Rectangle<int> (16, 16, skin.size.getWidth() - 32, std::max (120, bottom - 16))); }
    timerCallback();
}
void AmpEditor::Face::paint (juce::Graphics& g) {
    const auto& s = e.skin; g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    if (s.background.isValid()) g.drawImage (s.background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit); else g.fillAll (edition::list::back);
    auto meter = [&] (const char* id, float v) { const auto* c = s.get (id); if (c == nullptr) return; const auto& st = s.style (c->style); const auto r = c->rect; g.setColour (st.col ("well", edition::list::back)); g.fillRoundedRectangle (r, 2);
        const float d = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (v, -60.f) + 48) / 48); g.setColour (v >= 1.f ? e.look.warn : st.col ("fill", edition::list::gold)); g.fillRoundedRectangle (r.getX() + 1, r.getY() + 1, (r.getWidth() - 2) * d, r.getHeight() - 2, 1.5f); };
    for (auto& [id, c] : s.controls) if (c.type == "picture" && c.param.isNotEmpty()) if (auto* v = e.p.params.getRawParameterValue (c.param)) {      // pictures that follow a setting, such as a cable in the socket in use
        const auto f = c.pictures[juce::jlimit (0, c.pictures.size() - 1, juce::roundToInt (v->load()))]; auto i = s.images.find (f); if (i != s.images.end() && i->second.isValid()) g.drawImage (i->second, c.rect, juce::RectanglePlacement::stretchToFit); }
    meter ("inMeter", e.inM); meter ("outMeter", e.outM);
    if (const auto* c = s.get ("note")) { const bool said = e.note.isNotEmpty(); const auto& t = said ? e.note : e.cabNote; if (t.isNotEmpty()) { const auto& st = s.style (c->style);
        g.setFont (s.font (st)); g.setColour (said || t.startsWith ("The cab is off") ? e.look.warn : st.col ("ink", edition::list::dim)); g.drawFittedText (t, e.noteArea.toNearestInt(), justify (c->align), 1, .85f); } }
}
void AmpEditor::Face::mouseDown (const juce::MouseEvent& m) { if (m.mods.isPopupMenu()) e.showMenu(); }

void AmpEditor::openTuner (bool on) {
    if (on == tunerShowing()) return;
    if (on) { auto& st = p.params.state; if (! st.hasProperty ("tunerA4")) { const float d = tunerDefault().loadFileAsString().getFloatValue(); st.setProperty ("tunerA4", d >= tuner::lowestA4 && d <= tuner::highestA4 ? d : 440.f, nullptr); }
              p.tunerMute = (bool) st.getProperty ("tunerMute", true); p.tunerOpen = true; browser.setVisible (false); tunerPanel->setVisible (true); tunerPanel->toFront (true); tunerPanel->start(); }
    else { p.tunerOpen = false; tunerPanel->stop(); tunerPanel->setVisible (false); }
    forkB.setToggleState (on, juce::dontSendNotification);
}
bool AmpEditor::tunerShowing() const { return tunerPanel != nullptr && tunerPanel->isVisible(); }
juce::String AmpEditor::tunerReading() const { if (! tunerShowing()) return {}; tunerPanel->read(); return tunerPanel->reading(); }
void AmpEditor::Icon::paintButton (juce::Graphics& g, bool over, bool down) {
    const auto* v = e.skin.get ("version"); const auto ink = v ? e.skin.style (v->style).col ("ink", edition::list::text) : edition::list::text; const bool on = getToggleState();
    const auto b = getLocalBounds().toFloat(); if (kind == 0 && (on || over)) { g.setColour (ink.withAlpha (on ? .24f : .12f)); g.fillRoundedRectangle (b, 4); }
    g.setColour (ink.withMultipliedAlpha (on || over ? 1.f : .85f).withMultipliedAlpha (down ? .8f : 1.f)); const auto r = b.reduced (b.getHeight() * .14f); const float s = r.getHeight();
    if (kind == 0) {          // a tuning fork: two prongs joined at the bottom, then the handle
        juce::Path p; const float cx = r.getCentreX(), top = r.getY(), w = s * .38f, u = r.getY() + s * .58f;
        p.startNewSubPath (cx - w / 2, top); p.lineTo (cx - w / 2, u - w / 2); p.quadraticTo (cx - w / 2, u, cx, u); p.quadraticTo (cx + w / 2, u, cx + w / 2, u - w / 2); p.lineTo (cx + w / 2, top);
        p.startNewSubPath (cx, u); p.lineTo (cx, r.getBottom()); g.strokePath (p, juce::PathStrokeType (s * .12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    } else {                  // the skins menu: three small bars on a faint chip, seen on light and dark skins alike without standing out
        g.setColour (juce::Colours::black.withAlpha (over || down ? .38f : .22f)); g.fillRoundedRectangle (b, 4);
        g.setColour (juce::Colours::white.withAlpha (over ? .95f : .75f)); const float w = b.getWidth() * .5f, x0 = b.getCentreX() - w / 2, t = 1.6f;
        for (int i = -1; i <= 1; ++i) g.fillRoundedRectangle (x0, b.getCentreY() + i * 4.5f - t / 2, w, t, t / 2);
    }
}

void AmpEditor::showMenu() {
    juce::PopupMenu m; m.addItem (102, tunerShowing() ? "Close the tuner" : "Tuner");
    if (auto* t = p.params.getRawParameterValue ("trueCircuit")) m.addItem (103, "True circuit (for mixing)", true, t->load() > .5f);
    m.addSeparator(); m.addSectionHeader ("Skin"); const auto built = skins::builtIn(), mine = skins::imported(); const auto now = skins::chosen(); int id = 1;
    for (auto& n : built) m.addItem (id++, n, true, n == now); id = 50; for (auto& n : mine) m.addItem (id++, juce::File::createFileWithoutCheckingPath (n).getFileNameWithoutExtension(), true, n == now);
    m.addItem (100, "Import skin..."); if (skins::folder().isDirectory()) m.addItem (101, juce::String ("Show skins folder ") + ui::filesIn);
    m.addSeparator(); m.addSectionHeader ("Window size"); for (int z : { 55, 75, 100, 125, 150, 175, 200 }) m.addItem (1000 + z, juce::String (z) + "%", true, juce::roundToInt (scaleNow * 100) == z);
    juce::Component::SafePointer<AmpEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&version).withMinimumWidth (180), [safe, built, mine] (int r) { if (safe == nullptr || r == 0) return; auto& e = *safe;
        if (r >= 1000) e.setScale (r / 100.f - 10.f); else if (r == 100) e.importAsk(); else if (r == 101) skins::folder().startAsProcess(); else if (r == 102) e.openTuner (! e.tunerShowing()); else if (r == 103) e.toggleTrue (circuitNow (e.p));
        else { const auto n = r < 50 ? built[r - 1] : mine[r - 50]; if (n.isNotEmpty()) { skins::choose (n); e.useSkin (n); } } });
}
void AmpEditor::importAsk() {
    chooser = std::make_unique<juce::FileChooser> ("Choose a skin to import", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.brackenskin");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f == juce::File()) return; const auto problem = importSkin (f); if (problem.isNotEmpty()) say (problem); });
}
juce::String AmpEditor::importSkin (const juce::File& f) {
    const auto test = skins::Skin::fromZip (f.createInputStream().release(), f.getFileNameWithoutExtension()); if (! test.ok()) return "Can't use " + f.getFileName() + ": " + (test.problem.isNotEmpty() ? test.problem : juce::String ("it can't be read")) + ".";
    const auto dest = skins::folder().getChildFile (juce::File::createLegalFileName (f.getFileName())); if (! skins::folder().createDirectory() || (f != dest && ! f.copyFileTo (dest))) return "Couldn't copy " + f.getFileName() + " into the skins folder.";
    skins::choose (dest.getFileName()); useSkin (dest.getFileName()); return {};
}

void AmpEditor::toggleRoom() { const bool on = *p.params.getRawParameterValue ("roomOn") > .5f; if (room.getValue() <= 0) { p.params.getParameter ("room")->beginChangeGesture(); room.setValue (35); p.params.getParameter ("room")->endChangeGesture(); pick ("roomOn", 1); } else pick ("roomOn", on ? 0 : 1); timerCallback(); }
void AmpEditor::pick (const char* id, int v) { if (auto* q = p.params.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) v)); q->endChangeGesture(); } }
void AmpEditor::choose (int i) { if (browser.isVisible() && browser.slotNow() == i) browser.setVisible (false); else browser.open (i); }
void AmpEditor::chooseElsewhere() {
    const int i = browser.slotNow(); chooser = std::make_unique<juce::FileChooser> (ui::onMac ? "Choose an IR, or a folder of them" : "Choose an IR", browser.where(), IRBrowser::types);
    chooser->launchAsync (ui::chooserFlags, [this, i] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f == juce::File()) return; if (! f.isDirectory()) p.loadIR (i, f); browser.go (f.isDirectory() ? f : f.getParentDirectory()); });
}
void AmpEditor::say (const juce::String& t) { note = t; noteUntil = juce::Time::getMillisecondCounter() + 6000; timerCallback(); faceComp.repaint(); }
bool AmpEditor::isInterestedInFileDrag (const juce::StringArray& f) { return f.size() > 0; }
void AmpEditor::filesDropped (const juce::StringArray& f, int x, int y) {
    if (juce::File (f[0]).hasFileExtension ("brackenskin")) { const auto problem = importSkin (juce::File (f[0])); if (problem.isNotEmpty()) say (problem); return; }
    const auto at = faceComp.getLocalPoint (this, juce::Point<int> (x, y)); auto top = [&] (const char* id) { const auto* c = skin.get (id); return c ? (int) c->rect.getY() : 1 << 20; };
    const int s = at.y >= top ("irRoom") - 6 ? 2 : at.y >= top ("irB") - 3 ? 1 : 0; juce::StringArray good; for (auto& n : f) if (juce::File (n).hasFileExtension (IRBrowser::extensions)) good.add (n);
    if (good.isEmpty()) { const juce::File d (f[0]); if (d.isDirectory()) { browser.open (s); browser.go (d); } else say (d.hasFileExtension ("zip") ? juce::String ("That's a zip file. Unzip it ") + ui::filesIn + ", then drop the WAV here." : "Can't use " + d.getFileName() + ". IRs need to be WAV, AIFF or FLAC files."); return; }
    p.loadIR (s, juce::File (good[0])); if (good.size() > 1 && s < 2) p.loadIR (1 - s, juce::File (good[1]));
}
void AmpEditor::timerCallback() {
    auto set = [] (Button& b, const juce::String& t, std::optional<juce::Colour> ink) { if (b.getButtonText() != t || b.ink != ink) { b.setButtonText (t); b.ink = ink; b.repaint(); } };
    auto enable = [] (Button& b, bool on) { if (b.isEnabled() != on) { b.setEnabled (on); b.setAlpha (on ? 1.f : .45f); } };
    const auto& slotStyle = skin.style (skin.get ("irA") ? skin.get ("irA")->style : juce::String()); const auto loaded = slotStyle.col ("offInk", edition::list::text), empty = loaded.withMultipliedAlpha (.62f);
    const bool r = *p.params.getRawParameterValue ("input") > .5f; bassIn.setToggleState (! r, juce::dontSendNotification); rhythmIn.setToggleState (r, juce::dontSendNotification);
    const int c = juce::jlimit (0, 2, juce::roundToInt (p.params.getRawParameterValue ("sag")->load())); for (int i = 0; i < 3; ++i) circuit[i].setToggleState (i == c, juce::dontSendNotification);
    if (auto* t = p.params.getRawParameterValue ("trueCircuit")) { static const char* names[] = { "Vintage", "Cream", "Modern" }; const bool on = t->load() > .5f;
        for (auto& l : lamps) { const bool lit = on && l.i == c; if (l.lit != lit) { l.lit = lit; l.repaint(); }
            const juce::String n = names[l.i], tip = lit ? "True circuit is ON\n" + n + " is playing the true circuit, the full valve-circuit model Bracken 40's sound was learned from.\n> Click to go back to the normal engine, which is light enough to play live."
                : l.i == c ? "True circuit\nSwitches " + n + " to the true circuit: the full valve-circuit model Bracken 40's sound was learned from. For mixing and rendering.\n> Uses far more processor, so it may not keep up when you play live. Click again to go back."
                : "True circuit\nSwitches to " + n + ", playing the true circuit: the full valve-circuit model Bracken 40's sound was learned from.\n> Uses far more processor, so it may not keep up when you play live.";
            if (l.getTooltip() != tip) l.setTooltip (tip); } }
    { static const char* tip[] = { "Vintage\nThe circuit as it was drawn, with all its sag and its raw edge.", "Cream\nHolds together near full volume. Smoother and creamier than Vintage.", "Modern\nBreaks up earlier and more gradually, with rounder soft notes." };
      const auto t = juce::String (tip[c]) + "\n> Click to step through the three, or drag."; if (selector.getTooltip() != t) { selector.setTooltip (t); selector.repaint(); } }
    { int key = 0, n = 1; for (auto& [id, k] : skin.controls) if (k.type == "picture") if (auto* v = p.params.getRawParameterValue (k.param)) key += n++ * 7 * (1 + juce::roundToInt (v->load()));      // repaint pictures when what they follow changes
      if (key != pictureKey) { pictureKey = key; for (auto& [id, k] : skin.controls) if (k.type == "picture") faceComp.repaint (k.rect.getSmallestIntegerContainer()); } }
    bool any = false, both = true;
    for (int i = 0; i < 2; ++i) { const auto f = p.irFile (i); const auto m = p.irMessage (i); const bool has = f != juce::File(); any |= has && m.isEmpty(); both &= has && m.isEmpty();
        set (slot[i].name, m.isNotEmpty() ? m : has ? f.getFileNameWithoutExtension() : juce::String (i == 0 ? "Load IR A..." : "Load IR B (optional, to blend with A)..."), m.isNotEmpty() ? std::optional (look.warn) : has ? std::optional (loaded) : std::optional (empty)); for (auto* b : { &slot[i].prev, &slot[i].next, &slot[i].clear }) enable (*b, has); }
    { const auto f = p.irFile (2); const auto m = p.irMessage (2); const bool has = f != juce::File();
      set (slot[2].name, m.isNotEmpty() ? m + " (built-in room plays)" : has ? f.getFileNameWithoutExtension() : juce::String ("Built-in studio room. Click to load your own..."), m.isNotEmpty() ? std::optional (look.warn) : has ? std::optional (loaded) : std::optional (empty)); for (auto* b : { &slot[2].prev, &slot[2].next, &slot[2].clear }) enable (*b, has);
      const double v = room.getValue(); const bool ron = *p.params.getRawParameterValue ("roomOn") > .5f; roomB.setToggleState (ron && v > 0, juce::dontSendNotification);
      set (roomB, v <= 0 ? juce::String ("Room: none") : ron ? "Room: " + juce::String (std::max (1, juce::roundToInt (v))) + "%" : juce::String ("Room is OFF"), v <= 0 ? std::optional (empty) : ron ? std::nullopt : std::optional (look.warn)); }
    if (noteUntil != 0 && juce::Time::getMillisecondCounter() > noteUntil) { noteUntil = 0; note.clear(); faceComp.repaint(); }
    if (browser.isVisible()) browser.list.repaint();
    const bool on = *p.params.getRawParameterValue ("cab") > .5f; set (cab, ! on ? "Cab is OFF" : both ? "Cab: your IRs" : any ? "Cab: your IR" : "Cab: built-in", on ? std::nullopt : std::optional (look.warn));
    blend.setVisible (both && on && note.isEmpty() && skin.get ("blend") != nullptr);
    const juce::String cn = ! on ? (any ? "The cab is off, so your IR isn't being used. Press \"Cab is OFF\" to hear it." : "The cab is off. You're hearing the amp with no speaker.") : both ? juce::String() : any ? "This IR is the whole cab. Nothing else is mixed in." : "No IR loaded, so the built-in cab is playing.";
    if (cn != cabNote) { cabNote = cn; if (const auto* k = skin.get ("note")) faceComp.repaint (k->rect.getSmallestIntegerContainer()); }
    inM = std::max (p.inPeak.exchange (0), inM * .86f); outM = std::max (p.outPeak.exchange (0), outM * .86f);
    for (auto id : { "inMeter", "outMeter" }) if (const auto* k = skin.get (id)) faceComp.repaint (k->rect.getSmallestIntegerContainer().expanded (1));
}

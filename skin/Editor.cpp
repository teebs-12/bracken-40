#include "Editor.h"
namespace col { const juce::Colour back (0xff1d1c1a), panel (0xff2a2825), line (0xff48443d), text (0xffece5d6), dim (0xffa59d8d), gold (0xffe0b04a), red (0xffe5694f); }
Look::Look() {
    setColour (juce::Slider::textBoxTextColourId, col::text); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Label::textColourId, col::text); setColour (juce::TextButton::textColourOffId, col::text); setColour (juce::TextButton::textColourOnId, col::back);
    setColour (juce::Slider::thumbColourId, col::gold); setColour (juce::Slider::trackColourId, col::gold.withAlpha (.5f)); setColour (juce::Slider::backgroundColourId, col::line); setColour (juce::TooltipWindow::backgroundColourId, col::back); setColour (juce::TooltipWindow::textColourId, col::text);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6); const float d = std::min (r.getWidth(), r.getHeight()); r = r.withSizeKeepingCentre (d, d); const auto c = r.getCentre(); const float a = a0 + pos * (a1 - a0);
    juce::Path t; t.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, a1, true); g.setColour (col::line); g.strokePath (t, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path v; v.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, a, true); g.setColour (col::gold); g.strokePath (v, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff111010)); g.fillEllipse (r.reduced (8)); g.setColour (col::text); juce::Path n; n.addRoundedRectangle (-1.75f, -d / 2 + 11, 3.5f, d * .2f, 1.5f); g.fillPath (n, juce::AffineTransform::rotation (a).translated (c));
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced (.5f); g.setColour (b.getToggleState() ? col::gold : col::back.brighter (over ? .12f : 0.f).darker (down ? .2f : 0.f)); g.fillRoundedRectangle (r, 5); g.setColour (b.getToggleState() ? col::gold : col::line); g.drawRoundedRectangle (r, 5, 1);
}
static juce::TextLayout noteLayout (const juce::String& t) {
    juce::AttributedString a; a.setWordWrap (juce::AttributedString::byWord); a.setLineSpacing (2.f); const auto lines = juce::StringArray::fromLines (t);
    for (int i = 0; i < lines.size(); ++i) { const bool tip = lines[i].startsWithChar ('>'); a.append ((i ? "\n" : "") + (tip ? lines[i].substring (1).trim() : lines[i]), ui::font (i == 0 ? 16.f : 15.f, i == 0), tip ? col::gold : col::text); }
    juce::TextLayout l; l.createLayout (a, 300.f); return l;
}
juce::Rectangle<int> Look::getTooltipBounds (const juce::String& t, juce::Point<int> at, juce::Rectangle<int> area) {
    const auto l = noteLayout (t); const int w = (int) std::ceil (l.getWidth()) + 26, h = (int) std::ceil (l.getHeight()) + 20;
    const int x = at.x + 14 + w > area.getRight() ? at.x - 14 - w : at.x + 14, y = at.y + 20 + h > area.getBottom() ? at.y - 12 - h : at.y + 20; return juce::Rectangle<int> (x, y, w, h).constrainedWithin (area.reduced (6));
}
void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) {
    auto r = juce::Rectangle<int> (w, h).toFloat(); g.setColour (juce::Colour (0xff111010)); g.fillRect (r); g.setColour (col::gold); g.drawRect (r, 1.f); noteLayout (t).draw (g, r.reduced (13, 10));
}
static const char* circuitName[] = { "Vintage", "Cream", "Modern" };
static const char* circuitNote[] = { "Vintage\nThe circuit as it was drawn, with all its sag and its raw edge.", "Cream\nHolds together near full volume. Smoother and creamier than Vintage.", "Modern\nBreaks up earlier and more gradually, with rounder soft notes." };
CircuitSwitch::CircuitSwitch() {
    for (int i = 0; i < count; ++i) { auto& b = names[i]; b.setButtonText (circuitName[i]); b.setTitle (circuitName[i]); b.setTooltip (circuitNote[i]); b.onClick = [this, i] { if (onPick) onPick (i); }; addAndMakeVisible (b); } lever.setRepaintsOnMouseActivity (true); addAndMakeVisible (lever); setPosition (0);
}
void CircuitSwitch::setPosition (int i) {
    if (i == now) return; now = i; for (int k = 0; k < count; ++k) names[k].setToggleState (k == i, juce::dontSendNotification); lever.setTooltip (juce::String (circuitNote[i]) + "\n> Click to step through the three, or drag."); lever.repaint();
}
void CircuitSwitch::resized() { auto r = getLocalBounds(); lever.setBounds (r.removeFromLeft (28)); const int h = r.getHeight() / count; for (auto& n : names) n.setBounds (r.removeFromTop (h)); }
void CircuitSwitch::Name::paintButton (juce::Graphics& g, bool over, bool) {
    g.setColour (getToggleState() ? col::gold : over ? col::text : col::dim); g.setFont (ui::font (15.f, getToggleState())); g.drawText (getButtonText(), getLocalBounds().withTrimmedLeft (8), juce::Justification::centredLeft);
}
void CircuitSwitch::Lever::paint (juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced (1.f, 2.f); g.setColour (juce::Colour (0xff111010)); g.fillRoundedRectangle (r, 6); g.setColour (isMouseOverOrDragging() ? col::dim : col::line); g.drawRoundedRectangle (r, 6, 1);
    const float h = getHeight() / (float) count; for (int i = 0; i < count; ++i) { g.setColour (col::line); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ r.getCentreX(), h * (i + .5f) })); }
    auto b = juce::Rectangle<float> (r.getWidth() - 6, h - 5).withCentre ({ r.getCentreX(), h * (s.now + .5f) }); g.setColour (col::gold); g.fillRoundedRectangle (b, 4); g.setColour (juce::Colour (0xff111010).withAlpha (.55f)); for (int k = -1; k <= 1; ++k) g.fillRect (juce::Rectangle<float> (b.getWidth() - 8, 1.5f).withCentre ({ b.getCentreX(), b.getCentreY() + k * 4.f }));
}
void CircuitSwitch::Lever::mouseDown (const juce::MouseEvent&) { from = s.now; moved = false; }
void CircuitSwitch::Lever::mouseDrag (const juce::MouseEvent& e) { if (! moved && std::abs (e.getDistanceFromDragStartY()) < 5) return; moved = true; const int i = juce::jlimit (0, count - 1, e.y * count / std::max (1, getHeight())); if (i != s.now && s.onPick) s.onPick (i); }
void CircuitSwitch::Lever::mouseUp (const juce::MouseEvent& e) { if (! moved && e.mouseWasClicked() && s.onPick) s.onPick ((from + 1) % count); }
AmpEditor::AmpEditor (AmpProcessor& pr) : AudioProcessorEditor (pr), p (pr) {
    ui::useFonts(); setLookAndFeel (&look);
    auto knob = [&] (Knob& k, const char* id, const char* name, const char* tip, double home) { k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20); k.s.setTooltip (tip); k.l.setTooltip (tip); k.s.setDoubleClickReturnValue (true, home); k.l.setText (name, juce::dontSendNotification); k.l.setJustificationType (juce::Justification::centred); addAndMakeVisible (k.s); addAndMakeVisible (k.l); k.a = std::make_unique<SA> (p.params, id, k.s); };
    knob (vol, "volume", "Volume", "Volume\nHow hard the amp is driven. Clean at the bottom, breaking up around 3 to 5, thick and compressed from 7.\n> Turn up for fuller mids.", 4); knob (tre, "treble", "Treble", "Treble\nMostly even around 5. Lower only softens the very top. Higher gets bright quickly.\n> More mids: 4 to 5. Less mids: above 7.", 6); knob (bass, "bass", "Bass", "Bass\nWorks inside the power amp, so it changes the feel too. Low is tighter and a little brighter. High is fuller and looser.\n> More mids: 2 to 4.", 4);
    knob (in, "in", "Input level", "Input level\nHow loud your guitar hits the amp. More gives earlier breakup.\n> Leave at 0 if your guitar peaks around -12 to -6 dB.", 0); knob (out, "out", "Output level", "Output level\nFinal loudness only. It doesn't change the tone.", 0);
    for (auto* b : { &bassIn, &rhythmIn }) addAndMakeVisible (b); bassIn.onClick = [this] { setInput (0); }; rhythmIn.onClick = [this] { setInput (1); }; bassIn.setTooltip ("Bass input\nThe full, loud input. Thicker, and breaks up sooner.\n> Use this for strong mids."); rhythmIn.setTooltip ("Rhythm input\nLeaner, brighter and much quieter.\n> Good for clean parts, or to thin out a dark guitar.");
    circuit.onPick = [this] (int i) { pick ("sag", i); circuit.setPosition (i); }; addAndMakeVisible (circuit);
    for (auto* b : { &cab, &load, &hq }) { b->setClickingTogglesState (true); addAndMakeVisible (b); } cabA = std::make_unique<BA> (p.params, "cab", cab); loadA = std::make_unique<BA> (p.params, "load", load); hqA = std::make_unique<BA> (p.params, "hq", hq);
    cab.setTooltip ("Cab\nThe speaker sound. With your IR loaded, that IR is the whole cab. With none, the built-in cab plays.\n> Turn off only if you use another IR loader after this."); load.setTooltip ("Amp loads pickup\nCopies how an old amp's input softens a guitar's top end, so the mids stand out more.\n> Turn off if you recorded through a buffered pedal, wireless or active pickups."); hq.setTooltip ("High quality\nCleaner distortion.\n> Turn off to save processor.");
    for (int i = 0; i < 3; ++i) { auto& s = slot[i]; for (auto* b : { &s.name, &s.prev, &s.next, &s.clear }) addAndMakeVisible (b); s.name.onClick = [this, i] { choose (i); }; s.prev.onClick = [this, i] { p.stepIR (i, -1); }; s.next.onClick = [this, i] { p.stepIR (i, 1); }; s.clear.onClick = [this, i] { p.clearIR (i); }; s.prev.setTooltip ("Previous IR\nSteps back through the IRs in the same folder.\n> Play while you click to compare."); s.next.setTooltip ("Next IR\nSteps through the IRs in the same folder.\n> Play while you click to compare."); s.clear.setTooltip (i == 2 ? "Clear\nGoes back to the built-in room." : "Clear\nRemoves this IR. With both empty, the built-in cab plays."); s.name.setTooltip (i == 2 ? "Room file\nBuilt in: a recording studio at the Australian National University. Click to load a room IR of your own.\n> From RSoANU by Chesworth, Bastine and Abhayapala, CC BY 4.0, adapted." : i == 0 ? "IR A\nThe speaker and mic you hear the amp through.\n> Click to browse, or drop a file here." : "IR B\nOptional second IR to mix with A.\n> Leave empty to let A do all the work."); }
    addAndMakeVisible (blend); blend.setTooltip ("Blend\nThe mix of your two IRs. Left is all A, right is all B."); blend.setDoubleClickReturnValue (true, 50); blendA = std::make_unique<SA> (p.params, "blend", blend);
    { const char* tip = "Room\nBlends a room in behind the amp. The amp itself stays at full level.\n> Start around 25 to 40. At 0 there's no room."; room.setTooltip (tip); roomB.setTooltip ("Room on or off\nCompares the amp with and without the room. The slider keeps its place.\n> Play while you click."); room.setDoubleClickReturnValue (true, 0); roomB.onClick = [this] { toggleRoom(); }; room.onDragStart = [this] { if (*p.params.getRawParameterValue ("roomOn") < .5f) pick ("roomOn", 1); }; addAndMakeVisible (room); addAndMakeVisible (roomB); roomA = std::make_unique<SA> (p.params, "room", room); }
    browser.onElsewhere = [this] { chooseElsewhere(); }; addChildComponent (browser); setSize (780, 496); sendLookAndFeelChange(); for (auto* k : { &vol, &tre, &bass, &in, &out }) for (auto* c : k->s.getChildren()) if (auto* n = dynamic_cast<juce::Label*> (c)) n->setTooltip (k->s.getTooltip()); startTimerHz (24); timerCallback();
}
AmpEditor::~AmpEditor() { setLookAndFeel (nullptr); }
void AmpEditor::toggleRoom() { const bool on = *p.params.getRawParameterValue ("roomOn") > .5f; if (room.getValue() <= 0) { p.params.getParameter ("room")->beginChangeGesture(); room.setValue (35); p.params.getParameter ("room")->endChangeGesture(); pick ("roomOn", 1); } else pick ("roomOn", on ? 0 : 1); timerCallback(); }
void AmpEditor::setInput (int v) { pick ("input", v); }
void AmpEditor::pick (const char* id, int v) { if (auto* q = p.params.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) v)); q->endChangeGesture(); } }
void AmpEditor::choose (int i) { if (browser.isVisible() && browser.slotNow() == i) browser.setVisible (false); else browser.open (i); }
void AmpEditor::chooseElsewhere() {
    const int i = browser.slotNow(); chooser = std::make_unique<juce::FileChooser> (ui::onMac ? "Choose an IR, or a folder of them" : "Choose an IR", browser.where(), IRBrowser::types);
    chooser->launchAsync (ui::chooserFlags, [this, i] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f == juce::File()) return; if (! f.isDirectory()) p.loadIR (i, f); browser.go (f.isDirectory() ? f : f.getParentDirectory()); });
}
void AmpEditor::say (const juce::String& t) { note = t; noteUntil = juce::Time::getMillisecondCounter() + 6000; repaint(); }
bool AmpEditor::isInterestedInFileDrag (const juce::StringArray& f) { return f.size() > 0; }
void AmpEditor::filesDropped (const juce::StringArray& f, int, int y) {
    int s = y >= slot[2].name.getY() - 6 ? 2 : y >= slot[1].name.getY() ? 1 : 0; juce::StringArray good; for (auto& n : f) if (juce::File (n).hasFileExtension (IRBrowser::extensions)) good.add (n);
    if (good.isEmpty()) { const juce::File d (f[0]); if (d.isDirectory()) { browser.open (s); browser.go (d); } else say (d.hasFileExtension ("zip") ? juce::String ("That's a zip file. Unzip it ") + ui::filesIn + ", then drop the WAV here." : "Can't use " + d.getFileName() + ". IRs need to be WAV, AIFF or FLAC files."); return; }
    p.loadIR (s, juce::File (good[0])); if (good.size() > 1 && s < 2) p.loadIR (1 - s, juce::File (good[1]));
}
void AmpEditor::timerCallback() {
    const bool r = *p.params.getRawParameterValue ("input") > .5f; bassIn.setToggleState (! r, juce::dontSendNotification); rhythmIn.setToggleState (r, juce::dontSendNotification); circuit.setPosition (juce::jlimit (0, 2, juce::roundToInt (p.params.getRawParameterValue ("sag")->load()))); bool any = false, both = true;
    for (int i = 0; i < 2; ++i) { const auto f = p.irFile (i); const auto m = p.irMessage (i); const bool has = f != juce::File(); any |= has && m.isEmpty(); both &= has && m.isEmpty(); slot[i].name.setButtonText (m.isNotEmpty() ? m : has ? f.getFileNameWithoutExtension() : juce::String (i == 0 ? "Load IR A..." : "Load IR B (optional, to blend with A)...")); slot[i].name.setColour (juce::TextButton::textColourOffId, m.isNotEmpty() ? col::red : has ? col::text : col::dim); for (auto* b : { &slot[i].prev, &slot[i].next, &slot[i].clear }) b->setEnabled (has); }
    { const auto f = p.irFile (2); const auto m = p.irMessage (2); const bool has = f != juce::File(); slot[2].name.setButtonText (m.isNotEmpty() ? m + " (built-in room plays)" : has ? f.getFileNameWithoutExtension() : juce::String ("Built-in studio room. Click to load your own...")); slot[2].name.setColour (juce::TextButton::textColourOffId, m.isNotEmpty() ? col::red : has ? col::text : col::dim); for (auto* b : { &slot[2].prev, &slot[2].next, &slot[2].clear }) b->setEnabled (has);
      const double v = room.getValue(); const bool ron = *p.params.getRawParameterValue ("roomOn") > .5f; roomB.setToggleState (ron && v > 0, juce::dontSendNotification); roomB.setButtonText (v <= 0 ? juce::String ("Room: none") : ron ? "Room: " + juce::String (std::max (1, juce::roundToInt (v))) + "%" : juce::String ("Room is OFF")); roomB.setColour (juce::TextButton::textColourOffId, v <= 0 ? col::dim : col::red); }
    if (noteUntil != 0 && juce::Time::getMillisecondCounter() > noteUntil) { noteUntil = 0; note.clear(); repaint(); }
    if (browser.isVisible()) browser.list.repaint();
    const bool on = *p.params.getRawParameterValue ("cab") > .5f; cab.setButtonText (! on ? "Cab is OFF" : both ? "Cab: your IRs" : any ? "Cab: your IR" : "Cab: built-in"); cab.setColour (juce::TextButton::textColourOffId, col::red); blend.setVisible (both && on);
    const juce::String cn = ! on ? (any ? "The cab is off, so your IR isn't being used. Press \"Cab is OFF\" to hear it." : "The cab is off. You're hearing the amp with no speaker.") : both ? juce::String() : any ? "This IR is the whole cab. Nothing else is mixed in." : "No IR loaded, so the built-in cab is playing."; if (cn != cabNote) { cabNote = cn; repaint(); }
    inM = std::max (p.inPeak.exchange (0), inM * .86f); outM = std::max (p.outPeak.exchange (0), outM * .86f); repaint (inBar.expanded (2)); repaint (outBar.expanded (2));
}
void AmpEditor::paint (juce::Graphics& g) {
    g.fillAll (col::back); g.setColour (col::text); g.setFont (ui::font (24.f, true)); g.drawText (edition::name, 20, 12, 200, 30, juce::Justification::centredLeft); g.setColour (col::dim); g.setFont (ui::font (13.f)); g.drawText (juce::String ("v") + PLUGIN_VERSION, getWidth() - 90, 12, 70, 30, juce::Justification::centredRight);
    if (note.isNotEmpty()) { g.setColour (col::gold); g.drawText (note, 200, 12, getWidth() - 300, 30, juce::Justification::centred, true); }
    for (auto b : { ampBox, cabBox }) { g.setColour (col::panel); g.fillRoundedRectangle (b.toFloat(), 8); }
    g.setColour (col::line); g.fillRect (cabBox.getX() + 14, slot[2].name.getY() - 14, cabBox.getWidth() - 28, 1);
    g.setColour (col::dim); g.setFont (ui::font (13.f)); if (cabNote.isNotEmpty()) { g.setColour (cabNote.startsWith ("The cab is off") ? col::red : col::dim); g.drawText (cabNote, blend.getBounds().expanded (22, 0), juce::Justification::centredLeft, true); g.setColour (col::dim); } else { g.drawText ("A", blend.getX() - 18, blend.getY(), 14, blend.getHeight(), juce::Justification::centred); g.drawText ("B", blend.getRight() + 4, blend.getY(), 14, blend.getHeight(), juce::Justification::centred); } g.drawText ("Input", bassIn.getX(), bassIn.getY() - 20, 96, 18, juce::Justification::centredLeft); g.drawText ("Circuit", circuit.getX(), circuit.getY() - 20, 96, 18, juce::Justification::centredLeft);
    auto bar = [&] (juce::Rectangle<int> r, float v) { g.setColour (col::line); g.fillRoundedRectangle (r.toFloat(), 2); const float d = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (v, -60.f) + 48) / 48); g.setColour (v >= 1.f ? col::red : col::gold); g.fillRoundedRectangle (r.toFloat().withWidth (r.getWidth() * d), 2); }; bar (inBar, inM); bar (outBar, outM);
}
void AmpEditor::resized() {
    auto r = getLocalBounds().reduced (16); r.removeFromTop (34); ampBox = r.removeFromTop (218); r.removeFromTop (12); cabBox = r; browser.setBounds (ampBox);
    auto a = ampBox.reduced (14); auto left = a.removeFromLeft (96); left.removeFromTop (20); bassIn.setBounds (left.removeFromTop (30)); left.removeFromTop (5); rhythmIn.setBounds (left.removeFromTop (30)); left.removeFromTop (28); circuit.setBounds (left.removeFromTop (75)); a.removeFromLeft (14);
    auto place = [] (Knob& k, juce::Rectangle<int> q) { k.l.setBounds (q.removeFromTop (22)); k.s.setBounds (q); }; auto big = a.removeFromLeft (396); for (auto* k : { &vol, &tre, &bass }) place (*k, big.removeFromLeft (132).reduced (4, 8)); a.removeFromLeft (10);
    auto io = a; auto i1 = io.removeFromLeft (io.getWidth() / 2), i2 = io; auto small = [&] (Knob& k, juce::Rectangle<int> q, juce::Rectangle<int>& m) { q = q.reduced (2, 24); m = q.removeFromBottom (6).reduced (6, 0); q.removeFromBottom (4); place (k, q); }; small (in, i1, inBar); small (out, i2, outBar);
    auto c = cabBox.reduced (14); auto side = c.removeFromLeft (150); cab.setBounds (side.removeFromTop (32)); side.removeFromTop (8); load.setBounds (side.removeFromTop (28)); side.removeFromTop (8); hq.setBounds (side.removeFromTop (28)); c.removeFromLeft (18);
    auto roomRow = cabBox.reduced (14).removeFromBottom (44); { auto rl = roomRow.removeFromLeft (150); roomB.setBounds (rl.removeFromTop (22)); room.setBounds (rl.removeFromTop (22)); roomRow.removeFromLeft (18); } c.removeFromBottom (44 + 12);
    auto place3 = [] (Slot& s, juce::Rectangle<int> q) { s.clear.setBounds (q.removeFromRight (60)); q.removeFromRight (6); s.next.setBounds (q.removeFromRight (32)); q.removeFromRight (4); s.prev.setBounds (q.removeFromRight (32)); q.removeFromRight (6); s.name.setBounds (q); }; place3 (slot[2], roomRow.withSizeKeepingCentre (roomRow.getWidth(), 32));
    for (int i = 0; i < 2; ++i) { auto& s = slot[i]; auto q = c.removeFromTop (32); s.clear.setBounds (q.removeFromRight (60)); q.removeFromRight (6); s.next.setBounds (q.removeFromRight (32)); q.removeFromRight (4); s.prev.setBounds (q.removeFromRight (32)); q.removeFromRight (6); s.name.setBounds (q); c.removeFromTop (8); } blend.setBounds (c.removeFromTop (28).reduced (22, 0));
}

#pragma once
// A skin: one .brackenskin file (a zip) with skin.json, background.png, the knob and socket pictures, and fonts.
// skin.json says how big the window is (design units), where each control goes, and how each kind of control is styled.
// Pictures are drawn at `scale` times the design size, so they stay sharp when the window is made bigger.
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

namespace skins {
// "#rrggbb", "#rrggbbaa" or "rgba(r,g,b,a)"
inline juce::Colour parseColour (const juce::String& t, juce::Colour fallback) {
    const auto s = t.trim();
    if (s.startsWithChar ('#') && (s.length() == 7 || s.length() == 9)) { const auto h = s.substring (1); return s.length() == 7 ? juce::Colour ((juce::uint32) (0xff000000u | (juce::uint32) h.getHexValue32())) : juce::Colour ((juce::uint8) h.substring (0, 2).getHexValue32(), (juce::uint8) h.substring (2, 4).getHexValue32(), (juce::uint8) h.substring (4, 6).getHexValue32(), (juce::uint8) h.substring (6, 8).getHexValue32()); }
    if (s.startsWithIgnoreCase ("rgb")) { auto n = juce::StringArray::fromTokens (s.fromFirstOccurrenceOf ("(", false, false).upToFirstOccurrenceOf (")", false, false), ",", {}); if (n.size() >= 3) return juce::Colour ((juce::uint8) juce::jlimit (0, 255, n[0].trim().getIntValue()), (juce::uint8) juce::jlimit (0, 255, n[1].trim().getIntValue()), (juce::uint8) juce::jlimit (0, 255, n[2].trim().getIntValue()), n.size() > 3 ? juce::jlimit (0.f, 1.f, n[3].trim().getFloatValue()) : 1.f); }
    return fallback;
}
struct Style {
    juce::String kind; juce::var v;                                  // kind: button, text, meter, slider, knob
    juce::Colour col (const char* key, juce::Colour fallback = juce::Colours::magenta) const { return parseColour (v.getProperty (key, {}).toString(), fallback); }
    float num (const char* key, float fallback) const { const auto x = v.getProperty (key, {}); return x.isVoid() ? fallback : (float) (double) x; }
};
struct Layer { juce::Image image; bool turns = false; };
struct Control {
    juce::String id, type, style, text, format, align, plugged, empty; juce::Rectangle<float> rect; juce::Point<float> centre; float radius = 0, track = 0, sweep0 = -144, sweep1 = 144;
    std::vector<float> stops;                                        // selector: the pointer's angle at each position
    juce::String param; juce::StringArray pictures;                  // picture: which picture shows depends on this setting's value (0, 1, 2...)
    juce::var v;                                                     // everything skin.json says about it, for the optional extras: a knob's "arc", a selector's "axis"
};
class Skin {
public:
    juce::String name, problem; juce::Rectangle<int> size; float scale = 2; juce::Image background;
    std::map<juce::String, Control> controls; std::map<juce::String, Style> styles; std::map<juce::String, juce::Image> images; std::map<juce::String, std::vector<Layer>> knobs;
    std::map<juce::String, juce::Typeface::Ptr> fonts; juce::var extra;
    bool ok() const { return problem.isEmpty() && background.isValid(); }
    const Control* get (const juce::String& id) const { auto i = controls.find (id); return i == controls.end() ? nullptr : &i->second; }
    const Style& style (const juce::String& n) const { static const Style none; auto i = styles.find (n); return i == styles.end() ? none : i->second; }
    juce::FontOptions font (const Style& s) const {
        const auto key = s.v.getProperty ("font", {}).toString(); const float h = s.num ("size", 13); auto i = fonts.find (key);
        return i != fonts.end() && i->second != nullptr ? juce::FontOptions (i->second).withPointHeight (h) : juce::FontOptions().withPointHeight (h);
    }
    juce::Colour colour (const char* key, juce::Colour fallback) const { return parseColour (extra.getProperty (key, {}).toString(), fallback); }

    static Skin fromZip (juce::InputStream* in, const juce::String& fallbackName) {      // takes ownership of in
        Skin s; s.name = fallbackName; std::unique_ptr<juce::InputStream> owner (in); if (in == nullptr) { s.problem = "couldn't open the file"; return s; }
        juce::ZipFile z (*in); auto read = [&] (const juce::String& n) -> juce::MemoryBlock {
            juce::MemoryBlock m; for (int i = 0; i < z.getNumEntries(); ++i) { auto* e = z.getEntry (i); if (e->filename == n || e->filename.endsWith ("/" + n)) { std::unique_ptr<juce::InputStream> st (z.createStreamForEntry (i)); if (st) st->readIntoMemoryBlock (m); break; } } return m; };
        const auto js = read ("skin.json"); if (js.isEmpty()) { s.problem = "it has no skin.json"; return s; }
        const auto root = juce::JSON::parse (js.toString()); if (! root.isObject()) { s.problem = "its skin.json can't be read"; return s; }
        s.load (root, read); return s;
    }
    template <class Read> void load (const juce::var& root, Read&& read) {
        if (root.hasProperty ("name") && root["name"].toString().isNotEmpty()) name = root["name"].toString();
        const auto sz = root["size"]; size = { 0, 0, (int) sz[0], (int) sz[1] }; scale = (float) (double) root.getProperty ("scale", 2.0); extra = root.getProperty ("colours", {});
        if (size.isEmpty() || size.getWidth() > 3000 || size.getHeight() > 3000) { problem = "its size is missing"; return; }
        auto image = [&] (const juce::String& f) { const auto m = read (f); return m.isEmpty() ? juce::Image() : juce::ImageFileFormat::loadFrom (m.getData(), m.getSize()); };
        background = image (root.getProperty ("background", "background.png").toString()); if (! background.isValid()) { problem = "its background picture is missing"; return; }
        if (background.getWidth() > size.getWidth() * 4 + 8 || background.getHeight() > size.getHeight() * 4 + 8) { problem = "its background picture is too big"; return; }
        if (auto* f = root["fonts"].getDynamicObject()) for (auto& p : f->getProperties()) { const auto m = read (p.value.toString()); if (! m.isEmpty()) fonts[p.name.toString()] = juce::Typeface::createSystemTypefaceFor (m.getData(), m.getSize()); }
        if (auto* st = root["styles"].getDynamicObject()) for (auto& p : st->getProperties()) {
            Style y; y.kind = p.value["kind"].toString(); y.v = p.value; styles[p.name.toString()] = y;
            if (y.kind == "knob") if (auto* ls = p.value["layers"].getArray()) { auto& v = knobs[p.name.toString()]; for (auto& l : *ls) v.push_back ({ image (l["file"].toString()), (bool) l["turns"] }); }
        }
        if (auto* cs = root["controls"].getDynamicObject()) for (auto& p : cs->getProperties()) {
            const auto& o = p.value; Control c; c.v = o; c.id = p.name.toString(); c.type = o["type"].toString(); c.style = o["style"].toString(); c.text = o["text"].toString(); c.format = o["format"].toString(); c.align = o["align"].toString(); c.track = (float) (double) o.getProperty ("track", 0.0);
            if (auto* r = o["rect"].getArray(); r && r->size() == 4) c.rect = { (float) (double) (*r)[0], (float) (double) (*r)[1], (float) (double) (*r)[2], (float) (double) (*r)[3] };
            if (auto* r = o["centre"].getArray(); r && r->size() == 2) { c.centre = { (float) (double) (*r)[0], (float) (double) (*r)[1] }; c.radius = (float) (double) o["radius"]; const float half = c.type == "jack" ? (float) (double) o.getProperty ("size", c.radius * 2) / 2 : c.radius; c.rect = { c.centre.x - half, c.centre.y - half, half * 2, half * 2 }; }
            if (auto* w = o["sweep"].getArray(); w && w->size() == 2) { c.sweep0 = (float) (double) (*w)[0]; c.sweep1 = (float) (double) (*w)[1]; }
            if (auto* st = o["stops"].getArray()) for (auto& v : *st) c.stops.push_back ((float) (double) v);
            if (c.type == "picture") { c.param = o["param"].toString(); if (auto* ps = o["pictures"].getArray()) for (auto& f : *ps) { c.pictures.add (f.toString()); if (! images.count (f.toString())) images[f.toString()] = image (f.toString()); } }
            if (c.type == "jack") { c.plugged = o["plugged"].toString(); c.empty = o["empty"].toString(); for (auto f : { c.plugged, c.empty }) if (f.isNotEmpty() && ! images.count (f)) images[f] = image (f); }
            controls[c.id] = c;
        }
        for (auto need : { "volume", "treble", "bass", "in", "out", "bassIn", "rhythmIn", "cab", "load", "hq", "irA", "irB", "irRoom", "room", "roomOn" }) if (! get (need)) { problem = juce::String ("it has no ") + need + " control"; return; }
    }
};
}

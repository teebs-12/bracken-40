#pragma once
#include "Processor.h"
#include "Fonts.h"
// The IR browser inside the plugin window: folders and files as a plain list, one click loads a file.
// It doesn't use the system's file window, so it behaves the same in every host.
class IRBrowser : public juce::Component, private juce::ListBoxModel {
public:
    static constexpr const char* types = "*.wav;*.aif;*.aiff;*.flac"; static constexpr const char* extensions = "wav;aif;aiff;flac";
    std::function<void()> onElsewhere; juce::ListBox list { {}, this }; juce::TextButton up { "Up a folder" }, elsewhere { ui::filesButton }, done { "Done" };
    explicit IRBrowser (AmpProcessor& pr) : p (pr) {
        for (auto* c : std::initializer_list<juce::Component*> { &list, &up, &elsewhere, &done }) addAndMakeVisible (c); list.setRowHeight (24); list.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, edition::list::thumb); list.setColour (juce::ListBox::backgroundColourId, edition::list::back); list.setWantsKeyboardFocus (true);
        up.onClick = [this] { const auto from = folder; go (folder.getParentDirectory()); select (from); }; done.onClick = [this] { setVisible (false); }; elsewhere.onClick = [this] { if (onElsewhere) onElsewhere(); };
        up.setTooltip ("Up a folder\nGoes to the folder that holds this one."); elsewhere.setTooltip (ui::filesTip); done.setTooltip ("Done\nCloses the list. Your IR stays loaded."); setWantsKeyboardFocus (true);
    }
    static juce::File& notesFolder() { static juce::File f; return f; }           // the tests keep their notes somewhere else, so they never touch yours
    void open (int s) { slot = s; const bool room = s == 2; if (room != forRoom) { std::swap (folder, otherFolder); forRoom = room; } const auto f = p.irFile (s), other = room ? juce::File() : p.irFile (1 - s); const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory); juce::File start = f.getParentDirectory(); if (f == juce::File() || ! start.isDirectory()) start = folder; if (! start.isDirectory() && other != juce::File()) start = other.getParentDirectory(); if (! start.isDirectory()) start = juce::File (remembered()); if (! start.isDirectory()) start = home.getChildFile (room ? "Impulse-Responses/Rooms" : "Impulse-Responses"); if (! start.isDirectory()) start = home.getChildFile ("Impulse-Responses"); if (! start.isDirectory()) start = home; go (start); select (f); setVisible (true); toFront (false); if (list.isShowing()) list.grabKeyboardFocus(); }
    void go (const juce::File& d) {
        if (! d.isDirectory()) return; folder = d; rows.clear(); auto add = [&] (int what, const juce::String& pat) { auto a = d.findChildFiles (what, false, pat); struct Cmp { static int compareElements (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()); } } cmp; a.sort (cmp); for (auto& f : a) if (! f.isHidden() && ! f.getFileName().startsWithChar ('.')) rows.add (f); };
        add (juce::File::findDirectories, "*"); folders = rows.size(); add (juce::File::findFiles, types); zips = d.getNumberOfChildFiles (juce::File::findFiles, "*.zip"); quiet = true; list.deselectAllRows(); list.updateContent(); list.setVerticalPosition (0); quiet = false; up.setEnabled (d.getParentDirectory() != d); if (rows.size() > folders) remember (d.getFullPathName()); repaint();
    }
    juce::File where() const { return folder; } int slotNow() const { return slot; } juce::File row (int r) const { return rows[r]; } int count() const { return rows.size(); }
    void press (int r) { if (! juce::isPositiveAndBelow (r, rows.size())) return; if (r < folders) go (juce::File (rows[r])); else p.loadIR (slot, rows[r]); }
    void paint (juce::Graphics& g) override {
        g.setColour (edition::list::panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8); g.setColour (edition::list::gold); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (.5f), 8, 1);
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName(); auto name = folder.getFullPathName(); if (name.startsWith (home)) name = "Home" + name.substring (home.length()); g.setFont (ui::font (14.f, true)); g.drawText (slot == 0 ? "IR A" : slot == 1 ? "IR B" : "Room", head.withWidth (44), juce::Justification::centredLeft); g.setColour (edition::list::dim); g.setFont (ui::font (13.f)); auto parts = juce::StringArray::fromTokens (name, juce::File::getSeparatorString(), {}); parts.removeEmptyStrings(); bool cut = false; const auto f = g.getCurrentFont(); auto text = [&] { return (cut ? juce::String ("...  /  ") : juce::String()) + parts.joinIntoString ("  /  "); }; while (parts.size() > 1 && juce::GlyphArrangement::getStringWidth (f, text()) > head.getWidth() - 52) { parts.remove (0); cut = true; } g.drawText (text(), head.withTrimmedLeft (48), juce::Justification::centredLeft, true);
    }
    void paintOverChildren (juce::Graphics& g) override { if (rows.size() > folders || (folders > 0 && zips == 0)) return; auto r = list.getBounds().withTrimmedTop (folders * 24); if (r.getHeight() < 30) return; g.setColour (edition::list::dim); g.setFont (ui::font (14.f)); g.drawFittedText (zips > 0 ? juce::String ("No IRs to load here, but there's a zip file. Unzip it ") + ui::filesIn + " first." : juce::String ("Nothing to load in this folder. IRs need to be WAV, AIFF or FLAC files."), r.reduced (20, 4), juce::Justification::centred, 2); }
    void resized() override { auto r = getLocalBounds().reduced (12, 10); auto top = r.removeFromTop (28); done.setBounds (top.removeFromRight (70)); top.removeFromRight (6); elsewhere.setBounds (top.removeFromRight (112)); top.removeFromRight (6); up.setBounds (top.removeFromRight (104)); top.removeFromRight (10); head = top; r.removeFromTop (8); list.setBounds (r); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { setVisible (false); return true; } return false; }
private:
    int getNumRows() override { return rows.size(); }
    void paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool sel) override {
        if (! juce::isPositiveAndBelow (r, rows.size())) return; const bool dir = r < folders, live = ! dir && rows[r] == p.irFile (slot); if (sel || live) { g.setColour (live ? edition::list::gold : edition::list::line); g.fillRoundedRectangle (2, 1, (float) w - 4, (float) h - 2, 4); }
        g.setColour (live ? edition::list::back : dir ? edition::list::gold : edition::list::text); if (dir) { juce::Path t; t.addTriangle (10, h * .5f - 5, 10, h * .5f + 5, 17, h * .5f); g.fillPath (t); } g.setFont (ui::font (14.f)); g.drawText (dir ? rows[r].getFileName() : rows[r].getFileNameWithoutExtension(), 26, 0, w - 34, h, juce::Justification::centredLeft, true);
    }
    void listBoxItemClicked (int r, const juce::MouseEvent&) override { if (r < folders) press (r); }
    void selectedRowsChanged (int r) override { if (! quiet && r >= folders) press (r); list.repaint(); }          // so the arrow keys audition too
    void returnKeyPressed (int r) override { press (r); }
    void select (const juce::File& f) { const int i = rows.indexOf (f); if (i >= 0) { quiet = true; list.selectRow (i); quiet = false; } }
    // the last folder used, kept between sessions
    juce::File note (const char* name = edition::name) const { if (notesFolder() != juce::File()) return notesFolder().getChildFile (forRoom ? "room.txt" : "ir.txt"); auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory); if (ui::onMac) d = d.getChildFile ("Application Support"); return d.getChildFile (name).getChildFile (forRoom ? "last room folder.txt" : "last IR folder.txt"); }
    juce::String remembered() const { const auto f = note(); return (f.existsAsFile() || edition::olderName == nullptr ? f : note (edition::olderName)).loadFileAsString().trim(); }
    void remember (const juce::String& s) { if (remembered() != s && note().getParentDirectory().createDirectory()) note().replaceWithText (s); }
    AmpProcessor& p; juce::File folder, otherFolder; bool forRoom = false; juce::Array<juce::File> rows; int slot = 0, folders = 0, zips = 0; bool quiet = false; juce::Rectangle<int> head;
};

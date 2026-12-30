// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
#include "PluginEditor.h"

namespace polly
{
/** The preset browser: All, Start here, Collections, Technique, Genre, Origin and User, with a level filter and search. */
class Browser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit Browser (Editor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    /** What [<] and [>] step through: the open list, or every factory preset. */
    std::vector<int> stepList() const;
    struct Row { int index = -2; juce::File file; juce::String name, meta, line; };
private:
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;
    void returnKeyPressed (int) override;
    std::vector<int> filtered() const;
    struct Subs : juce::ListBoxModel
    {
        explicit Subs (Browser& b) : owner (b) {}
        int getNumRows() override { return (int) list.size(); }
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
        void listBoxItemClicked (int r, const juce::MouseEvent&) override { owner.sub = list[(size_t) r].first; owner.refresh(); }
        Browser& owner; std::vector<std::pair<juce::String, int>> list;
    };
    Editor& ed; Subs subs { *this };
    juce::TextEditor search; juce::TextButton close { "Close" }; juce::OwnedArray<juce::TextButton> groups, levels;
    juce::ListBox left { {}, &subs }, right { {}, this };
    juce::String group = "All", sub; uint32_t lv = 0; std::vector<Row> rows; juce::String heading;
};

/** Asks before anything that can't be undone, or for a name. */
class Dialog : public juce::Component
{
public:
    Dialog (const juce::String& title, const juce::String& text, const juce::String& ok, const juce::String* name, bool danger, std::function<void (juce::String)>, std::function<void()> onClose);
    void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void focus();
private:
    void finish (bool);
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (460, hasName ? 216 : 170); }
    juce::String title, text; bool hasName; juce::TextEditor name; juce::TextButton ok, cancel { "Cancel" };
    std::function<void (juce::String)> done; std::function<void()> closed;
};
} // namespace polly

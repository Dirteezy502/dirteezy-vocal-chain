#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace dvcui
{
namespace Colours
{
    const juce::Colour bg       { 0xff0f0f12 };
    const juce::Colour panel    { 0xff1a1a1f };
    const juce::Colour panelHi  { 0xff24242b };
    const juce::Colour gold     { 0xffd4af37 };
    const juce::Colour goldDim  { 0xff7a6522 };
    const juce::Colour text     { 0xffe8e6e1 };
    const juce::Colour textDim  { 0xff8a8890 };
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (juce::FontOptions (13.0f, juce::Font::bold)); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

/** One effect module: title + power switch + a row of controls. */
class ModulePanel : public juce::Component
{
public:
    enum class Kind { Knob, Combo, Toggle };
    struct Control { const char* paramId; const char* label; Kind kind = Kind::Knob; };

    ModulePanel (juce::AudioProcessorValueTreeState&, const juce::String& title, const char* onParamId,
                 std::vector<Control> controls);

    int getNumSlots() const { return (int) controls.size(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void setStatusText (const juce::String& s) { if (s != status) { status = s; repaint(); } }

private:
    struct Item
    {
        Control def;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    };

    void updateEnabledLook();

    juce::String title, status;
    juce::ToggleButton power;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttachment;
    std::vector<Item> controls;
};
} // namespace dvcui

//==============================================================================
class DirteezyVocalChainEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit DirteezyVocalChainEditor (DirteezyVocalChainProcessor&);
    ~DirteezyVocalChainEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetList();
    void presetChosen();
    void savePreset();
    void saveAsPreset();
    void deletePreset();
    void askOverwriteThenSave (const juce::String& name);

    DirteezyVocalChainProcessor& proc;
    dvcui::LookAndFeel lnf;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, saveAsBtn { "SAVE AS" },
                     deleteBtn { "DELETE" }, folderBtn { "FOLDER" };
    juce::String tunerText { "--" };

    std::vector<std::unique_ptr<dvcui::ModulePanel>> panels;
    dvcui::ModulePanel* compPanel = nullptr;
    std::vector<std::vector<dvcui::ModulePanel*>> rows;

    juce::StringArray factoryNames, userNames;
    juce::String shownPreset;
    bool shownIsUser = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DirteezyVocalChainEditor)
};

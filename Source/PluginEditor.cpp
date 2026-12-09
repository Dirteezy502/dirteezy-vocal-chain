#include "PluginEditor.h"

using namespace dvcui;

//==============================================================================
// Look and feel
//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Colours::bg);
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::ComboBox::backgroundColourId, Colours::panelHi);
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::outlineColourId, Colours::goldDim);
    setColour (juce::ComboBox::arrowColourId, Colours::gold);
    setColour (juce::PopupMenu::backgroundColourId, Colours::panel);
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::goldDim);
    setColour (juce::PopupMenu::headerTextColourId, Colours::gold);
    setColour (juce::TextButton::buttonColourId, Colours::panelHi);
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextButton::textColourOnId, Colours::gold);
    setColour (juce::AlertWindow::backgroundColourId, Colours::panel);
    setColour (juce::AlertWindow::textColourId, Colours::text);
    setColour (juce::AlertWindow::outlineColourId, Colours::gold);
    setColour (juce::TextEditor::backgroundColourId, Colours::bg);
    setColour (juce::TextEditor::textColourId, Colours::text);
    setColour (juce::TextEditor::outlineColourId, Colours::goldDim);
    setColour (juce::TextEditor::focusedOutlineColourId, Colours::gold);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float track = 3.5f;
    const bool enabled = s.isEnabled();

    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff2e2e36));
    g.strokePath (bgArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, start, angle, true);
    g.setColour (enabled ? Colours::gold : Colours::goldDim);
    g.strokePath (valArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = radius - track * 2.8f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a44), centre.x, centre.y - knobR,
                                             juce::Colour (0xff17171c), centre.x, centre.y + knobR, false));
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -knobR + 3.0f, 3.0f, knobR * 0.5f, 1.5f);
    g.setColour (enabled ? Colours::text : Colours::textDim);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    if (b.getButtonText().isEmpty())   // power switch: a small pill with a light
    {
        g.setColour (on ? Colours::gold.withAlpha (0.25f) : juce::Colour (0xff2a2a31));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (on ? Colours::gold : Colours::textDim.withAlpha (highlighted ? 0.9f : 0.6f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
        const float d = r.getHeight() - 8.0f;
        const float cx = on ? r.getRight() - d - 4.0f : r.getX() + 4.0f;
        g.fillEllipse (cx, r.getCentreY() - d * 0.5f, d, d);
        return;
    }

    g.setColour (on ? Colours::gold.withAlpha (0.25f) : Colours::panelHi);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? Colours::gold : Colours::goldDim);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setColour (on ? Colours::gold : Colours::textDim);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? Colours::goldDim : (highlighted ? juce::Colour (0xff2f2f38) : Colours::panelHi));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (highlighted ? Colours::gold : Colours::goldDim);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (box.hasKeyboardFocus (true) ? Colours::gold : Colours::goldDim);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (Colours::gold);
    g.fillPath (arrow);
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (12.0f));
    l->setColour (juce::Label::textColourId, Colours::text);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
}

//==============================================================================
// Module panel
//==============================================================================
ModulePanel::ModulePanel (juce::AudioProcessorValueTreeState& apvts, const juce::String& t,
                          const char* onParamId, std::vector<Control> defs)
    : title (t)
{
    if (onParamId != nullptr)
    {
        addAndMakeVisible (power);
        power.setTooltip ("Turn " + title + " on/off");
        powerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, onParamId, power);
        power.onStateChange = [this] { updateEnabledLook(); };
    }

    for (auto& d : defs)
    {
        Item item;
        item.def = d;

        item.label = std::make_unique<juce::Label> ("", d.label);
        item.label->setJustificationType (juce::Justification::centred);
        item.label->setFont (juce::FontOptions (11.5f, juce::Font::bold));
        item.label->setColour (juce::Label::textColourId, Colours::textDim);
        item.label->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (*item.label);

        if (d.kind == Kind::Knob)
        {
            item.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
            item.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
            item.slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            item.slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                              juce::MathConstants<float>::pi * 2.75f, true);
            addAndMakeVisible (*item.slider);
            item.sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, d.paramId, *item.slider);
        }
        else if (d.kind == Kind::Combo)
        {
            item.combo = std::make_unique<juce::ComboBox>();
            if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (d.paramId)))
                item.combo->addItemList (p->choices, 1);
            addAndMakeVisible (*item.combo);
            item.ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, d.paramId, *item.combo);
        }
        else
        {
            item.toggle = std::make_unique<juce::ToggleButton> ("ON");
            addAndMakeVisible (*item.toggle);
            item.ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, d.paramId, *item.toggle);
        }
        controls.push_back (std::move (item));
    }
    updateEnabledLook();
}

void ModulePanel::updateEnabledLook()
{
    const bool on = ! power.isVisible() || power.getToggleState();
    for (auto& c : controls)
    {
        if (c.slider) c.slider->setAlpha (on ? 1.0f : 0.45f);
        if (c.combo)  c.combo->setAlpha (on ? 1.0f : 0.45f);
        if (c.toggle) c.toggle->setAlpha (on ? 1.0f : 0.45f);
        c.label->setAlpha (on ? 1.0f : 0.5f);
    }
    repaint();
}

void ModulePanel::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = ! power.isVisible() || power.getToggleState();

    g.setColour (Colours::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (on ? Colours::goldDim : juce::Colour (0xff2a2a30));
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    g.setColour (on ? Colours::gold : Colours::textDim);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (title.toUpperCase(), 12, 6, getWidth() - 80, 20, juce::Justification::centredLeft);

    if (status.isNotEmpty())
    {
        g.setColour (Colours::textDim);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (status, getWidth() - 140, 6, 80, 20, juce::Justification::centredRight);
    }
}

void ModulePanel::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    auto top = r.removeFromTop (22);
    if (power.isVisible()) power.setBounds (top.removeFromRight (36).withSizeKeepingCentre (36, 18));
    r.removeFromTop (4);

    if (controls.empty()) return;
    const int slotW = r.getWidth() / (int) controls.size();

    for (auto& c : controls)
    {
        auto slot = r.removeFromLeft (slotW).reduced (2, 0);
        c.label->setBounds (slot.removeFromTop (16));

        if (c.slider)
            c.slider->setBounds (slot);
        else
        {
            auto box = slot.withSizeKeepingCentre (std::min (slot.getWidth(), 86), 26).translated (0, -10);
            if (c.combo)  c.combo->setBounds (box);
            if (c.toggle) c.toggle->setBounds (box.withSizeKeepingCentre (std::min (box.getWidth(), 56), 24));
        }
    }
}

//==============================================================================
// Editor
//==============================================================================
DirteezyVocalChainEditor::DirteezyVocalChainEditor (DirteezyVocalChainProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;
    using K = ModulePanel::Kind;

    auto make = [&] (const juce::String& title, const char* onId, std::vector<ModulePanel::Control> c)
    {
        panels.push_back (std::make_unique<ModulePanel> (s, title, onId, std::move (c)));
        addAndMakeVisible (*panels.back());
        return panels.back().get();
    };

    auto* gate  = make ("Gate", "gate_on", { { "gate_thresh", "THRESH" }, { "gate_release", "RELEASE" } });
    auto* tune  = make ("Tuner", "tune_on", { { "tune_key", "KEY", K::Combo }, { "tune_scale", "SCALE", K::Combo },
                                              { "tune_speed", "RETUNE" }, { "tune_strength", "AMOUNT" } });
    auto* eq    = make ("EQ", "eq_on", { { "eq_lowcut", "LOW CUT" }, { "eq_mud", "MUD" }, { "eq_presence", "PRESENCE" },
                                         { "eq_air", "AIR" }, { "eq_tone", "TONE" } });
    compPanel   = make ("Compressor", "comp_on", { { "comp_thresh", "THRESH" }, { "comp_ratio", "RATIO" },
                                                   { "comp_attack", "ATTACK" }, { "comp_release", "RELEASE" },
                                                   { "comp_makeup", "MAKEUP" } });
    auto* deess = make ("De-Esser", "deess_on", { { "deess_freq", "FREQ" }, { "deess_thresh", "THRESH" } });
    auto* sat   = make ("Saturation", "sat_on", { { "sat_drive", "DRIVE" }, { "sat_mix", "MIX" } });
    auto* radio = make ("Radio / Phone", "radio_on", { { "radio_band", "NARROW" }, { "radio_drive", "DRIVE" },
                                                       { "radio_noise", "STATIC" }, { "radio_mix", "MIX" } });
    auto* dbl   = make ("Doubler", "dbl_on", { { "dbl_width", "WIDTH" }, { "dbl_detune", "DETUNE" } });
    auto* dly   = make ("Delay", "dly_on", { { "dly_time", "TIME", K::Combo }, { "dly_feedback", "FEEDBACK" },
                                             { "dly_tone", "TONE" }, { "dly_mix", "MIX" },
                                             { "dly_pingpong", "PING-PONG", K::Toggle } });
    auto* verb  = make ("Reverb", "verb_on", { { "verb_size", "SIZE" }, { "verb_damp", "DAMP" },
                                               { "verb_predelay", "PRE-DLY" }, { "verb_mix", "MIX" } });
    auto* out   = make ("Output", nullptr, { { "out_gain", "GAIN" } });

    rows = { { gate, tune, eq }, { compPanel, deess, sat }, { radio, dbl, out }, { dly, verb } };

    // --- preset bar ---
    addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Init");
    presetBox.onChange = [this] { presetChosen(); };
    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &saveAsBtn, &deleteBtn, &folderBtn })
        addAndMakeVisible (*b);

    prevBtn.onClick   = [this] { proc.presets.loadNext (-1); refreshPresetList(); };
    nextBtn.onClick   = [this] { proc.presets.loadNext (+1); refreshPresetList(); };
    saveBtn.onClick   = [this] { savePreset(); };
    saveAsBtn.onClick = [this] { saveAsPreset(); };
    deleteBtn.onClick = [this] { deletePreset(); };
    folderBtn.onClick = []
    {
        auto f = PresetManager::getUserFolder();
        f.createDirectory();
        f.revealToUser();
    };
    saveBtn.setTooltip ("Save over the current preset (asks for a name if it's a factory preset)");
    folderBtn.setTooltip ("Open your preset folder (back it up or share presets)");

    refreshPresetList();
    setSize (1120, 700);
    startTimerHz (20);
}

DirteezyVocalChainEditor::~DirteezyVocalChainEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DirteezyVocalChainEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);

    auto header = getLocalBounds().removeFromTop (64).reduced (18, 0);
    g.setColour (Colours::gold);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("DIRTEEZY", header.removeFromLeft (150), juce::Justification::centredLeft);
    g.setColour (Colours::text);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("VOCAL CHAIN", header.removeFromLeft (110).translated (-14, 2), juce::Justification::centredLeft);

    // tuner readout
    auto tunerArea = getLocalBounds().removeFromTop (64).removeFromRight (190).reduced (18, 14);
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (tunerArea.toFloat(), 6.0f);
    g.setColour (Colours::goldDim);
    g.drawRoundedRectangle (tunerArea.toFloat(), 6.0f, 1.0f);
    g.setColour (Colours::textDim);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("PITCH", tunerArea.removeFromLeft (46), juce::Justification::centred);
    g.setColour (Colours::gold);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText (tunerText, tunerArea, juce::Justification::centred);

    g.setColour (Colours::goldDim.withAlpha (0.5f));
    g.drawHorizontalLine (64, 18.0f, (float) getWidth() - 18.0f);
}

void DirteezyVocalChainEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (64);

    // preset bar in the middle of the header
    auto bar = header.reduced (0, 16).withTrimmedLeft (290).withTrimmedRight (200);
    prevBtn.setBounds (bar.removeFromLeft (28)); bar.removeFromLeft (4);
    presetBox.setBounds (bar.removeFromLeft (220)); bar.removeFromLeft (4);
    nextBtn.setBounds (bar.removeFromLeft (28)); bar.removeFromLeft (10);
    for (auto* b : { &saveBtn, &saveAsBtn, &deleteBtn, &folderBtn })
    {
        b->setBounds (bar.removeFromLeft (b == &saveAsBtn ? 74 : 64));
        bar.removeFromLeft (4);
    }

    r = r.reduced (14, 10);
    const int rowH = r.getHeight() / (int) rows.size();
    for (auto& row : rows)
    {
        auto rowArea = r.removeFromTop (rowH);
        int slots = 0;
        for (auto* pnl : row) slots += std::max (1, pnl->getNumSlots());
        const int totalW = rowArea.getWidth() - 8 * ((int) row.size() - 1);
        for (size_t i = 0; i < row.size(); ++i)
        {
            const bool last = i + 1 == row.size();
            const int w = last ? rowArea.getWidth() : totalW * std::max (1, row[i]->getNumSlots()) / slots;
            row[i]->setBounds (rowArea.removeFromLeft (w).reduced (0, 4));
            rowArea.removeFromLeft (8);
        }
    }
}

void DirteezyVocalChainEditor::timerCallback()
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    auto noteName = [] (float midi)
    {
        const int n = (int) std::lround (midi);
        return juce::String (names[(n % 12 + 12) % 12]) + juce::String (n / 12 - 1);
    };

    const float det = proc.tuner.detectedMidi.load();
    const float tgt = proc.tuner.targetMidi.load();
    const bool tunerOn = proc.apvts.getRawParameterValue ("tune_on")->load() > 0.5f;

    juce::String t = "--";
    if (tunerOn && det > 0.0f && tgt > 0.0f)
    {
        const int cents = (int) std::lround ((det - tgt) * 100.0f);
        t = noteName (tgt) + "  " + (cents >= 0 ? "+" : "") + juce::String (cents) + "c";
    }
    if (t != tunerText) { tunerText = t; repaint (getWidth() - 200, 0, 200, 64); }

    const float gr = proc.comp.gainReduction.load();
    compPanel->setStatusText (gr < -0.1f ? "GR " + juce::String (gr, 1) + " dB" : juce::String());

    // keep the preset box in sync if the host restored a session
    if (proc.presets.getCurrentName() != shownPreset || proc.presets.isCurrentUser() != shownIsUser)
        refreshPresetList();
}

void DirteezyVocalChainEditor::refreshPresetList()
{
    factoryNames = proc.presets.getFactoryNames();
    userNames = proc.presets.getUserNames();
    shownPreset = proc.presets.getCurrentName();
    shownIsUser = proc.presets.isCurrentUser();

    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("FACTORY");
    for (int i = 0; i < factoryNames.size(); ++i)
        presetBox.addItem (factoryNames[i], 1 + i);
    presetBox.addSeparator();
    presetBox.addSectionHeading ("MY PRESETS");
    if (userNames.isEmpty())
        presetBox.addItem ("(none saved yet)", 999);
    for (int i = 0; i < userNames.size(); ++i)
        presetBox.addItem (userNames[i], 1000 + i);
    presetBox.setItemEnabled (999, false);

    const int id = shownIsUser ? (userNames.contains (shownPreset) ? 1000 + userNames.indexOf (shownPreset) : 0)
                               : (factoryNames.contains (shownPreset) ? 1 + factoryNames.indexOf (shownPreset) : 0);
    if (id > 0) presetBox.setSelectedId (id, juce::dontSendNotification);
    else        presetBox.setText (shownPreset, juce::dontSendNotification);

    deleteBtn.setEnabled (shownIsUser);
}

void DirteezyVocalChainEditor::presetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1000)                         proc.presets.loadUser (userNames[id - 1000]);
    else if (id >= 1 && id < 999)           proc.presets.loadFactory (id - 1);
    refreshPresetList();
}

void DirteezyVocalChainEditor::savePreset()
{
    if (proc.presets.isCurrentUser())
    {
        if (! proc.presets.saveUser (proc.presets.getCurrentName()))
            juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOk (juce::MessageBoxIconType::WarningIcon,
                "Couldn't save", "The preset couldn't be written to:\n" + PresetManager::getUserFolder().getFullPathName()), nullptr);
        refreshPresetList();
    }
    else
    {
        saveAsPreset();
    }
}

void DirteezyVocalChainEditor::saveAsPreset()
{
    auto* w = new juce::AlertWindow ("Save Preset", "Name your preset:", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.presets.isCurrentUser() ? proc.presets.getCurrentName() : juce::String());
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<DirteezyVocalChainEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        const auto name = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim());
        if (name.isEmpty()) return;
        safe->askOverwriteThenSave (name);
    }), true);
}

void DirteezyVocalChainEditor::askOverwriteThenSave (const juce::String& name)
{
    juce::Component::SafePointer<DirteezyVocalChainEditor> safe (this);
    auto doSave = [safe, name]
    {
        if (safe == nullptr) return;
        if (! safe->proc.presets.saveUser (name))
            juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOk (juce::MessageBoxIconType::WarningIcon,
                "Couldn't save", "The preset couldn't be written to:\n" + PresetManager::getUserFolder().getFullPathName()), nullptr);
        safe->refreshPresetList();
    };

    if (! proc.presets.userPresetExists (name)) { doSave(); return; }

    juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::QuestionIcon,
        "Replace preset?", "\"" + name + "\" already exists. Replace it?", "REPLACE", "CANCEL", this),
        [doSave] (int r) { if (r == 1) doSave(); });
}

void DirteezyVocalChainEditor::deletePreset()
{
    if (! proc.presets.isCurrentUser()) return;
    const auto name = proc.presets.getCurrentName();

    juce::Component::SafePointer<DirteezyVocalChainEditor> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::WarningIcon,
        "Delete preset?", "Delete \"" + name + "\"? This can't be undone.", "DELETE", "CANCEL", this),
        [safe, name] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            safe->proc.presets.deleteUser (name);
            safe->refreshPresetList();
        });
}

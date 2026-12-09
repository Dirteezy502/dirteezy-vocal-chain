#include "PresetManager.h"

namespace
{
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;   // real (unnormalised) values
};

// Key and scale are never touched by presets - they belong to the song, not the sound.
const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> list
    {
        { "Init", {} },

        // dark, warm, intimate - top end rolled off, gentle tuning, short dark room
        { "Late Night Toronto", {
            { "tune_on", 1 }, { "tune_speed", 45 }, { "tune_strength", 85 },
            { "gate_on", 1 }, { "gate_thresh", -52 },
            { "eq_on", 1 }, { "eq_lowcut", 100 }, { "eq_mud", -3 }, { "eq_presence", 1 }, { "eq_air", 0 }, { "eq_tone", 9000 },
            { "comp_on", 1 }, { "comp_thresh", -20 }, { "comp_ratio", 3 }, { "comp_attack", 12 }, { "comp_release", 140 }, { "comp_makeup", 4 },
            { "deess_on", 1 }, { "deess_freq", 6500 }, { "deess_thresh", -30 },
            { "sat_on", 1 }, { "sat_drive", 15 }, { "sat_mix", 30 },
            { "dbl_on", 1 }, { "dbl_width", 15 }, { "dbl_detune", 30 },
            { "dly_on", 1 }, { "dly_time", 5 }, { "dly_feedback", 20 }, { "dly_tone", 3000 }, { "dly_mix", 10 }, { "dly_pingpong", 1 },
            { "verb_on", 1 }, { "verb_size", 45 }, { "verb_damp", 70 }, { "verb_predelay", 20 }, { "verb_mix", 15 } } },

        // fast tuning, bright and upfront, stacked doubles, dotted-eighth throws
        { "Melodic Bounce", {
            { "tune_on", 1 }, { "tune_speed", 10 }, { "tune_strength", 100 },
            { "gate_on", 1 }, { "gate_thresh", -50 },
            { "eq_on", 1 }, { "eq_lowcut", 120 }, { "eq_mud", -4 }, { "eq_presence", 4 }, { "eq_air", 4 }, { "eq_tone", 20000 },
            { "comp_on", 1 }, { "comp_thresh", -22 }, { "comp_ratio", 4 }, { "comp_attack", 5 }, { "comp_release", 80 }, { "comp_makeup", 5 },
            { "deess_on", 1 }, { "deess_freq", 7000 }, { "deess_thresh", -32 },
            { "sat_on", 1 }, { "sat_drive", 25 }, { "sat_mix", 30 },
            { "dbl_on", 1 }, { "dbl_width", 35 }, { "dbl_detune", 45 },
            { "dly_on", 1 }, { "dly_time", 3 }, { "dly_feedback", 30 }, { "dly_tone", 6000 }, { "dly_mix", 18 }, { "dly_pingpong", 1 },
            { "verb_on", 1 }, { "verb_size", 50 }, { "verb_damp", 40 }, { "verb_predelay", 15 }, { "verb_mix", 14 } } },

        // hard tune (instant retune), gritty, dark heavy delays
        { "Robot Trap", {
            { "tune_on", 1 }, { "tune_speed", 0 }, { "tune_strength", 100 },
            { "gate_on", 1 }, { "gate_thresh", -48 },
            { "eq_on", 1 }, { "eq_lowcut", 110 }, { "eq_mud", -3 }, { "eq_presence", 3 }, { "eq_air", 2 }, { "eq_tone", 14000 },
            { "comp_on", 1 }, { "comp_thresh", -24 }, { "comp_ratio", 5 }, { "comp_attack", 3 }, { "comp_release", 60 }, { "comp_makeup", 6 },
            { "deess_on", 1 }, { "deess_freq", 6800 }, { "deess_thresh", -30 },
            { "sat_on", 1 }, { "sat_drive", 55 }, { "sat_mix", 60 },
            { "dbl_on", 1 }, { "dbl_width", 25 }, { "dbl_detune", 35 },
            { "dly_on", 1 }, { "dly_time", 5 }, { "dly_feedback", 40 }, { "dly_tone", 2500 }, { "dly_mix", 22 }, { "dly_pingpong", 1 },
            { "verb_on", 1 }, { "verb_size", 60 }, { "verb_damp", 75 }, { "verb_predelay", 10 }, { "verb_mix", 16 } } },

        // lush and airy, wide doubles, long delay, big hall
        { "After Hours", {
            { "tune_on", 1 }, { "tune_speed", 25 }, { "tune_strength", 90 },
            { "gate_on", 1 }, { "gate_thresh", -55 },
            { "eq_on", 1 }, { "eq_lowcut", 100 }, { "eq_mud", -3 }, { "eq_presence", 2 }, { "eq_air", 5 }, { "eq_tone", 20000 },
            { "comp_on", 1 }, { "comp_thresh", -20 }, { "comp_ratio", 3 }, { "comp_attack", 15 }, { "comp_release", 150 }, { "comp_makeup", 4 },
            { "deess_on", 1 }, { "deess_freq", 7500 }, { "deess_thresh", -30 },
            { "sat_on", 1 }, { "sat_drive", 10 }, { "sat_mix", 20 },
            { "dbl_on", 1 }, { "dbl_width", 45 }, { "dbl_detune", 55 },
            { "dly_on", 1 }, { "dly_time", 5 }, { "dly_feedback", 45 }, { "dly_tone", 5000 }, { "dly_mix", 22 }, { "dly_pingpong", 1 },
            { "verb_on", 1 }, { "verb_size", 85 }, { "verb_damp", 35 }, { "verb_predelay", 30 }, { "verb_mix", 30 } } },

        // DJ / phone-call / 2-way radio intro sound
        { "Radio Call", {
            { "tune_on", 0 },
            { "gate_on", 1 }, { "gate_thresh", -50 },
            { "eq_on", 1 }, { "eq_lowcut", 150 },
            { "comp_on", 1 }, { "comp_thresh", -26 }, { "comp_ratio", 6 }, { "comp_attack", 3 }, { "comp_release", 80 }, { "comp_makeup", 6 },
            { "deess_on", 1 },
            { "radio_on", 1 }, { "radio_band", 60 }, { "radio_drive", 45 }, { "radio_noise", 20 }, { "radio_mix", 100 },
            { "dly_on", 1 }, { "dly_time", 2 }, { "dly_feedback", 25 }, { "dly_tone", 3000 }, { "dly_mix", 12 }, { "dly_pingpong", 1 },
            { "verb_on", 1 }, { "verb_size", 30 }, { "verb_damp", 70 }, { "verb_predelay", 5 }, { "verb_mix", 8 } } },
    };
    return list;
}

bool isSongParam (const juce::String& id) { return id == "tune_key" || id == "tune_scale"; }
}

//==============================================================================
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s)
{
    if (! apvts.state.hasProperty ("presetName"))
        setCurrent ("Init", false);
}

juce::File PresetManager::getUserFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Dirteezy Vocal Chain")
               .getChildFile ("Presets");
}

juce::StringArray PresetManager::getFactoryNames() const
{
    juce::StringArray names;
    for (auto& p : factoryPresets()) names.add (p.name);
    return names;
}

juce::StringArray PresetManager::getUserNames() const
{
    juce::StringArray names;
    for (auto& f : getUserFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

void PresetManager::setParam (const juce::String& id, float realValue)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void PresetManager::resetToDefaults()
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (! isSongParam (p->getParameterID()))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->getDefaultValue());
                p->endChangeGesture();
            }
}

void PresetManager::setCurrent (const juce::String& name, bool isUser)
{
    apvts.state.setProperty ("presetName", name, nullptr);
    apvts.state.setProperty ("presetIsUser", isUser, nullptr);
}

juce::String PresetManager::getCurrentName() const { return apvts.state.getProperty ("presetName", "Init").toString(); }
bool PresetManager::isCurrentUser() const          { return (bool) apvts.state.getProperty ("presetIsUser", false); }

void PresetManager::loadFactory (int index)
{
    auto& list = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;

    resetToDefaults();
    for (auto& [id, value] : list[(size_t) index].values)
        setParam (id, value);
    setCurrent (list[(size_t) index].name, false);
}

bool PresetManager::loadUser (const juce::String& name)
{
    auto file = getUserFolder().getChildFile (name + extension);
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr) return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        auto child = tree.getChild (i);
        const auto id = child.getProperty ("id").toString();
        if (id.isEmpty() || isSongParam (id) || ! child.hasProperty ("value")) continue;
        setParam (id, (float) child.getProperty ("value"));
    }
    setCurrent (name, true);
    return true;
}

bool PresetManager::userPresetExists (const juce::String& name) const
{
    return getUserFolder().getChildFile (juce::File::createLegalFileName (name) + extension).existsAsFile();
}

bool PresetManager::saveUser (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;

    auto folder = getUserFolder();
    if (! folder.createDirectory()) return false;

    auto state = apvts.copyState();
    state.setProperty ("presetName", name, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (name + extension))) return false;

    setCurrent (name, true);
    return true;
}

bool PresetManager::deleteUser (const juce::String& name)
{
    auto file = getUserFolder().getChildFile (name + extension);
    if (! file.existsAsFile() || ! file.deleteFile()) return false;
    if (isCurrentUser() && getCurrentName() == name)
        setCurrent ("Init", false);
    return true;
}

void PresetManager::loadNext (int direction)
{
    const auto factory = getFactoryNames();
    const auto user = getUserNames();
    const int total = factory.size() + user.size();
    if (total == 0) return;

    int current = isCurrentUser() ? factory.size() + user.indexOf (getCurrentName())
                                  : factory.indexOf (getCurrentName());
    if (current < 0) current = 0;

    const int next = ((current + direction) % total + total) % total;
    if (next < factory.size()) loadFactory (next);
    else                       loadUser (user[next - factory.size()]);
}

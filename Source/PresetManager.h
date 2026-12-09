#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/** Factory presets live in code; user presets are XML files in
    ~/Documents/Dirteezy Vocal Chain/Presets/  (*.dvcpreset). */
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    static juce::File getUserFolder();
    static constexpr const char* extension = ".dvcpreset";

    juce::StringArray getFactoryNames() const;
    juce::StringArray getUserNames() const;

    void loadFactory (int index);
    bool loadUser (const juce::String& name);
    bool saveUser (const juce::String& name);
    bool deleteUser (const juce::String& name);
    bool userPresetExists (const juce::String& name) const;

    juce::String getCurrentName() const;
    bool isCurrentUser() const;

    /** Step through every preset (factory then user). */
    void loadNext (int direction);

private:
    void setParam (const juce::String& id, float realValue);
    void resetToDefaults();
    void setCurrent (const juce::String& name, bool isUser);

    juce::AudioProcessorValueTreeState& apvts;
};

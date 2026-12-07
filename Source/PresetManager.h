#pragma once

#include <JuceHeader.h>

/** Preset saved on disk: sequential number, name, and XML file. */
struct PresetEntry
{
    int number = 0;
    juce::String name;
    juce::File file;

    /** Label shown in the combo box: "001 - Bass". */
    juce::String getLabel() const
    {
        return juce::String (number).paddedLeft ('0', 3) + "  -  " + name;
    }
};

/** User preset manager: on-disk folder, sequential numbering,
 *  save with name, rename, and deletion. */
class PresetManager
{
public:
    PresetManager();

    const juce::File& getDirectory() const { return dir; }

    /** Re-reads presets present in the folder. */
    void scan();

    int getNumPresets() const { return static_cast<int> (presets.size()); }
    const PresetEntry* getPreset (int index) const;
    int getIndexForNumber (int number) const;

    /** Number to assign to the next save (max + 1). */
    int getNextNumber() const;

    /** Canonical file name for a preset. */
    juce::File fileForNumber (int number, const juce::String& name) const;
    /** Removes characters not valid in a file name. */
    static juce::String makeSafeName (const juce::String& name);

    /** Saves (or overwrites) preset number "number". */
    bool savePreset (int number, const juce::String& name, const juce::XmlElement& state);
    /** Saves a new preset and returns the assigned number (0 on error). */
    int saveNewPreset (const juce::String& name, const juce::XmlElement& state);
    /** Renames the preset while keeping its number. */
    bool renamePreset (int number, const juce::String& newName);
    /** Deletes the preset. */
    bool deletePreset (int number);
    /** Loads the preset state ("STATE" element). */
    std::unique_ptr<juce::XmlElement> loadPreset (int number) const;

private:
    juce::File dir;
    std::vector<PresetEntry> presets;
};
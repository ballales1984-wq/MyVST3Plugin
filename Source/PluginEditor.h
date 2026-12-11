#pragma once

#include "PluginProcessor.h"
#include "PresetManager.h"
#include "SynthLookAndFeel.h"
#include <JuceHeader.h>
#include <unordered_map>

/** Graphical interface: rotary controls, waveform selectors,
 *  LFO target selector, on-screen MIDI keyboard (drawn by the
 *  editor), and computer keyboard input.
 *  Uses SynthLookAndFeel for a modern, professional appearance.
 *  Includes sections for EQ, Delay, and Reverb. */
class MyVST3PluginAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit MyVST3PluginAudioProcessorEditor (MyVST3PluginAudioProcessor&);
    ~MyVST3PluginAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    /** When the window becomes visible, it regains keyboard focus. */
    void visibilityChanged() override;

    // Mouse interaction on the drawn keyboard
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    // Computer keyboard: the QWERTY mapping is read at regular intervals.
    void timerCallback() override;
    /** Releases all notes played via the computer keyboard. */
    void releaseComputerKeys();

    // On-screen keyboard drawn by the editor
    void drawKeyboard (juce::Graphics& g, juce::Rectangle<float> area);
    int noteAtPosition (float x, float y) const;
    void noteOnFromMouse (int note);
    void noteOffFromMouse (int note);
    int mouseNote = -1;
    // Actual MIDI note sent (mouse note + octave shift).
    int mouseNotePlaying = -1;

    MyVST3PluginAudioProcessor& audioProcessor;
    SynthLookAndFeel synthLnf;

    // Section labels
    juce::Label titleLabel;
    juce::Label oscSectionLabel;
    juce::Label envSectionLabel;
    juce::Label filterSectionLabel;
    juce::Label lfoSectionLabel;
    juce::Label eqSectionLabel;
    juce::Label delaySectionLabel;
    juce::Label reverbSectionLabel;
    juce::Label osc1WaveLabel;
    juce::Label osc2WaveLabel;

    // Waveform selectors and LFO destination selector.
    juce::ComboBox osc1Wave, osc2Wave, lfoTarget, lfo2Target;
    juce::Slider osc1Level, osc2Level, osc2Detune, pulseWidth, subOscLevel;
    // Unison: voice count and spread in cents.
    juce::Slider unisonCount, unisonDetune, unisonPan;
    // ADSR envelope.
    juce::Slider attack, decay, sustain, release, portamento;
    // Filter and LFO.
    juce::Slider cutoff, resonance, filterEnv, filterDrive, filterKeyTrack;
    juce::Slider lfoRate, lfoDepth, gain, saturation, lfo2Rate, lfo2Depth;

    // 3-band EQ
    juce::Slider eqLow, eqMid, eqHigh;
    // Delay
    juce::Slider delayTime, delayFeedback, delayMix;
    // Reverb
    juce::Slider reverbSize, reverbDamping, reverbMix, chorusMix, chorusRate, chorusDepth;

    // Attachments connecting controls to processor parameters.
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;

    // Parameter name labels positioned above each knob.
    std::vector<std::unique_ptr<juce::Label>> knobLabels;
    std::unordered_map<juce::Component*, juce::Label*> knobLabelFor;

    /** Creates a rotary slider with a label and connects it to the parameter. */
    void setupSlider (juce::Slider& s, const juce::String& name, const char* paramId);
    /** Populates a combo box and connects it to the parameter. */
    void setupCombo (juce::ComboBox& c, const juce::StringArray& items, const char* paramId);
    /** Creates a styled section label. */
    void setupSectionLabel (juce::Label& label, const juce::String& text, const juce::Colour& colour);

    // --- Preset management ---
    /** Reloads the preset list in the combo box. */
    void refreshPresetBox();
    /** Applies the selected preset. */
    void loadPreset (int number);
    /** Saves the current parameters (new preset or overwrite). */
    void savePreset (bool asNew);
    /** Renames the selected preset. */
    void renamePreset();
    /** Deletes the selected preset. */
    void deletePreset();
    /** Asynchronous dialog to enter a name. */
    void showNameDialog (const juce::String& title,
                         const juce::String& suggested,
                         std::function<void (juce::String)> onDone);

    PresetManager presetManager;
    int currentPresetNumber = 0;
    juce::Label presetLabel;
    juce::ComboBox presetBox;
    juce::TextButton presetSaveButton, presetSaveAsButton, presetRenameButton, presetDeleteButton;

    // Drawn keyboard: rectangle in local coordinates
    juce::Rectangle<float> keyboardRect;

    // Computer keyboard -> MIDI note mapping: two one-octave manuals,
    // with white and black keys arranged like a piano (24 keys).
    static constexpr int numComputerKeys = 24;
    juce::KeyPress keyMap[numComputerKeys];
    int keyOffsets[numComputerKeys] = {};
    bool keyDown[numComputerKeys] = {};

    // Octave shift: '-' lowers it, '+' raises it (including numpad).
    int octaveShift = 0;
    bool octaveDownWasDown = false;
    bool octaveUpWasDown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MyVST3PluginAudioProcessorEditor)
};
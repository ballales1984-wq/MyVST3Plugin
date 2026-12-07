#pragma once

#include <JuceHeader.h>

/** Custom LookAndFeel for the synthesizer:
 *  - Modern rotary knobs with colored arc and glow
 *  - Combo boxes with arrow and subtle border
 *  - Slider text boxes with minimalist styling
 *  - MIDI keyboard with dark theme
 *  - Section colors (oscillators, envelope, filter, LFO) */
class SynthLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SynthLookAndFeel();
    ~SynthLookAndFeel() override = default;

    /** Draws a circular rotary knob with colored arc and glow. */
    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    /** Creates the text box below the knob with minimalist styling. */
    juce::Label* createSliderTextBox (juce::Slider& slider) override;

    /** Draws a combo box with subtle border and arrow. */
    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY,
                       int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    /** Font for combo box text. */
    juce::Font getComboBoxFont (juce::ComboBox& box) override;

    // Color palette accessible for editor painting
    juce::Colour backgroundDark;
    juce::Colour panelDark;
    juce::Colour textPrimary;
    juce::Colour textSecondary;
    juce::Colour accentOrange;   // Oscillators
    juce::Colour accentCyan;     // Filter
    juce::Colour accentGreen;    // Envelope
    juce::Colour accentPurple;   // LFO
    juce::Colour accentWhite;    // Generic

    juce::Font getLabelFont() const { return labelFont; }

private:
    juce::Colour knobBody;
    juce::Colour knobHighlight;
    juce::Colour knobShadow;
    juce::Font knobFont;
    juce::Font comboFont;
    juce::Font labelFont;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthLookAndFeel)
};
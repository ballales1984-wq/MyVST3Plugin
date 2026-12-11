#include "PluginProcessor.h"
#include "PluginEditor.h"

// Builds the GUI and connects each control to its corresponding parameter.
MyVST3PluginAudioProcessorEditor::MyVST3PluginAudioProcessorEditor (MyVST3PluginAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&synthLnf);
    setSize (900, 700);
    setWantsKeyboardFocus (true);

    // Piano-style mapping (2 octaves) as in a DAW: each key is a specific
    // note, with white and black keys in the correct positions.
    struct KeyDef { int key; int semitone; };
    static const KeyDef pianoMap[] = {
        // Lower manual: C4 - B4 (white keys Z X C V B N M, black keys S D G H J)
        { 'z',  0 }, { 's',  1 }, { 'x',  2 }, { 'd',  3 }, { 'c',  4 },
        { 'v',  5 }, { 'g',  6 }, { 'b',  7 }, { 'h',  8 }, { 'n',  9 },
        { 'j', 10 }, { 'm', 11 },
        // Upper manual: C5 - B5 (white keys Q W E R T Y U, black keys 2 3 5 6 7)
        { 'q', 12 }, { '2', 13 }, { 'w', 14 }, { '3', 15 }, { 'e', 16 },
        { 'r', 17 }, { '5', 18 }, { 't', 19 }, { '6', 20 }, { 'y', 21 },
        { '7', 22 }, { 'u', 23 }
    };

    for (int i = 0; i < numComputerKeys; ++i)
    {
        keyMap[i]     = juce::KeyPress (pianoMap[i].key);
        keyOffsets[i] = pianoMap[i].semitone;
    }

    // Main title
    titleLabel.setText ("MyVST3Plugin  -  Dual Oscillator Synthesizer", juce::dontSendNotification);
    titleLabel.setFont (juce::Font ("Segoe UI", 16.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, synthLnf.textPrimary);
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    // Section labels - synth row
    setupSectionLabel (oscSectionLabel,   "OSCILLATORS",     synthLnf.accentOrange);
    setupSectionLabel (envSectionLabel,   "ENVELOPE",        synthLnf.accentGreen);
    setupSectionLabel (filterSectionLabel,"FILTER",          synthLnf.accentCyan);
    setupSectionLabel (lfoSectionLabel,   "LFO  &  OUTPUT",  synthLnf.accentPurple);

    // Section labels - effects row
    setupSectionLabel (eqSectionLabel,     "EQUALIZER",       synthLnf.accentGreen);
    setupSectionLabel (delaySectionLabel,  "DELAY",           synthLnf.accentOrange);
    setupSectionLabel (reverbSectionLabel, "REVERB",          synthLnf.accentPurple);

    // Labels for oscillator combo boxes
    osc1WaveLabel.setText ("Osc 1", juce::dontSendNotification);
    osc1WaveLabel.setFont (synthLnf.getLabelFont());
    osc1WaveLabel.setColour (juce::Label::textColourId, synthLnf.textSecondary);
    osc1WaveLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (osc1WaveLabel);

    osc2WaveLabel.setText ("Osc 2", juce::dontSendNotification);
    osc2WaveLabel.setFont (synthLnf.getLabelFont());
    osc2WaveLabel.setColour (juce::Label::textColourId, synthLnf.textSecondary);
    osc2WaveLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (osc2WaveLabel);

    // --- Preset bar ---
    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (synthLnf.getLabelFont());
    presetLabel.setColour (juce::Label::textColourId, synthLnf.textSecondary);
    presetLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetLabel);

    presetBox.setTextWhenNothingSelected ("no saved presets");
    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] { loadPreset (presetBox.getSelectedId()); };

    auto styleButton = [this] (juce::TextButton& b, const juce::String& text)
    {
        b.setButtonText (text);
        addAndMakeVisible (b);
    };

    styleButton (presetSaveButton,    "Save");
    styleButton (presetSaveAsButton,  "Save As");
    styleButton (presetRenameButton,  "Rename");
    styleButton (presetDeleteButton,  "Delete");

    presetSaveButton.onClick    = [this] { savePreset (false); };
    presetSaveAsButton.onClick  = [this] { savePreset (true); };
    presetRenameButton.onClick  = [this] { renamePreset(); };
    presetDeleteButton.onClick  = [this] { deletePreset(); };

    refreshPresetBox();

    // Combo box items.
    juce::StringArray waves { "Sine", "Square", "Saw", "Triangle", "Pulse", "FM", "Organ" };
    juce::StringArray targets { "Pitch", "Filter", "Amp" };

    setupCombo (osc1Wave, waves, "osc1Wave");
    setupCombo (osc2Wave, waves, "osc2Wave");
    setupCombo (lfoTarget, targets, "lfoTarget");
setupCombo (lfo2Target, targets, "lfo2Target");

    // Oscillator section.
    setupSlider (osc1Level, "OSC 1 LEVEL", "osc1Level");
    setupSlider (osc2Level, "OSC 2 LEVEL", "osc2Level");
    setupSlider (osc2Detune, "DETUNE", "osc2Detune");
    setupSlider (pulseWidth, "PULSE WIDTH", "pulseWidth");
    setupSlider (subOscLevel, "SUB OSC", "subOscLevel");

    // Unison: voice count and spread.
    setupSlider (unisonCount, "UNISON", "unisonCount");
    setupSlider (unisonDetune, "SPREAD", "unisonDetune");
setupSlider (unisonPan, "STEREO", "unisonPan");

    // ADSR envelope section.
    setupSlider (attack, "ATTACK", "attack");
    setupSlider (decay, "DECAY", "decay");
    setupSlider (sustain, "SUSTAIN", "sustain");
    setupSlider (release, "RELEASE", "release");
    setupSlider (portamento, "GLIDE", "portamento");

    // Filter section.
    setupSlider (cutoff, "CUTOFF", "cutoff");
    setupSlider (resonance, "RESONANCE", "resonance");
    setupSlider (filterEnv, "ENV AMOUNT", "filterEnv");
    setupSlider (filterDrive, "DRIVE", "filterDrive");
    setupSlider (filterKeyTrack, "KEY TRACK", "filterKeyTrack");

    // LFO and output section.
    setupSlider (lfoRate, "LFO RATE", "lfoRate");
    setupSlider (lfoDepth, "LFO DEPTH", "lfoDepth");
setupSlider (lfo2Rate, "LFO2 RATE", "lfo2Rate");
setupSlider (lfo2Depth, "LFO2 DEPTH", "lfo2Depth");
    setupSlider (gain, "OUTPUT GAIN", "gain");
    setupSlider (saturation, "SATURATION", "saturation");

    // 3-band EQ
    setupSlider (eqLow, "EQ LOW", "eqLow");
    setupSlider (eqMid, "EQ MID", "eqMid");
    setupSlider (eqHigh, "EQ HIGH", "eqHigh");

    // Delay
    setupSlider (delayTime, "DELAY TIME", "delayTime");
    setupSlider (delayFeedback, "FEEDBACK", "delayFeedback");
    setupSlider (delayMix, "DELAY MIX", "delayMix");

    // Reverb
    setupSlider (reverbSize, "REVERB SIZE", "reverbSize");
    setupSlider (reverbDamping, "DAMPING", "reverbDamping");
    setupSlider (reverbMix, "REVERB MIX", "reverbMix");

    setupSlider (chorusMix, "CHORUS MIX", "chorusMix");
    setupSlider (chorusRate, "CHORUS RATE", "chorusRate");
    setupSlider (chorusDepth, "CHORUS DEPTH", "chorusDepth");

    // Controls have been created: compute bounds once.
    resized();

    startTimerHz (30);
}

MyVST3PluginAudioProcessorEditor::~MyVST3PluginAudioProcessorEditor()
{
    stopTimer();
    releaseComputerKeys();
    setLookAndFeel (nullptr);
}

// When the window appears, the editor regains keyboard focus.
void MyVST3PluginAudioProcessorEditor::visibilityChanged()
{
    if (isVisible())
        grabKeyboardFocus();
}

// Reads the state of PC keys and sends note-on/off events to the synth.
void MyVST3PluginAudioProcessorEditor::timerCallback()
{
    // Without focus (window in background), do not play.
    if (! hasKeyboardFocus (true))
    {
        releaseComputerKeys();
        return;
    }

    // Octave shift: '-' / '+' (main keyboard or numpad).
    const bool octaveDown = juce::KeyPress (static_cast<int> ('-')).isCurrentlyDown()
                         || juce::KeyPress (juce::KeyPress::numberPadSubtract).isCurrentlyDown();
    const bool octaveUp   = juce::KeyPress (static_cast<int> ('+')).isCurrentlyDown()
                         || juce::KeyPress (juce::KeyPress::numberPadAdd).isCurrentlyDown();

    if (octaveDown != octaveDownWasDown || octaveUp != octaveUpWasDown)
    {
        releaseComputerKeys();

        if (octaveDown && ! octaveDownWasDown)
            octaveShift = juce::jmax (-2, octaveShift - 1);
        if (octaveUp && ! octaveUpWasDown)
            octaveShift = juce::jmin (2, octaveShift + 1);

        octaveDownWasDown = octaveDown;
        octaveUpWasDown = octaveUp;

        repaint(); // update the octave indicator
    }

    const int baseNote = 12 * (4 + octaveShift); // C4 = 60

    for (int i = 0; i < numComputerKeys; ++i)
    {
        const bool down = keyMap[i].isCurrentlyDown();

        if (down == keyDown[i])
            continue;

        keyDown[i] = down;
        const int note = baseNote + keyOffsets[i];

        if (down)
            audioProcessor.keyboardState.noteOn (1, note, 0.8f);
        else
            audioProcessor.keyboardState.noteOff (1, note, 0.0f);
    }

    // Refresh the drawn keyboard (30 fps).
    if (keyboardRect.getWidth() > 0.0f)
        repaint (keyboardRect.toNearestInt());
}

// Releases any notes still held down.
void MyVST3PluginAudioProcessorEditor::releaseComputerKeys()
{
    const int baseNote = 12 * (4 + octaveShift);

    for (int i = 0; i < numComputerKeys; ++i)
    {
        if (keyDown[i])
            audioProcessor.keyboardState.noteOff (1, baseNote + keyOffsets[i], 0.0f);

        keyDown[i] = false;
    }
}

// Rotary slider with text box and attachment to the parameter.
namespace
{
/** Unit of measure for the parameters that have a natural one.
 *  Nothing is scaled: only the suffix is appended to the value. */
juce::String unitForParam (const juce::String& id)
{
    if (id == "attack" || id == "decay" || id == "release" || id == "delayTime")
        return "s";

    if (id == "cutoff" || id == "filterEnv" || id == "lfoRate")
        return "Hz";

    if (id == "eqLow" || id == "eqMid" || id == "eqHigh")
        return "dB";

    if (id == "osc2Detune" || id == "unisonDetune")
        return "ct";

    return {};
}
}

void MyVST3PluginAudioProcessorEditor::setupSlider (juce::Slider& s, const juce::String& name, const char* paramId)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 16);
    s.setName (name);
    addAndMakeVisible (s);
    sliderAtts.push_back (std::make_unique<SliderAtt> (audioProcessor.parameters, paramId, s));

    // Section color derived from the parameter, not the displayed name.
    const juce::String id (paramId);
    juce::Colour accent = synthLnf.accentWhite;
    if (id.startsWith ("osc") || id == "unisonCount" || id == "unisonDetune")
        accent = synthLnf.accentOrange;
    else if (id == "cutoff" || id == "resonance" || id == "filterEnv")
        accent = synthLnf.accentCyan;
    else if (id == "attack" || id == "decay" || id == "sustain" || id == "release")
        accent = synthLnf.accentGreen;
    else if (id.startsWith ("eq"))
        accent = synthLnf.accentGreen;
    else if (id == "lfoRate" || id == "lfoDepth" || id == "gain")
        accent = synthLnf.accentPurple;
    else if (id.startsWith ("delay"))
        accent = synthLnf.accentOrange;
    else if (id.startsWith ("reverb"))
        accent = synthLnf.accentPurple;
    s.getProperties().set ("accent", static_cast<int> (accent.getARGB()));

    // Unit of measure in the value box: the value itself is not transformed.
    if (const auto unit = unitForParam (id); unit.isNotEmpty())
    {
        auto* param = dynamic_cast<juce::RangedAudioParameter*> (
            audioProcessor.parameters.getParameter (id));

        if (param != nullptr)
        {
            const auto suffix = " " + unit;

            s.textFromValueFunction = [param, suffix] (double v)
            {
                return param->getText (param->convertTo0to1 ((float) v), 0) + suffix;
            };

            s.valueFromTextFunction = [param, suffix] (const juce::String& text)
            {
                auto t = text.trim();

                if (t.endsWithIgnoreCase (suffix))
                    t = t.dropLastCharacters (suffix.length()).trimEnd();

                return (double) param->convertFrom0to1 (param->getValueForText (t));
            };

            // The attachment formatted the text box before the functions were replaced.
            s.updateText();
        }
    }

    // Parameter name label shown above the knob.
    auto label = std::make_unique<juce::Label>();
    label->setText (name, juce::dontSendNotification);
    label->setFont (juce::Font ("Segoe UI", 10.0f, juce::Font::bold));
    label->setColour (juce::Label::textColourId, synthLnf.textPrimary);
    label->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    label->setJustificationType (juce::Justification::centred);
    label->setEditable (false, false, false);
    addAndMakeVisible (*label);
    knobLabelFor[&s] = label.get();
    knobLabels.push_back (std::move (label));
}

// Combo box with item list and attachment to the parameter.
void MyVST3PluginAudioProcessorEditor::setupCombo (juce::ComboBox& c, const juce::StringArray& items, const char* paramId)
{
    c.addItemList (items, 1);
    addAndMakeVisible (c);
    comboAtts.push_back (std::make_unique<ComboAtt> (audioProcessor.parameters, paramId, c));
}

// Creates a styled section label.
void MyVST3PluginAudioProcessorEditor::setupSectionLabel (juce::Label& label, const juce::String& text, const juce::Colour& colour)
{
    label.setText (text, juce::dontSendNotification);
    label.setFont (juce::Font ("Segoe UI", 10.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, colour);
    label.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label.setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    label.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (label);
}

// =============================================================================
// PAINT - Background gradient, section panels, and drawn keyboard
// =============================================================================
void MyVST3PluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Vertical dark gradient background
    g.setGradientFill (juce::ColourGradient::vertical(
        synthLnf.backgroundDark.brighter (0.05f),
        synthLnf.backgroundDark.darker (0.1f),
        bounds));
    g.fillRect (bounds);

    const float margin = 10.0f;
    const float titleH = 30.0f;
    const float kbH = 90.0f;

    auto area = bounds.reduced (margin);
    const float titleBottom = area.getY() + titleH;
    const float kbTop = area.getBottom() - kbH;

    // Line under the title
    g.setColour (synthLnf.accentWhite.withAlpha (0.1f));
    g.fillRect (static_cast<int>(area.getX()), static_cast<int>(titleBottom) + 2,
                static_cast<int>(area.getWidth()), 1);

    // Two rows of panels: synth (top) and FX (bottom)
    const float gap = 8.0f;
    const float panelAreaTop = titleBottom + 8.0f;
    const float panelAreaH = kbTop - 8.0f - panelAreaTop;
    const float rowH = (panelAreaH - gap) * 0.5f;
    const float colW = (area.getWidth() - gap * 2.0f) / 3.0f;

    auto drawPanel = [&g, this] (juce::Rectangle<float> r, juce::Colour accent) {
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (r.translated (1.5f, 1.5f), 6.0f);
        g.setColour (synthLnf.panelDark);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (accent.withAlpha (0.15f));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (accent.withAlpha (0.6f));
        auto top = r.removeFromTop (2.0f);
        g.fillRoundedRectangle (top.reduced (4.0f, 0.0f), 1.0f);
    };

    // Synth row
    float ry = panelAreaTop;
    drawPanel ({ area.getX(), ry, colW, rowH }, synthLnf.accentOrange);
    drawPanel ({ area.getX() + colW + gap, ry, colW, rowH }, synthLnf.accentGreen);
    drawPanel ({ area.getX() + (colW + gap) * 2.0f, ry, colW, rowH }, synthLnf.accentPurple);

    // FX row
    ry += rowH + gap;
    drawPanel ({ area.getX(), ry, colW, rowH }, synthLnf.accentGreen);
    drawPanel ({ area.getX() + colW + gap, ry, colW, rowH }, synthLnf.accentOrange);
    drawPanel ({ area.getX() + (colW + gap) * 2.0f, ry, colW, rowH }, synthLnf.accentPurple);

    // Octave indicator (top right, above the keyboard)
    {
        const juce::String octText = (octaveShift > 0 ? "OCTAVE +" : "OCTAVE ")
                                  + juce::String (octaveShift);
        g.setFont (juce::Font ("Segoe UI", 12.0f, juce::Font::bold));
        g.setColour (octaveShift == 0 ? synthLnf.textPrimary.withAlpha (0.7f)
                                      : synthLnf.accentOrange);
        const juce::Rectangle<float> octArea (area.getRight() - 140.0f, area.getY() + 2.0f, 140.0f, 22.0f);
        g.drawText (octText, octArea, juce::Justification::centredRight);
    }

    // Keyboard panel
    keyboardRect = { area.getX(), kbTop + 4.0f, area.getWidth(), kbH - 8.0f };
    g.setColour (synthLnf.panelDark.brighter (0.1f));
    g.fillRoundedRectangle (keyboardRect, 4.0f);
    g.setColour (synthLnf.accentWhite.withAlpha (0.06f));
    g.drawRoundedRectangle (keyboardRect.reduced (0.5f), 4.0f, 1.0f);

    // Drawn keyboard
    drawKeyboard (g, keyboardRect);
}

// =============================================================================
// Keyboard drawn by the editor
// =============================================================================
static bool isBlackKey (int midiNote)
{
    const int pc = ((midiNote % 12) + 12) % 12;
    return (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
}

void MyVST3PluginAudioProcessorEditor::drawKeyboard (juce::Graphics& g, juce::Rectangle<float> area)
{
    const int startNote = 21;  // A0
    const int endNote   = 108; // C8 (88 keys)
    const int numWhite  = 52;  // white keys in 88-key keyboard

    const float whiteW = area.getWidth() / static_cast<float>(numWhite);
    const float blackW = whiteW * 0.62f;
    const float blackH = area.getHeight() * 0.62f;

    // White keys
    int whiteIndex = 0;
    for (int note = startNote; note <= endNote; ++note)
    {
        if (isBlackKey (note))
            continue;

        float x = area.getX() + static_cast<float>(whiteIndex) * whiteW;
        juce::Rectangle<float> keyRect (x, area.getY(), whiteW - 1.0f, area.getHeight());

        const bool down = audioProcessor.keyboardState.isNoteOn (1, note);
        if (down)
        {
            g.setColour (synthLnf.accentWhite.withAlpha (0.9f));
            g.fillRoundedRectangle (keyRect, 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xffd8d8e4));
            g.fillRoundedRectangle (keyRect, 2.0f);
        }

        g.setColour (juce::Colour (0xff060610).withAlpha (0.5f));
        g.drawRoundedRectangle (keyRect.reduced (0.5f), 2.0f, 0.8f);

        ++whiteIndex;
    }

    // Black keys
    whiteIndex = 0;
    for (int note = startNote; note <= endNote; ++note)
    {
        if (isBlackKey (note))
        {
            // Position: above the right edge of the preceding white key
            float x = area.getX() + static_cast<float>(whiteIndex) * whiteW - blackW * 0.5f;
            juce::Rectangle<float> keyRect (x, area.getY(), blackW, blackH);

            const bool down = audioProcessor.keyboardState.isNoteOn (1, note);
            g.setColour (down ? synthLnf.accentWhite : juce::Colour (0xff14141f));
            g.fillRoundedRectangle (keyRect, 2.0f);
            g.setColour (juce::Colour (0xff060610).withAlpha (0.8f));
            g.drawRoundedRectangle (keyRect.reduced (0.5f), 2.0f, 0.8f);
        }
        else
        {
            ++whiteIndex;
        }
    }
}

// Determines the MIDI note at the mouse position.
int MyVST3PluginAudioProcessorEditor::noteAtPosition (float x, float y) const
{
    const int startNote = 21;
    const int endNote   = 108;
    const int numWhite  = 52;

    const float whiteW = keyboardRect.getWidth() / static_cast<float>(numWhite);
    const float blackW = whiteW * 0.62f;
    const float blackH = keyboardRect.getHeight() * 0.62f;

    if (! keyboardRect.contains (static_cast<int>(x), static_cast<int>(y)))
        return -1;

    const float localX = x - keyboardRect.getX();
    const float localY = y - keyboardRect.getY();

    // Check black keys first (they are on top)
    int whiteIndex = 0;
    for (int note = startNote; note <= endNote; ++note)
    {
        if (isBlackKey (note))
        {
            float bx = static_cast<float>(whiteIndex) * whiteW - blackW * 0.5f;
            juce::Rectangle<float> kr (bx, 0.0f, blackW, blackH);
            if (kr.contains (localX, localY))
                return note;
        }
        else
        {
            ++whiteIndex;
        }
    }

    // Then white keys
    whiteIndex = 0;
    for (int note = startNote; note <= endNote; ++note)
    {
        if (isBlackKey (note))
            continue;
        float bx = static_cast<float>(whiteIndex) * whiteW;
        juce::Rectangle<float> kr (bx, 0.0f, whiteW, keyboardRect.getHeight());
        if (kr.contains (localX, localY))
            return note;
        ++whiteIndex;
    }

    return -1;
}

void MyVST3PluginAudioProcessorEditor::noteOnFromMouse (int note)
{
    if (note <= 0)
    {
        mouseNotePlaying = -1;
        return;
    }

    // The mouse also respects the octave shift.
    const int played = juce::jlimit (0, 127, note + 12 * octaveShift);
    mouseNotePlaying = played;

    if (! audioProcessor.keyboardState.isNoteOn (1, played))
        audioProcessor.keyboardState.noteOn (1, played, 0.8f);
}

void MyVST3PluginAudioProcessorEditor::noteOffFromMouse (int)
{
    // Release the actually sent note, not the one currently computed.
    if (mouseNotePlaying > 0)
    {
        if (audioProcessor.keyboardState.isNoteOn (1, mouseNotePlaying))
            audioProcessor.keyboardState.noteOff (1, mouseNotePlaying, 0.0f);

        mouseNotePlaying = -1;
    }
}

void MyVST3PluginAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    mouseNote = noteAtPosition (e.position.x, e.position.y);
    noteOnFromMouse (mouseNote);
    repaint();
}

void MyVST3PluginAudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    const int note = noteAtPosition (e.position.x, e.position.y);
    if (note != mouseNote)
    {
        noteOffFromMouse (mouseNote);
        mouseNote = note;
        noteOnFromMouse (mouseNote);
        repaint();
    }
}

void MyVST3PluginAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    noteOffFromMouse (mouseNote);
    mouseNote = -1;
    repaint();
}

// =============================================================================
// RESIZED - Layout with sections and headers
// =============================================================================
void MyVST3PluginAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().toFloat().reduced (10.0f);
    const float titleH = 30.0f;
    const float presetH = 30.0f;
    const float kbH = 90.0f;
    const float gap = 8.0f;

    const float titleBottom = area.getY() + titleH;
    const float presetTop = titleBottom + 4.0f;
    const float kbTop = area.getBottom() - kbH;
    const float panelAreaTop = presetTop + presetH + 8.0f;
    const float panelAreaH = kbTop - 8.0f - panelAreaTop;
    const float rowH = (panelAreaH - gap) * 0.5f;
    const float colW = (area.getWidth() - gap * 2.0f) / 3.0f;

    // Title
    titleLabel.setBounds (area.getX(), area.getY(), area.getWidth(), titleH);

    // Preset bar: label, list, and buttons
    {
        auto bar = juce::Rectangle<float> (area.getX(), presetTop, area.getWidth(), presetH);
        const float btnW = 76.0f;

        presetDeleteButton.setBounds (bar.removeFromRight (btnW).reduced (2.0f).toNearestInt());
        presetRenameButton.setBounds (bar.removeFromRight (btnW).reduced (2.0f).toNearestInt());
        presetSaveAsButton.setBounds (bar.removeFromRight (btnW).reduced (2.0f).toNearestInt());
        presetSaveButton.setBounds   (bar.removeFromRight (btnW).reduced (2.0f).toNearestInt());
        presetLabel.setBounds        (bar.removeFromLeft (64.0f).reduced (2.0f).toNearestInt());
        presetBox.setBounds          (bar.reduced (2.0f).toNearestInt());
    }

    auto placeRow = [this] (juce::Rectangle<float> r, std::initializer_list<juce::Component*> comps) {
        const int n = static_cast<int>(comps.size());
        const float w = r.getWidth() / static_cast<float>(n);
        for (auto* c : comps)
        {
            auto cell = r.removeFromLeft (w).reduced (4.0f);

            // Parameter name above the knob.
            if (auto it = knobLabelFor.find (c); it != knobLabelFor.end())
                it->second->setBounds (cell.removeFromTop (16.0f).toNearestInt());

            c->setBounds (cell.toNearestInt());
        }
    };

    // --- Row 1: Synth ---
    float ry = panelAreaTop;

    // Column 1: Oscillators
    {
        auto col = juce::Rectangle<float> (area.getX(), ry, colW, rowH);
        auto header = col.removeFromTop (22.0f);
        oscSectionLabel.setBounds (header.reduced (4.0f, 0.0f).toNearestInt());

        auto comboRow = col.removeFromTop (24.0f);
        // Left half: "Osc 1" label + waveform combo
        auto osc1 = comboRow.removeFromLeft (comboRow.getWidth() * 0.5f);
        osc1WaveLabel.setBounds (osc1.removeFromLeft (34.0f).reduced (2.0f).toNearestInt());
        osc1Wave.setBounds (osc1.reduced (2.0f).toNearestInt());
        // Right half: "Osc 2" label + waveform combo
        osc2WaveLabel.setBounds (comboRow.removeFromLeft (34.0f).reduced (2.0f).toNearestInt());
        osc2Wave.setBounds (comboRow.reduced (2.0f).toNearestInt());

        auto oscKnobRow = col.removeFromTop (col.getHeight() * 0.5f);
        placeRow (oscKnobRow, { &osc1Level, &osc2Level, &osc2Detune, &pulseWidth, &subOscLevel });

        // Second row: unison and spread.
        placeRow (col, { &unisonCount, &unisonDetune, &unisonPan });
    }

    // Column 2: Envelope + Filter
    {
        auto col = juce::Rectangle<float> (area.getX() + colW + gap, ry, colW, rowH);

        auto envHeader = col.removeFromTop (22.0f);
        envSectionLabel.setBounds (envHeader.reduced (4.0f, 0.0f).toNearestInt());

        auto envRow = col.removeFromTop (col.getHeight() * 0.5f);
        placeRow (envRow, { &attack, &decay, &sustain, &release, &portamento });

        auto filterHeader = col.removeFromTop (22.0f);
        filterSectionLabel.setBounds (filterHeader.reduced (4.0f, 0.0f).toNearestInt());

        placeRow (col, { &cutoff, &resonance, &filterEnv, &filterDrive, &filterKeyTrack });
    }

    // Column 3: LFO + Output
    {
        auto col = juce::Rectangle<float> (area.getX() + (colW + gap) * 2.0f, ry, colW, rowH);

        auto lfoHeader = col.removeFromTop (22.0f);
        lfoSectionLabel.setBounds (lfoHeader.reduced (4.0f, 0.0f).toNearestInt());

auto comboRow = col.removeFromTop (24.0f);
{
    auto left = comboRow.removeFromLeft (comboRow.getWidth() * 0.5f);
    lfoTarget.setBounds (left.reduced (4.0f).toNearestInt());
    lfo2Target.setBounds (comboRow.reduced (4.0f).toNearestInt());
}

auto lfoRow = col.removeFromTop (col.getHeight() * 0.5f);
placeRow (lfoRow, { &lfoRate, &lfoDepth, &lfo2Rate, &lfo2Depth });

        placeRow (col, { &gain, &saturation });
    }

    // --- Row 2: Effects ---
    ry += rowH + gap;

    // EQ
    {
        auto col = juce::Rectangle<float> (area.getX(), ry, colW, rowH);
        auto header = col.removeFromTop (22.0f);
        eqSectionLabel.setBounds (header.reduced (4.0f, 0.0f).toNearestInt());
        placeRow (col, { &eqLow, &eqMid, &eqHigh });
    }

    // Delay
    {
        auto col = juce::Rectangle<float> (area.getX() + colW + gap, ry, colW, rowH);
        auto header = col.removeFromTop (22.0f);
        delaySectionLabel.setBounds (header.reduced (4.0f, 0.0f).toNearestInt());
        placeRow (col, { &delayTime, &delayFeedback, &delayMix });
    }

    // Reverb
    {
        auto col = juce::Rectangle<float> (area.getX() + (colW + gap) * 2.0f, ry, colW, rowH);
        auto header = col.removeFromTop (22.0f);
        reverbSectionLabel.setBounds (header.reduced (4.0f, 0.0f).toNearestInt());
        auto reverbRow = col.removeFromTop (col.getHeight() * 0.5f);
placeRow (reverbRow, { &reverbSize, &reverbDamping, &reverbMix });
placeRow (col, { &chorusMix, &chorusRate, &chorusDepth });
    }

    // The keyboard is drawn in paint(); update the rectangle.
    keyboardRect = { area.getX(), kbTop + 4.0f, area.getWidth(), kbH - 8.0f };
}

// =============================================================================
// PRESET - save, load, rename, and delete
// =============================================================================
void MyVST3PluginAudioProcessorEditor::showNameDialog (const juce::String& title,
                                                       const juce::String& suggested,
                                                       std::function<void (juce::String)> onDone)
{
    // Asynchronous dialog: modal loops are disabled in plugins.
    auto* dialog = new juce::AlertWindow (title,
                                          "Enter the preset name:",
                                          juce::AlertWindow::QuestionIcon,
                                          this);

    dialog->addTextEditor ("name", suggested, "Name:");
    dialog->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    struct NameCallback : juce::ModalComponentManager::Callback
    {
        NameCallback (juce::AlertWindow* w, std::function<void (juce::String)> f)
            : window (w), fn (std::move (f)) {}

        void modalStateFinished (int result) override
        {
            juce::String name;

            if (result == 1 && window != nullptr)
                name = window->getTextEditorContents ("name").trim();

            if (fn)
                fn (name);
        }

        juce::AlertWindow* window;
        std::function<void (juce::String)> fn;
    };

    dialog->enterModalState (true, new NameCallback (dialog, onDone), true);
}

void MyVST3PluginAudioProcessorEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);

    for (int i = 0; i < presetManager.getNumPresets(); ++i)
    {
        const auto* preset = presetManager.getPreset (i);
        presetBox.addItem (preset->getLabel(), preset->number);
    }

    if (presetManager.getIndexForNumber (currentPresetNumber) >= 0)
    {
        presetBox.setSelectedId (currentPresetNumber, juce::dontSendNotification);
    }
    else
    {
        currentPresetNumber = 0;
        presetBox.setTextWhenNothingSelected ("no saved presets");
    }
}

void MyVST3PluginAudioProcessorEditor::loadPreset (int number)
{
    if (number <= 0)
        return;

    auto state = presetManager.loadPreset (number);

    if (state == nullptr)
        return;

    auto tree = juce::ValueTree::fromXml (*state);

    if (! tree.isValid())
        return;

    // Presets are saved as <PRESET><STATE><PARAMETERS>: replaceState
    // wants the PARAMETERS node (PARAM children have the id attribute).
    // With an extra level no parameter gets updated.
    if (tree.hasType ("STATE"))
        if (auto params = tree.getChildWithName ("PARAMETERS"); params.isValid())
            tree = params;

    if (! tree.hasType ("PARAMETERS"))
        return;

    audioProcessor.parameters.replaceState (tree);
    currentPresetNumber = number;
    presetBox.setSelectedId (number, juce::dontSendNotification);
}

void MyVST3PluginAudioProcessorEditor::savePreset (bool asNew)
{
    auto stateXml = audioProcessor.parameters.copyState().createXml();

    if (stateXml == nullptr)
        return;

    const int currentIndex = presetManager.getIndexForNumber (currentPresetNumber);

    // Overwrite the selected preset while keeping its number and name.
    if (! asNew && currentIndex >= 0)
    {
        const auto* preset = presetManager.getPreset (currentIndex);
        const int number = preset->number;
        const juce::String name = preset->name;

        if (presetManager.savePreset (number, name, *stateXml))
        {
            currentPresetNumber = number;
            refreshPresetBox();
        }
        else
        {
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                    "Preset",
                                                    "Save failed.",
                                                    "OK",
                                                    this);
        }

        return;
    }

    // New preset: the number is assigned automatically.
    const int nextNumber = presetManager.getNextNumber();

    // shared_ptr: the callback must remain copyable (std::function).
    auto stateToSave = std::make_shared<std::unique_ptr<juce::XmlElement>> (std::move (stateXml));

    showNameDialog ("Save preset",
                    "Preset " + juce::String (nextNumber),
                    [this, stateToSave, nextNumber] (juce::String name)
                    {
                        if (name.isEmpty())
                            return;

                        if (presetManager.savePreset (nextNumber, name, **stateToSave))
                        {
                            currentPresetNumber = nextNumber;
                            refreshPresetBox();
                        }
                        else
                        {
                            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                    "Preset",
                                                                    "Save failed.",
                                                                    "OK",
                                                                    this);
                        }
                    });
}

void MyVST3PluginAudioProcessorEditor::renamePreset()
{
    const int currentIndex = presetManager.getIndexForNumber (currentPresetNumber);

    if (currentIndex < 0)
        return;

    const auto* preset = presetManager.getPreset (currentIndex);
    const int number = preset->number;
    const juce::String currentName = preset->name;

    showNameDialog ("Rename preset",
                    currentName,
                    [this, number, currentName] (juce::String newName)
                    {
                        if (newName.isEmpty() || newName == currentName)
                            return;

                        if (presetManager.renamePreset (number, newName))
                            refreshPresetBox();
                    });
}

void MyVST3PluginAudioProcessorEditor::deletePreset()
{
    const int currentIndex = presetManager.getIndexForNumber (currentPresetNumber);

    if (currentIndex < 0)
        return;

    const auto* preset = presetManager.getPreset (currentIndex);
    const int number = preset->number;
    const juce::String name = preset->name;

    struct DeleteCallback : juce::ModalComponentManager::Callback
    {
        DeleteCallback (MyVST3PluginAudioProcessorEditor& e, int n)
            : editor (e), presetNumber (n) {}

        void modalStateFinished (int result) override
        {
            if (result != 1)
                return;

            editor.presetManager.deletePreset (presetNumber);
            editor.currentPresetNumber = 0;
            editor.refreshPresetBox();
        }

        MyVST3PluginAudioProcessorEditor& editor;
        int presetNumber;
    };

    juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon,
                                       "Delete preset",
                                       "Delete preset \"" + name + "\"?",
                                       "Delete",
                                       "Cancel",
                                       this,
                                       new DeleteCallback (*this, number));
}
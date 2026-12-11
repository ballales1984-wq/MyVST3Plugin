#pragma once

#include <JuceHeader.h>

/**
 * Plugin audio processor: owns the synthesizer, the ValueTreeState
 * of parameters exposed to the host, and the MIDI keyboard state used by the editor.
 * Includes an effects chain: 3-band EQ, stereo Delay, Reverb.
 */
class MyVST3PluginAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    MyVST3PluginAudioProcessor();
    ~MyVST3PluginAudioProcessor() override;

    //==============================================================================
    /** Called by the host before playback: forwards sample rate and
     *  block size to the synth and individual voices. */
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    /** The plugin only accepts mono or stereo output layouts. */
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    /** Render callback: processes the audio buffer with MIDI messages. */
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    /** Virtual reverb tail: leaves room for ADSR release. */
    double getTailLengthSeconds() const override;

    //==============================================================================
    // Programs not used: the plugin exposes a single preset.
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    /** Save/load parameter values into the host preset. */
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    /** Parameter state (also used by the editor for bindings). */
    juce::AudioProcessorValueTreeState parameters;
    /** Virtual MIDI keyboard shared with the editor. */
    juce::MidiKeyboardState keyboardState;

private:
    /** Defines id, name, range, and default value for each parameter. */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::Synthesiser synth;

    // --- Effects chain ---
    void prepareEffects (double sampleRate, int samplesPerBlock);
    void processEffects (juce::AudioBuffer<float>& buffer);

    /** 3-band EQ: low shelf, mid peak, high shelf. */
    struct EqBand
    {
        juce::dsp::IIR::Filter<float> filter;
        // Guard: recalculates coefficients only if gain or sample rate changes.
        float appliedGainDb = 1.0e9f;
        double appliedFs = 0.0;

        void prepare (double sampleRate);
        void setLowShelf  (double sampleRate, float freq, float gainDb);
        void setPeak      (double sampleRate, float freq, float gainDb, float q);
        void setHighShelf (double sampleRate, float freq, float gainDb);
    };

    EqBand eqLow, eqMid, eqHigh;

    // Smoothing of FX parameters (anti-zipper): one-pole per block for EQ/Reverb,
    // SmoothedValue per-sample for delay mix/feedback.
    float eqLowSmoothDb = 0.0f, eqMidSmoothDb = 0.0f, eqHighSmoothDb = 0.0f;
    float reverbMixSmooth = 0.0f, reverbSizeSmooth = 0.5f, reverbDampSmooth = 0.5f;
    float delayTimeSmooth = 0.0f;
    juce::SmoothedValue<float> delayMixSmooth, delayFeedbackSmooth;

    /** Stereo delay with feedback and cross-feedback for width. */
    juce::dsp::DelayLine<float> delayL, delayR;
    float delayFeedback = 0.3f;
    float delayMix = 0.0f;
    float delayTimeSamples = 0.0f;
    int maxDelaySamples = 96000; // ~2s at 48kHz

    /** Schroeder reverb (JUCE Reverb). */
    juce::Reverb reverb;
    float reverbMix = 0.0f;

    /** Chorus: modulated delay. */
    juce::dsp::DelayLine<float> chorusL, chorusR;
    float chorusPhase = 0.0f;

    double currentSampleRate = 44100.0;

    // Gain compensation based on number of active voices.
    juce::SmoothedValue<float> polyGain;

    // --- Output limiter: peak control without latency (no lookahead) ---
    /** Reduces gain when peak exceeds threshold; attack 0.5 ms, release 80 ms. */
    void processLimiter (juce::AudioBuffer<float>& buffer);
    float limiterEnvelope = 0.0f;
    float limiterGain = 1.0f;
    float limiterAttackCoeff = 0.0f;
    float limiterReleaseCoeff = 0.0f;
    /** Peak threshold (~ -0.45 dBFS): leaves a small anti-clipping margin. */
    static constexpr float limiterThreshold = 0.95f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MyVST3PluginAudioProcessor)
};
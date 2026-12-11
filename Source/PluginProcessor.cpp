#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SynthVoice.h"

//==============================================================================
// Constructor: stereo outputs and 16 polyphonic synthesis voices.
MyVST3PluginAudioProcessor::MyVST3PluginAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, juce::Identifier ("PARAMETERS"), createParameterLayout())
{
    for (int i = 0; i < 16; ++i)
        synth.addVoice (new SynthVoice (parameters));
    synth.addSound (new SynthSound());
}

MyVST3PluginAudioProcessor::~MyVST3PluginAudioProcessor() = default;

// Definition of parameters exposed to the host.
juce::AudioProcessorValueTreeState::ParameterLayout MyVST3PluginAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    using APF = juce::AudioParameterFloat;
    using APC = juce::AudioParameterChoice;
    auto id = [] (const char* s) { return juce::ParameterID (s, 1); };

    // Waveforms available for both oscillators.
    juce::StringArray waves { "Sine", "Square", "Saw", "Triangle", "Pulse", "FM", "Organ" };
    // Destinations modulatable by the LFO.
    juce::StringArray lfoTargets { "Pitch", "Filter", "Amp" };

    // --- Oscillators ---
    p.push_back (std::make_unique<APC> (id ("osc1Wave"), "Osc1 Wave", waves, 0));
    p.push_back (std::make_unique<APC> (id ("osc2Wave"), "Osc2 Wave", waves, 2));
    p.push_back (std::make_unique<APF> (id ("osc1Level"), "Osc1 Level", juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    p.push_back (std::make_unique<APF> (id ("subOscLevel"), "Sub Osc Level", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("osc2Level"), "Osc2 Level", juce::NormalisableRange<float> (0.0f, 1.0f), 0.6f));
    p.push_back (std::make_unique<APF> (id ("osc2Detune"), "Osc2 Detune (cents)", juce::NormalisableRange<float> (-50.0f, 50.0f), 5.0f));
    p.push_back (std::make_unique<APF> (id ("pulseWidth"), "Pulse Width", juce::NormalisableRange<float> (0.05f, 0.95f), 0.25f));

    // --- Unison ---
    p.push_back (std::make_unique<juce::AudioParameterInt> (id ("unisonCount"), "Unison Voices", 1, 8, 2));
    p.push_back (std::make_unique<APF> (id ("unisonDetune"), "Unison Detune (cents)", juce::NormalisableRange<float> (0.0f, 50.0f), 7.0f));
p.push_back (std::make_unique<APF> (id ("unisonPan"), "Unison Stereo Width", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f));

    // --- ADSR envelope (times in seconds, sustain in linear fraction) ---
    p.push_back (std::make_unique<APF> (id ("attack"), "Attack", juce::NormalisableRange<float> (0.001f, 2.0f, 0.0f, 0.35f), 0.01f));
    p.push_back (std::make_unique<APF> (id ("decay"), "Decay", juce::NormalisableRange<float> (0.001f, 2.0f, 0.0f, 0.35f), 0.2f));
    p.push_back (std::make_unique<APF> (id ("sustain"), "Sustain", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f));
    p.push_back (std::make_unique<APF> (id ("release"), "Release", juce::NormalisableRange<float> (0.001f, 4.0f, 0.0f, 0.35f), 0.3f));
    p.push_back (std::make_unique<APF> (id ("portamento"), "Portamento", juce::NormalisableRange<float> (0.0f, 2.0f, 0.0f, 0.35f), 0.0f));

    // --- Lowpass filter: cutoff in Hz, resonance, and envelope amount ---
    p.push_back (std::make_unique<APF> (id ("cutoff"), "Filter Cutoff", juce::NormalisableRange<float> (20.0f, 18000.0f, 0.0f, 0.3f), 8000.0f));
    p.push_back (std::make_unique<APF> (id ("resonance"), "Filter Resonance", juce::NormalisableRange<float> (0.0f, 1.0f), 0.2f));
    p.push_back (std::make_unique<APF> (id ("filterEnv"), "Filter Env Amount", juce::NormalisableRange<float> (0.0f, 8000.0f, 0.0f, 0.35f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("filterDrive"), "Filter Drive", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("filterKeyTrack"), "Filter Key Track", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    // --- LFO ---
    p.push_back (std::make_unique<APF> (id ("lfoRate"), "LFO Rate", juce::NormalisableRange<float> (0.1f, 20.0f, 0.0f, 0.35f), 2.0f));
    p.push_back (std::make_unique<APF> (id ("lfoDepth"), "LFO Depth", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APC> (id ("lfoTarget"), "LFO Target", lfoTargets, 1));
p.push_back (std::make_unique<APF> (id ("lfo2Rate"), "LFO2 Rate", juce::NormalisableRange<float> (0.1f, 20.0f, 0.0f, 0.35f), 5.0f));
p.push_back (std::make_unique<APF> (id ("lfo2Depth"), "LFO2 Depth", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
p.push_back (std::make_unique<APC> (id ("lfo2Target"), "LFO2 Target", lfoTargets, 1));

    // --- Output ---
    p.push_back (std::make_unique<APF> (id ("gain"), "Master Gain", juce::NormalisableRange<float> (0.0f, 1.0f), 0.7f));
    p.push_back (std::make_unique<APF> (id ("saturation"), "Saturation", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    // --- 3-band EQ (dB, -12..+12) ---
    p.push_back (std::make_unique<APF> (id ("eqLow"), "EQ Low", juce::NormalisableRange<float> (-12.0f, 12.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("eqMid"), "EQ Mid", juce::NormalisableRange<float> (-12.0f, 12.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("eqHigh"), "EQ High", juce::NormalisableRange<float> (-12.0f, 12.0f), 0.0f));

    // --- Stereo delay ---
    p.push_back (std::make_unique<APF> (id ("delayTime"), "Delay Time (s)", juce::NormalisableRange<float> (0.01f, 1.0f, 0.0f, 0.35f), 0.25f));
    p.push_back (std::make_unique<APF> (id ("delayFeedback"), "Delay Feedback", juce::NormalisableRange<float> (0.0f, 0.9f), 0.3f));
    p.push_back (std::make_unique<APF> (id ("delayMix"), "Delay Mix", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    // --- Reverb ---
    p.push_back (std::make_unique<APF> (id ("reverbSize"), "Reverb Size", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<APF> (id ("reverbDamping"), "Reverb Damping", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<APF> (id ("reverbMix"), "Reverb Mix", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("chorusMix"), "Chorus Mix", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<APF> (id ("chorusRate"), "Chorus Rate", juce::NormalisableRange<float> (0.1f, 8.0f), 1.0f));
    p.push_back (std::make_unique<APF> (id ("chorusDepth"), "Chorus Depth", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));

    return { p.begin(), p.end() };
}

//==============================================================================
void MyVST3PluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    polyGain.reset (sampleRate, 0.02f);
    polyGain.setTargetValue (1.0f);

    // Limiter: attack 0.5 ms, release 80 ms.
    limiterAttackCoeff  = static_cast<float> (std::exp (-1.0 / (0.0005 * sampleRate)));
    limiterReleaseCoeff = static_cast<float> (std::exp (-1.0 / (0.0800 * sampleRate)));
    limiterEnvelope = 0.0f;
    limiterGain = 1.0f;
    synth.setCurrentPlaybackSampleRate (sampleRate);
    // Each voice receives the sample rate and output channel count.
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            v->prepareToPlay (sampleRate, samplesPerBlock, getTotalNumOutputChannels());

    prepareEffects (sampleRate, samplesPerBlock);
}

void MyVST3PluginAudioProcessor::releaseResources()
{
    reverb.reset();
}

// Bus support: mono or stereo only.
bool MyVST3PluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

// =============================================================================
// 3-band EQ - implementation
// =============================================================================
void MyVST3PluginAudioProcessor::EqBand::prepare (double sampleRate)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.numChannels = 2;
    spec.maximumBlockSize = 512;

    filter.prepare (spec);
    filter.reset();
    filter.coefficients = new juce::dsp::IIR::Coefficients<float> (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    appliedGainDb = 1.0e9f;
    appliedFs = 0.0;
}

void MyVST3PluginAudioProcessor::EqBand::setLowShelf (double sampleRate, float freq, float gainDb)
{
    if (gainDb == appliedGainDb && sampleRate == appliedFs)
        return;
    appliedGainDb = gainDb;
    appliedFs = sampleRate;

    const double Q = 0.707;
    const double A = std::pow (10.0, gainDb * 0.05);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * freq / sampleRate;
    const double alpha = std::sin (w0) / (2.0 * Q);
    const double cosW0 = std::cos (w0);
    const double sqrtA = std::sqrt (A);

    const double b0 = A * ((A + 1) - (A - 1) * cosW0 + 2 * sqrtA * alpha);
    const double b1 = 2 * A * ((A - 1) - (A + 1) * cosW0);
    const double b2 = A * ((A + 1) - (A - 1) * cosW0 - 2 * sqrtA * alpha);
    const double a0 = (A + 1) + (A - 1) * cosW0 + 2 * sqrtA * alpha;
    const double a1 = -2 * ((A - 1) + (A + 1) * cosW0);
    const double a2 = (A + 1) + (A - 1) * cosW0 - 2 * sqrtA * alpha;

    if (filter.coefficients != nullptr)
        *filter.coefficients = juce::dsp::IIR::Coefficients<float> (
            static_cast<float> (b0), static_cast<float> (b1), static_cast<float> (b2),
            static_cast<float> (a0), static_cast<float> (a1), static_cast<float> (a2));
}

void MyVST3PluginAudioProcessor::EqBand::setPeak (double sampleRate, float freq, float gainDb, float q)
{
    if (gainDb == appliedGainDb && sampleRate == appliedFs)
        return;
    appliedGainDb = gainDb;
    appliedFs = sampleRate;

    const double A = std::pow (10.0, gainDb * 0.05);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * freq / sampleRate;
    const double alpha = std::sin (w0) / (2.0 * q);
    const double cosW0 = std::cos (w0);

    const double b0 = 1 + alpha * A;
    const double b1 = -2 * cosW0;
    const double b2 = 1 - alpha * A;
    const double a0 = 1 + alpha / A;
    const double a1 = -2 * cosW0;
    const double a2 = 1 - alpha / A;

    if (filter.coefficients != nullptr)
        *filter.coefficients = juce::dsp::IIR::Coefficients<float> (
            static_cast<float> (b0), static_cast<float> (b1), static_cast<float> (b2),
            static_cast<float> (a0), static_cast<float> (a1), static_cast<float> (a2));
}

void MyVST3PluginAudioProcessor::EqBand::setHighShelf (double sampleRate, float freq, float gainDb)
{
    if (gainDb == appliedGainDb && sampleRate == appliedFs)
        return;
    appliedGainDb = gainDb;
    appliedFs = sampleRate;

    const double Q = 0.707;
    const double A = std::pow (10.0, gainDb * 0.05);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * freq / sampleRate;
    const double alpha = std::sin (w0) / (2.0 * Q);
    const double cosW0 = std::cos (w0);
    const double sqrtA = std::sqrt (A);

    const double b0 = A * ((A + 1) + (A - 1) * cosW0 + 2 * sqrtA * alpha);
    const double b1 = -2 * A * ((A - 1) + (A + 1) * cosW0);
    const double b2 = A * ((A + 1) + (A - 1) * cosW0 - 2 * sqrtA * alpha);
    const double a0 = (A + 1) - (A - 1) * cosW0 + 2 * sqrtA * alpha;
    const double a1 = 2 * ((A - 1) - (A + 1) * cosW0);
    const double a2 = (A + 1) - (A - 1) * cosW0 - 2 * sqrtA * alpha;

    if (filter.coefficients != nullptr)
        *filter.coefficients = juce::dsp::IIR::Coefficients<float> (
            static_cast<float> (b0), static_cast<float> (b1), static_cast<float> (b2),
            static_cast<float> (a0), static_cast<float> (a1), static_cast<float> (a2));
}

// =============================================================================
// Effects preparation
// =============================================================================
void MyVST3PluginAudioProcessor::prepareEffects (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.numChannels = 2;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);

    // EQ
    eqLow.prepare  (sampleRate);
    eqMid.prepare  (sampleRate);
    eqHigh.prepare (sampleRate);

    // Delay
    maxDelaySamples = static_cast<int>(sampleRate * 1.0); // 1s max
    delayL.setMaximumDelayInSamples (maxDelaySamples);
    delayR.setMaximumDelayInSamples (maxDelaySamples);
    delayL.prepare (spec);
    delayR.prepare (spec);

    // Chorus
    chorusL.setMaximumDelayInSamples (static_cast<int> (sampleRate * 0.05));
    chorusR.setMaximumDelayInSamples (static_cast<int> (sampleRate * 0.05));
    chorusL.prepare (spec);
    chorusR.prepare (spec);

    // Reverb
    reverb.setSampleRate (sampleRate);
    reverb.setParameters (juce::Reverb::Parameters());

    // Smoothing FX (anti-zipper)
    delayMixSmooth.reset (sampleRate, 0.02f);
    delayFeedbackSmooth.reset (sampleRate, 0.02f);
    delayMixSmooth.setCurrentAndTargetValue (0.0f);
    delayFeedbackSmooth.setCurrentAndTargetValue (0.0f);
    eqLowSmoothDb = eqMidSmoothDb = eqHighSmoothDb = 0.0f;
    reverbMixSmooth = 0.0f;
    reverbSizeSmooth = 0.5f;
    reverbDampSmooth = 0.5f;
    delayTimeSmooth = 0.0f;
}

// =============================================================================
// Effects processing
// =============================================================================
void MyVST3PluginAudioProcessor::processEffects (juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // Read parameters
    auto getParam = [this] (const char* id) { return parameters.getRawParameterValue (id)->load(); };

    // --- 3-band EQ (block-smoothed gains, anti-zipper) ---
    constexpr float kEqSmooth = 0.15f;
    eqLowSmoothDb  += (getParam ("eqLow")  - eqLowSmoothDb)  * kEqSmooth;
    eqMidSmoothDb  += (getParam ("eqMid")  - eqMidSmoothDb)  * kEqSmooth;
    eqHighSmoothDb += (getParam ("eqHigh") - eqHighSmoothDb) * kEqSmooth;

    // Coefficients are recomputed (with allocation) only if the smoothed gain
    // changes: no allocation at steady state.
    eqLow.setLowShelf  (currentSampleRate, 200.0f,  eqLowSmoothDb);
    eqMid.setPeak      (currentSampleRate, 1000.0f, eqMidSmoothDb, 1.0f);
    eqHigh.setHighShelf(currentSampleRate, 4000.0f, eqHighSmoothDb);

    // Apply EQ (always, even at 0 gain for phase linearity)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        eqLow.filter.process  (context);
        eqMid.filter.process  (context);
        eqHigh.filter.process (context);
    }

    // --- Stereo delay (delay-time per block, mix/feedback per sample) ---
    const float targetDelayTime = getParam ("delayTime"); // seconds
    delayTimeSmooth += (targetDelayTime - delayTimeSmooth) * 0.1f;
    delayTimeSamples = delayTimeSmooth * static_cast<float> (currentSampleRate);
    delayFeedback = getParam ("delayFeedback");
    delayMix = getParam ("delayMix");
    delayMixSmooth.setTargetValue (delayMix);
    delayFeedbackSmooth.setTargetValue (delayFeedback);

    if (delayMixSmooth.getCurrentValue() > 0.001f || delayMix > 0.001f)
    {
        delayL.setDelay (delayTimeSamples);
        delayR.setDelay (delayTimeSamples);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dryL = buffer.getSample (0, i);
            const float dryR = numChannels > 1 ? buffer.getSample (1, i) : dryL;

            const float wetL = delayL.popSample (0);
            const float wetR = delayR.popSample (1);

            const float fb  = delayFeedbackSmooth.getNextValue();
            const float mix = delayMixSmooth.getNextValue();

            // Cross-feedback for stereo width
            delayL.pushSample (0, dryL + wetL * fb * 0.5f + wetR * fb * 0.5f);
            delayR.pushSample (1, dryR + wetR * fb * 0.5f + wetL * fb * 0.5f);

            buffer.setSample (0, i, dryL * (1.0f - mix) + wetL * mix);
            if (numChannels > 1)
                buffer.setSample (1, i, dryR * (1.0f - mix) + wetR * mix);
        }
    }

    // --- Reverb (block-smoothed parameters) ---
    reverbMixSmooth  += (getParam ("reverbMix")     - reverbMixSmooth)  * 0.1f;
    reverbSizeSmooth += (getParam ("reverbSize")    - reverbSizeSmooth) * 0.1f;
    reverbDampSmooth += (getParam ("reverbDamping") - reverbDampSmooth) * 0.1f;
    reverbMix = reverbMixSmooth;

    if (reverbMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = reverbSizeSmooth;
        rp.damping = reverbDampSmooth;
        rp.wetLevel = reverbMix;
        rp.dryLevel = 1.0f - reverbMix;
        rp.width = 1.0f;
        reverb.setParameters (rp);

        if (numChannels >= 2)
        {
            reverb.processStereo (buffer.getWritePointer (0),
                                  buffer.getWritePointer (1),
                                  numSamples);
        }
    }

    // Chorus: modulated delay.
    {
        const float mix = getParam ("chorusMix");
        if (mix > 0.001f)
        {
            const float rate = getParam ("chorusRate");
            const float depth = getParam ("chorusDepth");
            const float baseDelay = 0.015f * static_cast<float> (currentSampleRate);
            const float modAmount = depth * 0.01f * static_cast<float> (currentSampleRate);
            for (int i = 0; i < numSamples; ++i)
            {
                chorusPhase += (2.0f * juce::MathConstants<float>::pi * rate) / static_cast<float> (currentSampleRate);
                if (chorusPhase >= 2.0f * juce::MathConstants<float>::pi) chorusPhase -= 2.0f * juce::MathConstants<float>::pi;
                const float lfo = std::sin (chorusPhase);
                const float delaySamples = baseDelay + lfo * modAmount;
                chorusL.setDelay (delaySamples);
                chorusR.setDelay (delaySamples);
                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto* d = buffer.getWritePointer (ch);
                    auto& dl = (ch == 0) ? chorusL : chorusR;
                    const float wet = dl.popSample (ch);
                    dl.pushSample (ch, d[i]);
                    d[i] = d[i] * (1.0f - mix) + wet * mix;
                }
            }
        }
    }

    // Master saturation: soft drive pre-limiter.
    {
        const float sat = getParam ("saturation");
        if (sat > 0.001f)
        {
            const float drive = 1.0f + sat * 4.0f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* d = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                    d[i] = std::tanh (d[i] * drive) / drive;
            }
        }
    }

    // Limiter always active: last barrier against clipping.
    processLimiter (buffer);
}

// =============================================================================
// Output limiter
// =============================================================================
void MyVST3PluginAudioProcessor::processLimiter (juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    auto* outL = buffer.getWritePointer (0);
    auto* outR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float peak = std::max (std::abs (outL[i]),
                                     outR != nullptr ? std::abs (outR[i]) : 0.0f);

        // Peak envelope: fast attack, slow release.
        const float envCoeff = peak > limiterEnvelope ? limiterAttackCoeff : limiterReleaseCoeff;
        limiterEnvelope = envCoeff * limiterEnvelope + (1.0f - envCoeff) * peak;

        // Reduction gain (never > 1), smoothed to avoid distortion.
        const float targetGain = limiterEnvelope > limiterThreshold
                                     ? limiterThreshold / limiterEnvelope
                                     : 1.0f;

        const float gainCoeff = targetGain < limiterGain ? limiterAttackCoeff : limiterReleaseCoeff;
        limiterGain = gainCoeff * limiterGain + (1.0f - gainCoeff) * targetGain;

        outL[i] *= limiterGain;
        if (outR != nullptr)
            outR[i] *= limiterGain;
    }
}

// =============================================================================
// processBlock
// =============================================================================
void MyVST3PluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Update virtual keyboard state, then render the synth.
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);
    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    // Gain compensation: with more active notes the level is reduced
    // (1/sqrt(n)) to avoid saturation on chords.
    int activeVoices = 0;
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = synth.getVoice (i); v != nullptr && v->isVoiceActive())
            ++activeVoices;

    polyGain.setTargetValue (1.0f / std::sqrt (static_cast<float> (juce::jmax (1, activeVoices))));

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = polyGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[i] *= g;
    }

    // Apply effects chain
    processEffects (buffer);
}

//==============================================================================
juce::AudioProcessorEditor* MyVST3PluginAudioProcessor::createEditor()
{
    return new MyVST3PluginAudioProcessorEditor (*this);
}

bool MyVST3PluginAudioProcessor::hasEditor() const { return true; }

//==============================================================================
const juce::String MyVST3PluginAudioProcessor::getName() const { return JucePlugin_Name; }
bool MyVST3PluginAudioProcessor::acceptsMidi() const { return true; }
bool MyVST3PluginAudioProcessor::producesMidi() const { return false; }
bool MyVST3PluginAudioProcessor::isMidiEffect() const { return false; }
double MyVST3PluginAudioProcessor::getTailLengthSeconds() const { return 2.0; }

int MyVST3PluginAudioProcessor::getNumPrograms() { return 1; }
int MyVST3PluginAudioProcessor::getCurrentProgram() { return 0; }
void MyVST3PluginAudioProcessor::setCurrentProgram (int) {}
const juce::String MyVST3PluginAudioProcessor::getProgramName (int) { return {}; }
void MyVST3PluginAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
// Serialization: parameters are stored as XML inside the host preset.
void MyVST3PluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MyVST3PluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// Entry point required by the JUCE framework to instantiate the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MyVST3PluginAudioProcessor();
}
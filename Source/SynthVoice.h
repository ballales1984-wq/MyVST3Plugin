#pragma once

#include <JuceHeader.h>

/** Empty sound: the synth accepts any note and channel. */
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

/** BLEP (Band-Limited Step): integrates a discontinuous step over one sample
 *  to eliminate aliasing in saw and square waves. */
inline double blep (double t)
{
    if (t <= 0.0 || t >= 1.0)
        return 0.0;
    return 2.0 * t - t * t - 1.0;
}

/** Single polyphonic voice. With unison > 1, sums N detuned oscillators
 *  per wave (centered on the base note), simulating a choir of voices. */
class SynthVoice : public juce::SynthesiserVoice
{
public:
    explicit SynthVoice (juce::AudioProcessorValueTreeState& apvts) : params (apvts) {}

    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<SynthSound*> (sound) != nullptr;
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
    {
        currentNote = midiNoteNumber;
        level = juce::jlimit (0.0f, 1.0f, velocity);
        frequency = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
lfoPhase = 0.0;
lfo2Phase = 0.0;

        updateParams();
        adsr.noteOn();

        const size_t unison = static_cast<size_t> (juce::jmax (1, unisonCount));
        unisonPhase1.resize (unison, 0.0);
        unisonPhase2.resize (unison, 0.0);

        if (portamentoTime <= 0.001f)
            smoothFreq.setCurrentAndTargetValue (frequency);
        else
        {
            smoothFreq.reset (currentSampleRate, static_cast<double> (portamentoTime));
            smoothFreq.setTargetValue (frequency);
        }
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
            adsr.noteOff();
        else
        {
            clearCurrentNote();
            adsr.reset();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void prepareToPlay (double sampleRate, int, int)
    {
        currentSampleRate = sampleRate;
        adsr.setSampleRate (sampleRate);

        const double tail = 0.05;
        smoothCutoff.reset (sampleRate, tail);
        smoothResonance.reset (sampleRate, tail);
        smoothOsc1Level.reset (sampleRate, tail);
        smoothFreq.reset (sampleRate, 0.001);
        smoothOsc2Level.reset (sampleRate, tail);
        smoothMasterGain.reset (sampleRate, tail);
        smoothLfoDepth.reset (sampleRate, tail);
smoothLfo2Depth.reset (sampleRate, tail);
        smoothFilterEnvAmount.reset (sampleRate, tail);

        juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (512), static_cast<juce::uint32> (1) };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.reset();
        filterR.prepare (spec);
        filterR.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filterR.reset();

        // Maximum capacity of unison phases: avoids allocations in startNote.
        unisonPhase1.assign (8, 0.0);
        unisonPhase2.assign (8, 0.0);

        updateParams();
    }

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        updateParams();

        // Number of unison oscillators actually allocated.
        const int voices = static_cast<int> (unisonPhase1.size());

        if (voices <= 0)
            return;

        auto* outL = outputBuffer.getWritePointer (0, startSample);
        auto* outR = outputBuffer.getNumChannels() > 1 ? outputBuffer.getWritePointer (1, startSample) : nullptr;

        for (int i = 0; i < numSamples; ++i)
        {
            if (currentSampleRate <= 0.0)
                break;

            const float lfo = static_cast<float> (std::sin (lfoPhase)) * smoothLfoDepth.getNextValue();
            lfoPhase += (2.0 * juce::MathConstants<double>::pi * lfoRate) / currentSampleRate;
if (lfoPhase >= 2.0 * juce::MathConstants<double>::pi)
    lfoPhase -= 2.0 * juce::MathConstants<double>::pi;

const float lfo2 = static_cast<float> (std::sin (lfo2Phase)) * smoothLfo2Depth.getNextValue();
lfo2Phase += (2.0 * juce::MathConstants<double>::pi * lfo2Rate) / currentSampleRate;
if (lfo2Phase >= 2.0 * juce::MathConstants<double>::pi)
    lfo2Phase -= 2.0 * juce::MathConstants<double>::pi;

            float sumL = 0.0f, sumR = 0.0f;
            double baseFreq = smoothFreq.getNextValue();
if (lfo2ToPitch)
    baseFreq *= std::pow (2.0, static_cast<double> (lfo2) * 0.05);
            const float osc1L = smoothOsc1Level.getNextValue();
            const float osc2L = smoothOsc2Level.getNextValue();

            for (int u = 0; u < voices; ++u)
            {
                // Centered detune: voices distributed symmetrically around the base note.
                const double detuneCents = (voices > 1)
                    ? (static_cast<double> (u) - (voices - 1) / 2.0) * unisonDetuneCents
                    : 0.0;
                const double detuneRatio = std::pow (2.0, detuneCents / 1200.0);

                const double freqU = baseFreq * detuneRatio;
                const double dp1 = (2.0 * juce::MathConstants<double>::pi * freqU) / currentSampleRate;
                const double dpNorm1 = dp1 / (2.0 * juce::MathConstants<double>::pi);

                const double freqMod = freqU * std::pow (2.0, (static_cast<double> (osc2DetuneCents) / 1200.0) + (lfoToPitch ? static_cast<double> (lfo) * 0.05 : 0.0));
                const double dp2 = (2.0 * juce::MathConstants<double>::pi * freqMod) / currentSampleRate;
                const double dpNorm2 = dp2 / (2.0 * juce::MathConstants<double>::pi);

                const float s1 = oscSampleBandLimited (unisonPhase1[u], osc1Wave, dpNorm1, unisonPhase2[u], pulseWidth) * osc1L;
                const float s2 = oscSampleBandLimited (unisonPhase2[u], osc2Wave, dpNorm2, unisonPhase1[u], pulseWidth) * osc2L;
                const float voiceSample = (s1 + s2) * 0.5f + static_cast<float> (std::sin (unisonPhase1[u] * 0.5)) * subOscLevel;
                float gL = 0.7071f, gR = 0.7071f;
                if (voices > 1 && unisonPanAmt > 0.001f)
                {
                    const float pan = (static_cast<float> (u) / static_cast<float> (voices - 1) * 2.0f - 1.0f) * unisonPanAmt;
                    const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
                    gL = std::cos (angle);
                    gR = std::sin (angle);
                }
                else if (unisonPanAmt <= 0.001f)
                {
                    gL = gR = 0.7071f;
                }
                sumL += voiceSample * gL;
                sumR += voiceSample * gR;

                advancePhase (unisonPhase1[u], dp1);
                advancePhase (unisonPhase2[u], dp2);
            }

            float sampleL = sumL / static_cast<float> (voices);
            float sampleR = sumR / static_cast<float> (voices);
            if (filterDrive > 0.0f)
            {
                const float driveGain = 1.0f + filterDrive * 4.0f;
                const float driveNorm = 1.0f + filterDrive * 0.5f;
                sampleL = std::tanh (sampleL * driveGain) / driveNorm;
                sampleR = std::tanh (sampleR * driveGain) / driveNorm;
            }

            float env = adsr.getNextSample();
            if (lfoToAmp)
            {
                const float ampMod = juce::jlimit (0.0f, 2.0f, 1.0f + lfo);
                sampleL *= ampMod;
                sampleR *= ampMod;
            }
if (lfo2ToAmp)
            {
                const float ampMod2 = juce::jlimit (0.0f, 2.0f, 1.0f + lfo2);
                sampleL *= ampMod2;
                sampleR *= ampMod2;
            }

            auto cutoff = smoothCutoff.getNextValue();
            if (filterKeyTrack > 0.0f)
                cutoff = juce::jlimit (20.0f, 18000.0f, cutoff * std::pow (2.0f, (static_cast<float> (currentNote) - 60.0f) / 12.0f * filterKeyTrack));
            if (lfoToFilter)
                cutoff = juce::jlimit (20.0f, 18000.0f, cutoff * (1.0f + lfo * 0.5f));
if (lfo2ToFilter)
                cutoff = juce::jlimit (20.0f, 18000.0f, cutoff * (1.0f + lfo2 * 0.5f));
            cutoff = juce::jlimit (20.0f, 18000.0f, cutoff + env * smoothFilterEnvAmount.getNextValue());
            filter.setCutoffFrequency (cutoff);
            filterR.setCutoffFrequency (cutoff);
            const float res = smoothResonance.getNextValue();
            filter.setResonance (res);
            filterR.setResonance (res);

            const float filteredL = filter.processSample (0, sampleL);
            const float filteredR = filterR.processSample (0, sampleR);
            const float master = env * level * smoothMasterGain.getNextValue();
            const float outLsample = filteredL * master;
            const float outRsample = filteredR * master;

            outL[i] += outLsample;
            if (outR != nullptr)
                outR[i] += outRsample;

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    static float oscSampleBandLimited (double phase, int wave, double dpNorm, double modPhase, float pulseWidth = 0.25f)
    {
        const auto twoPi = 2.0 * juce::MathConstants<double>::pi;
        const double t = phase / twoPi;

        switch (wave)
        {
            case 0:
                return static_cast<float> (std::sin (phase));

            case 1:
            {
                float v = t < 0.5 ? 1.0f : -1.0f;
                if (t < 0.5 && t + dpNorm >= 0.5)
                    v -= static_cast<float> (2.0 * blep (t + dpNorm - 0.5));
                if (t + dpNorm >= 1.0)
                    v += static_cast<float> (2.0 * blep (t + dpNorm - 1.0));
                return v;
            }

            case 2:
            {
                float v = static_cast<float> (2.0 * t - 1.0);
                if (t + dpNorm >= 1.0)
                    v += static_cast<float> (2.0 * blep (t + dpNorm - 1.0));
                return v;
            }

            case 3: // Triangle (band-limited additive)
            {
                double value = 0.0;
                const int maxHarmonic = juce::jmax (1, static_cast<int> (0.45 / juce::jmax (dpNorm, 1.0e-12)));
                for (int k = 1; k <= maxHarmonic; k += 2)
                {
                    const double sign = (((k - 1) / 2) % 2 == 0) ? 1.0 : -1.0;
                    value += sign * std::sin (static_cast<double> (k) * phase) / (static_cast<double> (k) * k);
                }
                return static_cast<float> (value * (8.0 / (juce::MathConstants<double>::pi * juce::MathConstants<double>::pi)));
            }

            case 4: // Pulse (band-limited, variable width)
            {
                const float pw = juce::jlimit (0.05f, 0.95f, pulseWidth);
                float v = t < pw ? 1.0f : -1.0f;
                if (t < pw && t + dpNorm >= pw)
                    v -= static_cast<float> (2.0 * blep (t + dpNorm - pw));
                if (t + dpNorm >= 1.0)
                    v += static_cast<float> (2.0 * blep (t + dpNorm - 1.0));
                return v;
            }

            case 5: // FM (phase modulation) modulated by the other oscillator, index reduced at high frequencies
            {
                const double nyquistRatio = 0.45 / juce::jmax (dpNorm, 1.0e-12);
                const double fmIndex = juce::jmin (2.0, nyquistRatio * 0.12);
                return static_cast<float> (std::sin (phase + fmIndex * std::sin (modPhase)));
            }

            case 6: // Organ (sum of harmonics limited to band)
            {
                double value = std::sin (phase);
                double norm = 1.0;
                if (dpNorm * 2.0 < 0.45)
                {
                    value += 0.5 * std::sin (2.0 * phase);
                    norm += 0.5;
                }
                if (dpNorm * 3.0 < 0.45)
                {
                    value += 0.25 * std::sin (3.0 * phase);
                    norm += 0.25;
                }
                return static_cast<float> (value / norm);
            }

            default:
                return static_cast<float> (std::sin (phase));
        }
    }

    static void advancePhase (double& phase, double dp)
    {
        phase += dp;
        const auto twoPi = 2.0 * juce::MathConstants<double>::pi;
        if (phase >= twoPi)
            phase -= twoPi;
    }

    void updateParams()
    {
        auto get = [this] (const char* id) { return params.getRawParameterValue (id)->load(); };

        osc1Wave = static_cast<int> (get ("osc1Wave"));
        osc2Wave = static_cast<int> (get ("osc2Wave"));
        osc2DetuneCents = get ("osc2Detune");
        unisonCount = juce::jlimit (1, 8, static_cast<int> (get ("unisonCount")));
        unisonDetuneCents = get ("unisonDetune");
        unisonPanAmt = get ("unisonPan");

        smoothOsc1Level.setTargetValue (get ("osc1Level"));
        smoothOsc2Level.setTargetValue (get ("osc2Level"));
        subOscLevel = get ("subOscLevel");

        juce::ADSR::Parameters a;
        a.attack = get ("attack");
        a.decay = get ("decay");
        a.sustain = get ("sustain");
        a.release = get ("release");
        adsr.setParameters (a);

        smoothCutoff.setTargetValue (get ("cutoff"));
        smoothResonance.setTargetValue (juce::jlimit (0.0f, 1.0f, get ("resonance")));
        smoothFilterEnvAmount.setTargetValue (get ("filterEnv"));
        filterDrive = get ("filterDrive");
        filterKeyTrack = get ("filterKeyTrack");

        lfoRate = get ("lfoRate");
        smoothLfoDepth.setTargetValue (get ("lfoDepth"));
        const int target = static_cast<int> (get ("lfoTarget"));
lfoToPitch = target == 0;
lfoToFilter = target == 1;
lfoToAmp = target == 2;

lfo2Rate = get ("lfo2Rate");
smoothLfo2Depth.setTargetValue (get ("lfo2Depth"));
const int target2 = static_cast<int> (get ("lfo2Target"));
lfo2ToPitch = target2 == 0;
lfo2ToFilter = target2 == 1;
lfo2ToAmp = target2 == 2;

        smoothMasterGain.setTargetValue (get ("gain"));
        portamentoTime = get ("portamento");
        pulseWidth = get ("pulseWidth");
    }

    juce::AudioProcessorValueTreeState& params;
    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::StateVariableTPTFilter<float> filterR;

    double currentSampleRate = 44100.0;
    double frequency = 440.0;
    double lfoPhase = 0.0;
double lfo2Phase = 0.0;
    float level = 0.0f;
    int currentNote = -1;

    int osc1Wave = 0, osc2Wave = 2;
    float osc2DetuneCents = 5.0f;
    float portamentoTime = 0.0f;
    float pulseWidth = 0.25f;
    float subOscLevel = 0.0f;
    float unisonPanAmt = 0.7f;
    float filterDrive = 0.0f;
    float filterKeyTrack = 0.0f;
    float lfoRate = 2.0f;
float lfo2Rate = 5.0f;
    int unisonCount = 2;
    float unisonDetuneCents = 7.0f;
    bool lfoToPitch = false, lfoToFilter = true, lfoToAmp = false;
bool lfo2ToPitch = false, lfo2ToFilter = true, lfo2ToAmp = false;

    std::vector<double> unisonPhase1;
    std::vector<double> unisonPhase2;

    juce::SmoothedValue<float> smoothOsc1Level;
    juce::SmoothedValue<double> smoothFreq;
    juce::SmoothedValue<float> smoothOsc2Level;
    juce::SmoothedValue<float> smoothCutoff;
    juce::SmoothedValue<float> smoothResonance;
    juce::SmoothedValue<float> smoothFilterEnvAmount;
    juce::SmoothedValue<float> smoothLfoDepth;
juce::SmoothedValue<float> smoothLfo2Depth;
    juce::SmoothedValue<float> smoothMasterGain;
};

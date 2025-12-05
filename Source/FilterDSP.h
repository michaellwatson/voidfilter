#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <algorithm>

/**
 * Zero-Delay Feedback (ZDF) State Variable Filter
 * Based on Vadim Zavalishin's TPT (Topology Preserving Transform) method
 * Provides stable filtering at any resonance and cutoff frequency
 */
class FilterDSP
{
public:
    enum class Mode
    {
        Lowpass,
        Highpass,
        Bandpass
    };

    FilterDSP() = default;
    ~FilterDSP() = default;

    /**
     * Prepare the filter for processing
     * @param sampleRate The sample rate in Hz
     */
    void prepare(double sampleRate)
    {
        jassert(sampleRate > 0.0);
        this->sampleRate = sampleRate;
        reset();
        updateCoefficients();
    }

    /**
     * Reset filter state (clears internal memory)
     */
    void reset()
    {
        s1 = 0.0f;
        s2 = 0.0f;
    }

    /**
     * Set the cutoff frequency in Hz
     * @param frequencyHz Cutoff frequency (will be clamped to 20.0 - 20000.0 Hz)
     */
    void setCutoff(float frequencyHz)
    {
        cutoffFreq = std::clamp(frequencyHz, 20.0f, 20000.0f);
        updateCoefficients();
    }

    /**
     * Set the resonance (Q factor)
     * @param q Resonance value (will be clamped to 0.0 - 10.0)
     */
    void setResonance(float q)
    {
        resonance = std::clamp(q, 0.0f, 10.0f);
        updateCoefficients();
    }

    /**
     * Set the filter mode
     * @param mode Filter mode (Lowpass, Highpass, or Bandpass)
     */
    void setMode(Mode mode)
    {
        this->mode = mode;
    }

    /**
     * Process a single sample
     * @param input Input sample
     * @return Filtered output sample
     */
    float processSample(float input)
    {
        // TPT ZDF State Variable Filter implementation
        // Based on Vadim Zavalishin's "The Art of VA Filter Design"
        
        // Calculate intermediate values with zero-delay feedback
        const float v0 = input;
        const float v1 = (s1 + g * (v0 - s2)) / (1.0f + g * (g + k));
        const float v2 = s2 + g * v1;

        // Update state variables using trapezoidal integration
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;

        // Select output based on mode
        switch (mode)
        {
            case Mode::Lowpass:
                return v2;
            case Mode::Highpass:
                return v0 - k * v1 - v2;
            case Mode::Bandpass:
                return v1;
            default:
                return v2;
        }
    }

    /**
     * Process a block of audio samples
     * @param buffer Audio buffer to process (in-place)
     * @param numSamples Number of samples to process
     */
    void processBlock(float* buffer, int numSamples)
    {
        juce::ScopedNoDenormals noDenormals;

        for (int i = 0; i < numSamples; ++i)
        {
            buffer[i] = processSample(buffer[i]);
        }
    }

    /**
     * Process a block of audio samples (stereo)
     * @param leftBuffer Left channel buffer
     * @param rightBuffer Right channel buffer
     * @param numSamples Number of samples to process
     */
    void processBlock(float* leftBuffer, float* rightBuffer, int numSamples)
    {
        juce::ScopedNoDenormals noDenormals;

        for (int i = 0; i < numSamples; ++i)
        {
            leftBuffer[i] = processSample(leftBuffer[i]);
            rightBuffer[i] = processSample(rightBuffer[i]);
        }
    }

    /**
     * Get current cutoff frequency
     */
    float getCutoff() const { return cutoffFreq; }

    /**
     * Get current resonance
     */
    float getResonance() const { return resonance; }

    /**
     * Get current filter mode
     */
    Mode getMode() const { return mode; }

private:
    double sampleRate = 44100.0;
    float cutoffFreq = 1000.0f;
    float resonance = 1.0f;
    Mode mode = Mode::Lowpass;

    // Filter state variables
    float s1 = 0.0f;
    float s2 = 0.0f;

    // Filter coefficients
    float g = 0.0f;  // Normalized frequency
    float k = 0.0f;  // Resonance coefficient

    /**
     * Update filter coefficients based on current cutoff and resonance
     */
    void updateCoefficients()
    {
        if (sampleRate <= 0.0)
            return;

        // Calculate normalized frequency using bilinear transform (TPT method)
        // For TPT integrator: g = tan(pi * fc / fs)
        const float w = juce::MathConstants<float>::pi * cutoffFreq / static_cast<float>(sampleRate);
        
        // Clamp frequency to prevent tan from exploding near Nyquist
        const float wClamped = std::min(w, juce::MathConstants<float>::pi * 0.45f);
        g = std::tan(wClamped);
        
        // Clamp g to prevent instability at very high frequencies
        g = std::min(g, 100.0f);

        // Calculate resonance coefficient
        // For State Variable Filter: k = 1 / Q (damping factor)
        // Higher Q = less damping = more resonance
        const float q = std::max(0.1f, resonance);
        k = 1.0f / q;
        
        // Clamp k to ensure stability (prevent division issues)
        k = std::clamp(k, 0.01f, 10.0f);
    }
};


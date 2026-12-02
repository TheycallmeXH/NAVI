#pragma once
#include <array>
#include <atomic>
#include "Dsp.h"
#include "Parameters.h"

/*  Lock-free feed for the Win98 CRT oscilloscope + block meters. */
struct ScopeFeed
{
    static constexpr int size = 2048;    // power of two
    std::array<std::atomic<float>, size> w {};
    std::atomic<unsigned> head { 0 };
    std::atomic<float> peakIn { 0.0f }, peakOut { 0.0f }, gr { 0.0f }, sig { 0.0f };
};

class NaviProcessor final : public juce::AudioProcessor
{
public:
    NaviProcessor();
    ~NaviProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NAVI"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    navi::Params readParams() const;
    double getSampleRateHz() const noexcept { return sampleRateHz; }
    void triggerScare() noexcept { scareTrig.store (true, std::memory_order_release); }

    juce::AudioProcessorValueTreeState apvts;
    ScopeFeed scope;

private:
    template <typename T> void processImpl (juce::AudioBuffer<T>&);

    std::atomic<float> *pModel, *pMix, *pNoise, *pClick, *pCrackle;
    std::atomic<bool> scareTrig { false };
    std::vector<float> scareSamples;
    double scareSampleRate = 22050.0;
    double scarePos = 0.0;
    bool scareActive = false;

    navi::Engine engine;
    std::vector<float> tmpL, tmpR;
    double sampleRateHz = 48000.0;
    int decimate = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NaviProcessor)
};

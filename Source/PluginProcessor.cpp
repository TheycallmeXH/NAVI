#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <BinaryData.h>

NaviProcessor::NaviProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", navi::createLayout())
{
    pModel   = apvts.getRawParameterValue (navi::pid::model);
    pMix     = apvts.getRawParameterValue (navi::pid::mix);
    pNoise   = apvts.getRawParameterValue (navi::pid::noise);
    pClick   = apvts.getRawParameterValue (navi::pid::click);
    pCrackle = apvts.getRawParameterValue (navi::pid::crackle);

    juce::WavAudioFormat wav;
    auto mis = std::make_unique<juce::MemoryInputStream> (
        BinaryData::easter_scare_wav, BinaryData::easter_scare_wavSize, false);
    if (auto reader = std::unique_ptr<juce::AudioFormatReader> (wav.createReaderFor (mis.release(), true)))
    {
        scareSampleRate = reader->sampleRate;
        const int num = (int) reader->lengthInSamples;
        juce::AudioBuffer<float> tmp (1, num);
        reader->read (&tmp, 0, num, 0, true, false);
        scareSamples.assign (tmp.getReadPointer (0), tmp.getReadPointer (0) + num);
    }
}

bool NaviProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NaviProcessor::prepareToPlay (double sr, int maxBlock)
{
    sampleRateHz = sr;
    engine.prepare (sr);
    engine.setParams (readParams());
    tmpL.assign ((size_t) maxBlock, 0.0f);
    tmpR.assign ((size_t) maxBlock, 0.0f);
    setLatencySamples (engine.getLatency());
}

navi::Params NaviProcessor::readParams() const
{
    navi::Params p;
    p.model   = (int) std::lround (pModel->load());
    p.mix     = pMix->load();
    p.noise   = pNoise->load();
    p.click   = pClick->load();
    p.crackle = pCrackle->load();
    return p;
}

template <typename T>
void NaviProcessor::processImpl (juce::AudioBuffer<T>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    if ((int) tmpL.size() < n) { tmpL.resize ((size_t) n); tmpR.resize ((size_t) n); }

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i) { tmpL[(size_t) i] = (float) l[i]; tmpR[(size_t) i] = (float) r[i]; }

    float inPeak = 0.0f;
    for (int i = 0; i < n; ++i) inPeak = std::max ({ inPeak, std::abs (tmpL[(size_t) i]), std::abs (tmpR[(size_t) i]) });
    scope.peakIn.store (std::max (inPeak, scope.peakIn.load (std::memory_order_relaxed)), std::memory_order_relaxed);

    engine.setParams (readParams());
    engine.process (tmpL.data(), tmpR.data(), n);

    if (scareTrig.exchange (false, std::memory_order_acq_rel) && ! scareSamples.empty())
    {
        scarePos = 0.0;
        scareActive = true;
    }
    if (scareActive && ! scareSamples.empty())
    {
        const double step = scareSampleRate / std::max (1.0, sampleRateHz);
        const int total = (int) scareSamples.size();
        for (int i = 0; i < n; ++i)
        {
            const int i0 = (int) scarePos;
            if (i0 >= total - 1) { scareActive = false; break; }
            const float frac = (float) (scarePos - (double) i0);
            const float s = (scareSamples[(size_t) i0] + (scareSamples[(size_t) (i0 + 1)] - scareSamples[(size_t) i0]) * frac) * 0.70f;
            tmpL[(size_t) i] = std::clamp (tmpL[(size_t) i] + s, -1.0f, 1.0f);
            tmpR[(size_t) i] = std::clamp (tmpR[(size_t) i] + s, -1.0f, 1.0f);
            scarePos += step;
        }
    }

    float po = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        po = std::max ({ po, std::abs (tmpL[(size_t) i]), std::abs (tmpR[(size_t) i]) });
        if (++decimate >= 4)
        {
            decimate = 0;
            const auto h = scope.head.load (std::memory_order_relaxed);
            scope.w[h & (ScopeFeed::size - 1)].store (0.5f * (tmpL[(size_t) i] + tmpR[(size_t) i]), std::memory_order_relaxed);
            scope.head.store (h + 1, std::memory_order_release);
        }
    }
    scope.peakOut.store (std::max (po, scope.peakOut.load (std::memory_order_relaxed)), std::memory_order_relaxed);
    scope.gr.store (engine.getGainReductionDb(), std::memory_order_relaxed);
    scope.sig.store (engine.getSignalEnv(), std::memory_order_relaxed);

    for (int i = 0; i < n; ++i) { l[i] = (T) tmpL[(size_t) i]; r[i] = (T) tmpR[(size_t) i]; }
}

void NaviProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)  { processImpl (b); }
void NaviProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { processImpl (b); }

juce::AudioProcessorEditor* NaviProcessor::createEditor() { return new NaviEditor (*this); }

void NaviProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void NaviProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NaviProcessor(); }

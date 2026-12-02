#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::printf ("FAIL: %s\n", msg); } else std::printf ("ok:   %s\n", msg); } while (0)

static constexpr double SR = 48000.0;
static constexpr int N = 96000;

struct Out { std::vector<float> l, r; };
using Gen = std::function<void (int, float&, float&)>;

static Out run (navi::Params p, Gen gen, int blk = 512, double sr = SR)
{
    navi::Engine e;
    e.prepare (sr);
    e.setParams (p);
    Out o { std::vector<float> ((size_t) N), std::vector<float> ((size_t) N) };
    for (int i = 0; i < N; ++i) gen (i, o.l[(size_t) i], o.r[(size_t) i]);
    for (int i = 0; i < N; i += blk) e.process (o.l.data() + i, o.r.data() + i, std::min (blk, N - i));
    return o;
}

static float sine (float i, float f = 1000.0f, double sr = SR) { return std::sin (6.283185307f * f * i / (float) sr); }

static float rms (const std::vector<float>& v, int from = 24000)
{
    double s = 0;
    for (int i = from; i < N; ++i) s += (double) v[(size_t) i] * v[(size_t) i];
    return (float) std::sqrt (s / (N - from));
}

int main()
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI gui;

    // 1. Dry bypass (mix = 0%)
    {
        navi::Params p; p.mix = 0.0f;
        auto o = run (p, [] (int i, float& l, float& r) { l = 0.3f * sine ((float) i, 440.0f); r = 0.2f * sine ((float) i, 660.0f); });
        navi::Engine probe; probe.prepare (SR);
        const int lat = probe.getLatency();
        float e = 0;
        for (int i = 2000; i < N; ++i) e = std::max (e, std::abs (o.l[(size_t) i] - 0.3f * sine ((float) (i - lat), 440.0f)));
        CHECK (e < 1.0e-5f, "mix 0%: bit-transparent dry delayed by latency");
    }

    // 2. Stability across all 12 models, odd block sizes, extreme click/crackle
    {
        bool ok = true;
        for (int m = 0; m < navi::numModels && ok; ++m)
            for (int blk : { 1, 37, 64, 511, 4096 })
            {
                navi::Params p; p.model = m; p.mix = 1.0f; p.click = 1.0f; p.crackle = 1.0f;
                auto o = run (p, [] (int i, float& l, float& r) { l = 0.8f * sine ((float) i, 330.0f); r = 0.8f * sine ((float) i, 777.0f); }, blk);
                for (int i = 0; i < N; ++i)
                    if (! std::isfinite (o.l[(size_t) i]) || ! std::isfinite (o.r[(size_t) i])) ok = false;
            }
        CHECK (ok, "all 12 models x odd block sizes x max click/crackle: no NaN/Inf");
    }

    // 3. Sample rate coverage
    {
        bool ok = true;
        for (double sr : { 22050.0, 44100.0, 96000.0, 192000.0 })
        {
            navi::Params p; p.model = navi::defaultModelIndex; p.click = 0.7f; p.crackle = 0.7f;
            auto o = run (p, [sr] (int i, float& l, float& r) { l = r = 0.5f * sine ((float) i, 1000.0f, sr); }, 256, sr);
            for (int i = 0; i < N; ++i) if (! std::isfinite (o.l[(size_t) i])) ok = false;
        }
        CHECK (ok, "22.05 / 44.1 / 96 / 192 kHz: finite output");
    }

    // 4. Noise, Click & Crackle isolation on silence
    {
        navi::Params p; p.model = navi::defaultModelIndex; p.mix = 1.0f;
        p.noise = 0.0f; p.click = 0.0f; p.crackle = 0.0f;
        auto silent = run (p, [] (int, float& l, float& r) { l = r = 0.0f; });
        CHECK (rms (silent.l) < 1.0e-6f, "noise=0, click=0, crackle=0: silent on silence");

        p.noise = 1.0f; p.click = 0.0f; p.crackle = 0.0f;
        auto nz = run (p, [] (int, float& l, float& r) { l = r = 0.0f; });
        CHECK (rms (nz.l) > 1.0e-4f, "noise=100%: audible noise floor on silence");

        p.noise = 0.0f; p.click = 1.0f; p.crackle = 0.0f;
        auto clk = run (p, [] (int, float& l, float& r) { l = r = 0.0f; });
        CHECK (rms (clk.l) > 1.0e-4f, "click=100%: audible click transients on silence");

        p.noise = 0.0f; p.click = 0.0f; p.crackle = 1.0f;
        auto crk = run (p, [] (int, float& l, float& r) { l = r = 0.0f; });
        CHECK (rms (crk.l) > 1.0e-4f, "crackle=100%: audible pure crackle bursts on silence");
    }

    // 5. Processor + Scare Audio + Editor + Snapshot render
    {
        NaviProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        proc.triggerScare();
        juce::AudioBuffer<float> scareBuf (2, 512);
        scareBuf.clear();
        juce::MidiBuffer midi;
        float scarePeak = 0.0f;
        for (int k = 0; k < 20; ++k)
        {
            scareBuf.clear();
            proc.processBlock (scareBuf, midi);
            scarePeak = std::max (scarePeak, scareBuf.getMagnitude (0, 512));
        }
        CHECK (scarePeak > 0.05f, "easter egg audio: triggerScare() plays Otto scream");

        juce::AudioBuffer<float> buf (2, 512);
        for (int i = 0; i < 512; ++i)
        {
            const float s = 0.4f * sine ((float) i, 620.0f);
            buf.setSample (0, i, s);
            buf.setSample (1, i, s);
        }
        for (int k = 0; k < 8; ++k) proc.processBlock (buf, midi);

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        CHECK (ed != nullptr, "editor created");
        if (ed != nullptr)
        {
            ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
            // pump a timer tick so the oscilloscope draws a live trace
            if (auto* t = dynamic_cast<juce::Timer*> (ed.get())) t->timerCallback();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds());
            juce::File out ("V:\\Navi\\build\\snapshot.png");
            out.deleteFile();
            juce::FileOutputStream fos (out);
            juce::PNGImageFormat png;
            const bool saved = png.writeImageToStream (img, fos);
            CHECK (saved && out.getSize() > 1000, "UI snapshot rendered to build/snapshot.png");
        }
    }

    std::printf ("Total failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}

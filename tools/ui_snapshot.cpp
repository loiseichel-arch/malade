// Linux test helper: checks GloriaVib's presets (save, change, load, Init,
// delete; "on" is left alone) and saves pictures of the window.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void save (juce::Component& c, const juce::String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    juce::File f (path);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("picture %s\n", path.toRawUTF8());
}

static void set (VibratoProcessor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static float get (VibratoProcessor& p, const char* id)
{
    auto* prm = p.apvts.getParameter (id);
    return prm->convertFrom0to1 (prm->getValue());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "/tmp";
    bool ok = true;

    {
        VibratoProcessor p;
        auto& pm = p.presets;
        const auto f = pm.fileFor ("Test/Seasick");
        f.deleteFile();
        auto* depth = p.apvts.getParameter (params::id::depth);
        auto* rate = p.apvts.getParameter (params::id::rate);
        const float d0 = get (p, params::id::depth), r0 = get (p, params::id::rate);
        depth->setValueNotifyingHost (0.9f);
        rate->setValueNotifyingHost (0.2f);
        const float dSaved = get (p, params::id::depth), rSaved = get (p, params::id::rate);
        const bool saved = pm.save ("Test/Seasick");
        depth->setValueNotifyingHost (0.1f);
        set (p, params::id::active, 0);
        const bool modified = pm.isModified();
        const bool loaded = pm.load (f);
        const bool recalled = std::abs (get (p, params::id::depth) - dSaved) < 1e-3f && std::abs (get (p, params::id::rate) - rSaved) < 1e-3f;
        const bool onKept = get (p, params::id::active) < 0.5f;
        pm.loadInit();
        const bool init = std::abs (get (p, params::id::depth) - d0) < 1e-3f && std::abs (get (p, params::id::rate) - r0) < 1e-3f && ! pm.isModified();
        pm.load (f);
        const bool deleted = pm.deleteCurrent() && ! f.existsAsFile();
        std::printf ("presets: saved %d, modified %d, loaded %d, recalled %d, on left alone %d, init %d, deleted %d\n",
                     saved, modified, loaded, recalled, onKept, init, deleted);
        ok = saved && modified && loaded && recalled && onKept && init && deleted;
    }

    {
        VibratoProcessor p;
        p.setPlayConfigDetails (2, 2, 48000.0, 256);
        p.prepareToPlay (48000.0, 256);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        save (*ed, out + "/ml_main.png");
    }
    std::printf ("%s\n", ok ? "ALL CHECKS PASSED" : "SOME CHECKS FAILED");
    return ok ? 0 : 1;
}

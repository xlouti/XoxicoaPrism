// Renders the real editor to a PNG without opening a window, with live audio feeding the grain cloud and spectrum.
// usage: <tool> out.png [scale] [presetIndex] [rage|pluggnb]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AuditCommon.h"
#include "Signals.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? juce::String (argv[1]) : juce::String ("ui.png")));
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    const bool rage = argc > 4 && juce::String (argv[4]) == "rage";
    const bool freezeIt = argc > 5 && juce::String (argv[5]) == "freeze";
    PROC_CLASS proc;
    proc.forceTempo = true; proc.forcedBpm = rage ? 160 : 150;
    proc.loadPreset (argc > 3 ? std::atoi (argv[3]) : 18);
    auto mat = rage ? sig::rageMelody (48000, 160, 4) : sig::pluggnbMelody (48000, 150, 4);
    proc.setPlayConfigDetails (2, 2, 48000, 512);
    proc.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setVisible (true);
    auto* pe = dynamic_cast<XoxicoaPrismEditor*> (ed.get());
    juce::AudioBuffer<float> blk (2, 512); juce::MidiBuffer midi;
    const int stopAt = (int) (mat.getNumSamples() * 0.80);
    for (int pos = 0; pos + 512 <= stopAt; pos += 512)
    {
        for (int c = 0; c < 2; ++c) blk.copyFrom (c, 0, mat, c, pos, 512);
        proc.processBlock (blk, midi);
        if (freezeIt && pos >= (int) (stopAt * 0.6) && pos < (int) (stopAt * 0.6) + 512)
            if (auto* f = proc.apvts.getParameter ("g_freeze")) f->setValueNotifyingHost (1.0f);
        if ((pos / 512) % 3 == 0) pe->tickViews();   // ~31 view frames per second of audio
    }
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    juce::Image probe (juce::Image::ARGB, 900, 560, true);
    for (int i = 0; i < 30; ++i) { juce::Graphics g (probe); ed->paintEntireComponent (g, false); }
    const auto t1 = juce::Time::getMillisecondCounterHiRes();
    std::printf ("full window repaint %.2f ms each (only the two views repaint at 30 fps)\n", (t1 - t0) / 30.0);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat png;
    png.writeImageToStream (img, os);
    std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    return 0;
}

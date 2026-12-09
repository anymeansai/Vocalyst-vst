// Headless UI check: renders the Vocalyst editor (every tab / mode, every theme) and the Auto Key editor to PNG.
// Usage: VocalystScreenshot <output-dir>

#include "../Source/Plugin/VocalystProcessor.h"
#include "../Source/Plugin/VocalystEditor.h"
#include "../Source/AutoKey/AutoKeyProcessor.h"
#include "../Source/AutoKey/AutoKeyEditor.h"
#include "../Source/Tune/TuneProcessor.h"
#include "../Source/Tune/TuneEditor.h"
#include "../Source/Core/Settings.h"
#include "../Source/Core/License.h"
#include <juce_gui_extra/juce_gui_extra.h>

class ScreenshotApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "VocalystScreenshot"; }
    const juce::String getApplicationVersion() override { return "1.0"; }

    static void save (juce::Component& c, const juce::File& f)
    {
        auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        juce::FileOutputStream os (f);
        if (os.openedOk()) { os.setPosition (0); os.truncate(); png.writeImageToStream (img, os); }
        std::cout << "wrote " << f.getFullPathName() << "\n";
    }

    void initialise (const juce::String& cmd) override
    {
        juce::File dir (cmd.trim().unquoted());
        if (cmd.trim().isEmpty()) dir = juce::File::getCurrentWorkingDirectory();
        dir.createDirectory();

        auto& settings = vocalyst::Settings::get();
        const int savedTheme = settings.theme();
        const float savedScale = settings.uiScale();
        settings.setUiScale (1.f);

        const char* themeNames[] = { "metal", "white", "dark" };
        {
            // the activation window, as a buyer first sees it (licensing on, nothing activated)
            auto locked = vocalyst::license::Config::forProduct (vocalyst::license::PRODUCT_ID);
            locked.directory = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vocalyst-screenshot-unlicensed");
            locked.directory.deleteRecursively();
            vocalyst::license::setSharedConfigForTesting (locked);
            vocalyst::VocalystProcessor lp;
            lp.prepareToPlay (44100.0, 512);
            for (int th = 0; th < 3; ++th)
            {
                settings.setTheme (th);
                auto window = std::make_unique<juce::DocumentWindow> ("Vocalyst", juce::Colours::black, 0);
                auto* editor = new vocalyst::VocalystEditor (lp);
                window->setContentOwned (editor, true);
                window->setVisible (true);
                save (*editor, dir.getChildFile (juce::String (themeNames[th]) + "_activation.png"));
                window->clearContentComponent();
            }
        }
        {
            auto unlocked = vocalyst::license::Config::forProduct (vocalyst::license::PRODUCT_ID);
            unlocked.serverBaseUrl.clear();
            vocalyst::license::setSharedConfigForTesting (unlocked);
        }

        vocalyst::VocalystProcessor proc;
        proc.prepareToPlay (44100.0, 512);
        // feed some audio so meters / analyzer / key detector have content
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; double ph = 0.0; juce::Random rng;
        for (int b = 0; b < 300; ++b)
        {
            for (int i = 0; i < 512; ++i) { const float v = 0.3f * (float) std::sin (ph) + 0.03f * (rng.nextFloat() - 0.5f); ph += 2.0 * juce::MathConstants<double>::pi * 233.0 / 44100.0; buf.setSample (0, i, v); buf.setSample (1, i, v); }
            proc.processBlock (buf, midi);
        }
        proc.loadFactoryPreset (vocalyst::presets::indexOf ("Pop - Dry Intimate"));

        vocalyst::AutoKeyProcessor ak;
        ak.prepareToPlay (44100.0, 512);
        for (int b = 0; b < 300; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double t = (b * 512 + i) / 44100.0;
                float v = 0.f;
                for (double f : { 220.0, 261.63, 329.63, 440.0 }) v += 0.1f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f * t);
                buf.setSample (0, i, v); buf.setSample (1, i, v);
            }
            ak.processBlock (buf, midi);
        }

        vocalyst::TuneProcessor tuneProc;
        tuneProc.prepareToPlay (44100.0, 512);
        tuneProc.setKey (9, vocalyst::scales::Minor);
        {
            double tph = 0.0;
            for (int b = 0; b < 400; ++b)
            {
                // a slightly flat A3 with vibrato so the tuner display has something to show
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (b * 512 + i) / 44100.0;
                    const double f = 216.0 * std::pow (2.0, 0.3 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.5 * t) / 12.0);
                    tph += 2.0 * juce::MathConstants<double>::pi * f / 44100.0;
                    const float v = 0.3f * (float) (std::sin (tph) + 0.4 * std::sin (2.0 * tph) + 0.2 * std::sin (3.0 * tph));
                    buf.setSample (0, i, v); buf.setSample (1, i, v);
                }
                tuneProc.processBlock (buf, midi);
            }
        }

        for (int th = 0; th < 3; ++th)
        {
            settings.setTheme (th);
            const juce::String prefix = juce::String (themeNames[th]) + "_";

            auto window = std::make_unique<juce::DocumentWindow> ("Vocalyst", juce::Colours::black, 0);
            auto* editor = new vocalyst::VocalystEditor (proc);
            window->setContentOwned (editor, true);
            window->setVisible (true);

            proc.setSimpleMode (true);  editor->showTab (1); editor->setSimpleMode (true);  save (*editor, dir.getChildFile (prefix + "mix_simple.png"));
            proc.setSimpleMode (false); editor->setSimpleMode (false);                    save (*editor, dir.getChildFile (prefix + "mix_advanced.png"));
            editor->setMetersVisible (true);                                                save (*editor, dir.getChildFile (prefix + "mix_meters.png"));
            editor->setMetersVisible (false);
            editor->showTab (0);  save (*editor, dir.getChildFile (prefix + "presets.png"));
            editor->showTab (2);  save (*editor, dir.getChildFile (prefix + "tune.png"));
            editor->showTab (3);  save (*editor, dir.getChildFile (prefix + "community.png"));
            editor->showTab (1);
            {
                vocalyst::update::Info u;
                u.product = "Vocalyst"; u.latestVersion = "1.4.0"; u.notesUrl = "https://anymeansaudio.com/vocalyst";
                u.downloadUrl = "https://example.com/w.exe"; u.downloadUrlMac = "https://example.com/m.pkg";
                editor->showUpdateNotice (u);
                save (*editor, dir.getChildFile (prefix + "update.png"));
            }
            editor->showTab (1);  editor->openAnalyze();  save (*editor, dir.getChildFile (prefix + "analyze.png"));
            editor->openSettings(); save (*editor, dir.getChildFile (prefix + "settings.png"));
            window->clearContentComponent();
            window.reset();

            {
                auto tw = std::make_unique<juce::DocumentWindow> ("Vocalyst Tune", juce::Colours::black, 0);
                auto* te = new vocalyst::TuneEditor (tuneProc);
                tw->setContentOwned (te, true);
                tw->setVisible (true);
                save (*te, dir.getChildFile (prefix + "tuneplugin.png"));
                te->openSettings(); save (*te, dir.getChildFile (prefix + "tuneplugin_settings.png"));
                tw->clearContentComponent();
            }

            auto akWindow = std::make_unique<juce::DocumentWindow> ("Auto Key", juce::Colours::black, 0);
            auto* akEditor = new vocalyst::AutoKeyEditor (ak);
            akWindow->setContentOwned (akEditor, true);
            akWindow->setVisible (true);
            save (*akEditor, dir.getChildFile (prefix + "autokey.png"));
            akWindow->clearContentComponent();
            akWindow.reset();
        }

        settings.setTheme (savedTheme);
        settings.setUiScale (savedScale);
        quit();
    }

    void shutdown() override {}
};

START_JUCE_APPLICATION (ScreenshotApp)

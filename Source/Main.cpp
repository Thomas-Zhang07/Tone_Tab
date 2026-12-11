#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <string>
#include "MainComponent.h"
#include "AppInfo.h"
#include "Text.h"
#include "ui/AmpTheme.h"

#if defined(TONE_TESTS_EMBEDDED)
int runOfflineTests (int argc, char* argv[]);
#endif

namespace
{
    class HostLookAndFeel : public AmpLookAndFeel
    {
    public:
        HostLookAndFeel()
        {
           #if JUCE_WINDOWS
            // 微软雅黑，保证中文显示正常
            setDefaultSansSerifTypefaceName ("Microsoft YaHei UI");
           #endif
        }
    };
}

class LianqinApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String& commandLine) override
    {
        // Keep the designed 1240x800 layout usable on small/high-DPI screens:
        // don't let Windows scale it beyond the available display area.
        if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        {
            const float fit = juce::jmin (display->userArea.getWidth() / 1240.0f,
                                          display->userArea.getHeight() / 800.0f);
            juce::Desktop::getInstance().setGlobalScaleFactor (juce::jlimit (0.75f, 1.0f, fit));
        }

        juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);

       #if defined(TONE_TESTS_EMBEDDED)
        // 离线截图：Tone_Tab.exe --highway <谱子路径> <输出目录>
        // （Windows Smart App Control 会拦第二个未签名的控制台程序，所以塞进主程序里跑）
        if (commandLine.contains ("--highway"))
        {
            auto tokens = juce::StringArray::fromTokens (commandLine, true);
            std::vector<std::string> storage;
            storage.push_back ("Tone_Tab");
            for (auto& t : tokens)
                storage.push_back (t.unquoted().toStdString());

            std::vector<char*> argv;
            for (auto& s : storage)
                argv.push_back (s.data());
            setApplicationReturnValue (runOfflineTests ((int) argv.size(), argv.data()));
            quit();
            return;
        }

        if (commandLine.contains ("--run-tests"))
        {
            auto outDir = juce::File::getCurrentWorkingDirectory().getChildFile ("build").getChildFile ("test-out");
            outDir.createDirectory();
            const auto logFile = outDir.getChildFile ("embedded-tests.log");
            ::freopen (logFile.getFullPathName().toRawUTF8(), "w", stdout);
            ::freopen (logFile.getFullPathName().toRawUTF8(), "a", stderr);

            std::string modelDir = "D:\\NAM\\models";
            std::string outPath = outDir.getFullPathName().toStdString();
            char* args[] = { const_cast<char*> ("Tone_Tab"),
                             const_cast<char*> (modelDir.c_str()),
                             const_cast<char*> (outPath.c_str()), nullptr };
            setApplicationReturnValue (runOfflineTests (3, args));
            quit();
            return;
        }
       #endif

        mainWindow = std::make_unique<MainWindow> (T (AppInfo::name) + TR ("  —  Made by: ", "  —  制作者：") + T (AppInfo::author));

        // Design aid: Tone_Tab.exe --ui-snapshot <folder> saves a PNG of every
        // view into a new time-stamped subfolder, then quits. It never
        // overwrites or removes an existing file.
        if (commandLine.contains ("--ui-snapshot"))
        {
            auto tokens = juce::StringArray::fromTokens (commandLine, true);
            const int at = tokens.indexOf ("--ui-snapshot");
            const auto dir = juce::File::getCurrentWorkingDirectory()
                                 .getChildFile (tokens[at + 1].unquoted())
                                 .getChildFile (juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S"))
                                 .getNonexistentSibling();
            snapshotter = std::make_unique<Snapshotter> (*mainWindow, dir);
        }
    }

    void shutdown() override
    {
        snapshotter = nullptr;
        mainWindow = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow (const juce::String& name)
            : DocumentWindow (name, amp::tolex, DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent(), true);
            setResizable (true, true);
            setResizeLimits (1100, 720, 2400, 1600);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

    // Steps through the views, saving a snapshot of each one.
    class Snapshotter : private juce::Timer
    {
    public:
        Snapshotter (juce::DocumentWindow& w, juce::File folder) : window (w), dir (std::move (folder))
        {
            dir.createDirectory();
            startTimer (1500);
        }

    private:
        void timerCallback() override
        {
            static const char* const names[] = { "tone", "practice", "drums", "record", "stats", "loop" };
            auto* main = dynamic_cast<MainComponent*> (window.getContentComponent());
            if (main == nullptr)
                return;

            if (shown >= 0)
            {
                const auto image = main->createComponentSnapshot (main->getLocalBounds(), true, 1.0f);
                const auto file = dir.getChildFile (juce::String (names[shown]) + ".png");
                if (! file.exists())
                    if (auto out = file.createOutputStream())
                        juce::PNGImageFormat().writeImageToStream (image, *out);
            }

            if (++shown >= 6)
            {
                stopTimer();
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
                return;
            }

            main->setView ((MainComponent::View) shown);
            startTimer (700);
        }

        juce::DocumentWindow& window;
        juce::File dir;
        int shown = -1;
    };

private:
    HostLookAndFeel lookAndFeel;
    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<Snapshotter> snapshotter;
};

START_JUCE_APPLICATION (LianqinApplication)

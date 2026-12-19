// Recursive Mod's own standalone app (JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP): JUCE's standard window, with the
// audio input always open. (JUCE mutes it by default to avoid feedback; this tool makes no sound, and the envelope
// followers need to hear the input.) Its MIDI goes out through the MIDI output chosen in Options > Audio/MIDI
// Settings, and also through the virtual port "Recursive Mod Out" (see PluginProcessor.cpp).
#include <juce_core/system/juce_TargetPlatform.h>

#if JucePlugin_Build_Standalone

// The same headers, in the same order, as JUCE's own standalone client.
#include <juce_audio_plugin_client/detail/juce_CheckSettingMacros.h>
#include <juce_audio_plugin_client/detail/juce_IncludeSystemHeaders.h>
#include <juce_audio_plugin_client/detail/juce_IncludeModuleHeaders.h>
#include <juce_audio_plugin_client/detail/juce_PluginUtilities.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace {
class RmodApp : public juce::JUCEApplication {
 public:
  RmodApp() {
    juce::PropertiesFile::Options options;
    options.applicationName = juce::CharPointer_UTF8(JucePlugin_Name);
    options.filenameSuffix = ".settings";
    options.osxLibrarySubFolder = "Application Support";
   #if JUCE_LINUX || JUCE_BSD
    options.folderName = "~/.config";
   #else
    options.folderName = "";
   #endif
    appProperties.setStorageParameters(options);
  }

  const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }
  const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
  bool moreThanOneInstanceAllowed() override { return true; }
  void anotherInstanceStarted(const juce::String&) override {}

  void initialise(const juce::String&) override {
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) return;
    auto holder = std::make_unique<juce::StandalonePluginHolder>(appProperties.getUserSettings(), false);
    holder->getMuteInputValue().setValue(false);  // no audio comes out, so there is no feedback loop to guard against
    mainWindow = std::make_unique<juce::StandaloneFilterWindow>(
        getApplicationName(),
        juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId),
        std::move(holder));
    mainWindow->setVisible(true);
  }

  void shutdown() override {
    mainWindow = nullptr;
    appProperties.saveIfNeeded();
  }

  void systemRequestedQuit() override {
    if (mainWindow != nullptr) mainWindow->pluginHolder->savePluginState();
    if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
      juce::Timer::callAfterDelay(100, [] {
        if (auto app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit();
      });
    else
      quit();
  }

 private:
  juce::ApplicationProperties appProperties;
  std::unique_ptr<juce::StandaloneFilterWindow> mainWindow;
};
}  // namespace

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new RmodApp(); }

#endif

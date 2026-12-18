#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

#include "nomlib/audio/audio.hpp"
#include "nomlib/graphics/RenderWindow.hpp"
#include "nomlib/system/EventHandler.hpp"
#include "nomlib/system/SDLApp.hpp"
#include "nomlib/system/filesystem.hpp"
#include "nomlib/system/init.hpp"

namespace {

using namespace nom::audio;
using nom::filesystem::path;

class PlaybackApp : public nom::SDLApp
{
public:
  explicit PlaybackApp(nom::EventHandler& events) : events_(events)
  {
    set_event_handler(events_);
  }

  bool on_init() override
  {
    if(!window_.create("nom_aplay", nom::Size2i(480, 270), SDL_WINDOW_SHOWN)) {
      return false;
    }
    window_.update();
    device_ = AudioDeviceLocator::instance();
    if(!device_) return false;
    device_->set_master_volume(1.0f);

    const path directory("Resources/tests/audio/ALAudioTest");
    first_ = load_sample(directory / "4s.wav");
    SoundManager::add_sound((directory / "audio-channel-front-center.wav").native(), false);
    second_ = load_sample(directory / "audio-channel-rear-center.wav");
    return first_ && second_;
  }

  void on_key_down(const nom::Event& ev)
  {
    switch(ev.key.sym)
    {
      default: break;

      // Use inherited SDLApp::on_app_quit() method -- you may also provide
      // your own event handler for this.
      case SDLK_ESCAPE:
      case SDLK_q: this->on_app_quit( ev ); break;
    }
  }

  nom::sint Run() override
  {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto next_tick = start + std::chrono::seconds(1);
    int seconds = 0;
    while(running() && seconds < 16) {
      nom::Event ev;
      this->on_key_down(ev);
      while(events_.poll_event(ev)) {
        if(!running()) return NOM_EXIT_SUCCESS;
      }
      const auto now = Clock::now();
      if(now >= next_tick) {
        ++seconds;
        next_tick += std::chrono::seconds(1);
        if(seconds == 2) device_->play_sound(first_, 1.0f);
        if(seconds == 4) device_->play_sound(second_, 0.15f);
        std::cout << "T " << seconds << '\n' << "E "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count() << '\n';
        device_->update(seconds);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return NOM_EXIT_SUCCESS;
  }

private:
  static Sound* load_sample(const path& file)
  {
    SoundManager::add_sound(file.native(), false);
    Sound* sample = SoundManager::find_sound(file.native());
    if(sample) {
      std::cout << file.native() << ": " << sample->total_bytes() << " bytes, "
                << sample->channels() << " channels, " << sample->frequency() << " Hz\n";
    } else {
      std::cerr << "Could not load sample: " << file.native() << '\n';
    }
    return sample;
  }

  nom::EventHandler& events_;
  nom::RenderWindow window_;
  IAudioDevice* device_ = nullptr;
  Sound* first_ = nullptr;
  Sound* second_ = nullptr;
};

} // namespace

int main(int argc, char* argv[])
{
  const auto result = nom::init(argc, argv, std::cout, std::cerr, nom::InitHints::NO_CHDIR);
  if(result != nom::InitResult::Ready) {
    return result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }
  std::atexit(nom::quit);
  if(!nom::audio::init_audio(32)) {
    std::cerr << "Failed to initialize audio.\n";
    return NOM_EXIT_FAILURE;
  }
  std::atexit(nom::audio::shutdown_audio);
  nom::ConsoleLogger::set_all_priorities(nom::NOM_LOG_PRIORITY_CRITICAL);
  nom::EventHandler events;
  PlaybackApp app(events);
  return app.on_init() ? app.Run() : NOM_EXIT_FAILURE;
}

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

class StreamApp : public nom::SDLApp
{
public:
  explicit StreamApp(nom::EventHandler& events) : events_(events)
  {
    set_event_handler(this->events_);
  }

  bool on_init() override
  {
    if(!this->window_.create("nom_astream", nom::Size2i(480, 270), SDL_WINDOW_SHOWN)) {
      return false;
    }
    this->window_.update();
    const auto file = nom::filesystem::path("Resources/tests/audio/ALAudioTest") /
                      "laura_ff1-s16-mono.ogg";
    SoundManager::add_sound(file.native(), true);
    this->sfx_ = SoundManager::find_sound(file.native());
    Sound* media = this->sfx_;
    this->device_ = AudioDeviceLocator::instance();
    if(!media || !device_) {
      NOM_LOG_CRIT(NOM_LOG_CATEGORY_AUDIO, "Could not start stream:", file.native());
      return false;
    }

    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "total_bytes():", media->total_bytes());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "channels():", media->channels());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "frequency():", media->frequency());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "sample_count():", media->sample_count());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "duration():", media->duration());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "format():", media->format());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "buffer():", media->buffer());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "bitrate():", media->bitrate());
    this->device_->set_master_volume(0.5f);
    this->device_->play_sound(media, 1.0f);
    return true;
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

      case SDLK_UP:
      case SDLK_j: {
        auto gain = this->device_->master_volume();
        gain = gain + 0.10f;
        this->device_->set_master_volume(gain);
        std::cout << "Master volume: " << gain << std::endl;
#if 0
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:", gain);
#endif
      } break;

      case SDLK_DOWN:
      case SDLK_k: {
        auto gain = this->device_->master_volume();
        gain -= 0.10f;
        this->device_->set_master_volume(gain);
        std::cout << "Master volume: " << gain << std::endl;
#if 0
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:", gain);
#endif
      } break;

      case SDLK_LEFT:
      case SDLK_a: {
        auto media = this->sfx_;
        if(media) {
          auto pos = media->position() - 4.0;
          if(pos < 0.0) {
            pos = 0.0;
          }
          media->seek(pos);
          NOM_LOG_DEBUG(NOM, "pos:", pos);
        }
      } break;

      case SDLK_RIGHT:
      case SDLK_s: {
        auto media = this->sfx_;
        if(media) {
          auto pos = media->position() + 4.0;
          if(pos < media->duration()) {
            media->seek(pos);
            NOM_LOG_DEBUG(NOM, "pos:", pos);
          }
        }
      } break;
    }
  }

  nom::sint Run() override
  {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto next_tick = start + std::chrono::seconds(1);
    int seconds = 0;
    while(running() && seconds < 120) {
      nom::Event ev;
      while(events_.poll_event(ev)) {
        this->on_key_down(ev);
        // Polling dispatches SDL_QUIT to SDLApp::on_app_quit().
        if(!running()) return NOM_EXIT_SUCCESS;
      }

      const auto now = Clock::now();
      if(now >= next_tick) {
        ++seconds;
        next_tick += std::chrono::seconds(1);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start);
        NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "T", seconds, "\n");
        NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "E", elapsed.count(), "\n");
        device_->update(seconds);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return NOM_EXIT_SUCCESS;
  }

private:
  nom::audio::Sound* sfx_ = nullptr;
  nom::EventHandler& events_;
  nom::RenderWindow window_;
  IAudioDevice* device_ = nullptr;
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
    NOM_LOG_CRIT(NOM_LOG_CATEGORY_AUDIO, "Failed to init audio subsystem.");
    return NOM_EXIT_FAILURE;
  }
  std::atexit(nom::audio::shutdown_audio);

  nom::EventHandler events;
  StreamApp app(events);
  return app.on_init() ? app.Run() : NOM_EXIT_FAILURE;
}

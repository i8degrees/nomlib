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
    this->device_ = AudioDeviceLocator::instance();
    if(!this->sfx_ || !this->device_) {
      NOM_LOG_CRIT(NOM_LOG_CATEGORY_AUDIO, "Could not start stream:", file.native());
      return false;
    }

    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "total_bytes():", this->sfx_->total_bytes());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "channels():", this->sfx_->channels());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "frequency():", this->sfx_->frequency());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "sample_count():", this->sfx_->sample_count());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "duration():", this->sfx_->duration());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "format():", this->sfx_->format());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "buffer():", this->sfx_->buffer());
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "bitrate():", this->sfx_->bitrate());
    this->device_->set_master_volume(0.5f);
    this->device_->play_sound(this->sfx_, 1.0f);
    return true;
  }

  void on_key_down(const nom::Event& ev)
  {
    if(ev.type != nom::Event::KEY_PRESS) {
      return;
    }

    switch(ev.key.sym)
    {
      default: break;

      // Use inherited SDLApp::on_app_quit() method -- you may also provide
      // your own event handler for this.
      case SDLK_ESCAPE:
      case SDLK_q: this->on_app_quit(ev); break;

      case SDLK_p: {
        const bool shift = (ev.key.mod & KMOD_SHIFT) != 0;
        if(shift && this->sfx_) {
          const auto state = this->device_->playback_state(this->sfx_);
          if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
            this->device_->play_sound(this->sfx_, 1.0f);
          }
          auto pos = this->sfx_->duration() - 1.0;
          if(pos < 0.0) {
            pos = 0.0;
          }
          this->device_->seek_sound(this->sfx_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
        }
      } break;

      case SDLK_n: {
        const bool shift = (ev.key.mod & KMOD_SHIFT) != 0;
        if(shift && this->sfx_) {
          const auto state = this->device_->playback_state(this->sfx_);
          if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
            this->device_->play_sound(this->sfx_, 1.0f);
          }
          const auto pos = 0.0;
          this->device_->seek_sound(this->sfx_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
        }
      } break;

      case SDLK_k: {
        if(!this->device_ || !this->sfx_) {
          break;
        }

        const auto state = this->device_->playback_state(this->sfx_);
        if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
          this->device_->play_sound(this->sfx_, 1.0f);
          this->device_->seek_sound(this->sfx_, 0.0);
        } else if(state == SOURCE_STATE_PAUSED) {
          this->device_->set_playback_state(this->sfx_, SOURCE_STATE_PLAYING);
        } else {
          this->device_->pause(this->sfx_);
        }

        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback paused:",
          this->device_->paused(this->sfx_));
      } break;

      case SDLK_m: {
        this->device_->muted() ? this->device_->unmute() :
          this->device_->mute();

        auto muted = this->device_->muted();
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:",
          this->device_->master_volume(), " ", "[m]:", muted );
      } break;

      case SDLK_UP: {
        const auto gain = this->device_->master_volume() + 0.10f;
        this->device_->set_master_volume(gain);
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:",
          this->device_->master_volume());
      } break;

      case SDLK_DOWN: {
        const auto gain = this->device_->master_volume() - 0.10f;
        this->device_->set_master_volume(gain);
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:",
          this->device_->master_volume());
      } break;

      case SDLK_LEFT:
      case SDLK_j: {
        if(this->sfx_) {
          auto pos = this->device_->playback_position(this->sfx_) - 4.0;
          if(pos < 0.0) {
            pos = 0.0;
          }
          this->device_->seek_sound(this->sfx_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:",
            pos);
        }
      } break;

      case SDLK_RIGHT:
      case SDLK_l: {
        if(this->sfx_) {
          const auto pos = this->device_->playback_position(this->sfx_) + 4.0;
          if(pos < this->sfx_->duration()) {
            this->device_->seek_sound(this->sfx_, pos);
            NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:",
              pos);
          }
        }
      } break;
    }
  }

  nom::sint Run() override
  {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto last_update = start;
    auto next_tick = start + std::chrono::seconds(1);
    int seconds = 0;

    while(this->running()) {
      nom::Event ev;
      while(this->events_.poll_event(ev)) {
        if(ev.type == nom::Event::KEY_PRESS) {
          this->on_key_down(ev);
        } else if(ev.type == nom::Event::WINDOW_EVENT) {
          if(ev.window.event == nom::WindowEvent::EXPOSED ||
             ev.window.event == nom::WindowEvent::RESIZED ||
             ev.window.event == nom::WindowEvent::RESTORED) {
            this->window_.update();
          }
        }
        // Polling dispatches SDL_QUIT to SDLApp::on_app_quit().
        if(!this->running()) return NOM_EXIT_SUCCESS;
      }

      const auto now = Clock::now();
      const auto delta = std::chrono::duration<nom::real32>(now - last_update).count();
      if(delta >= 0.05f) {
        last_update = now;
        this->device_->update(delta);
      }

      if(now >= next_tick) {
        ++seconds;
        next_tick += std::chrono::seconds(1);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start);
        NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "T", seconds);
        NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "E", elapsed.count());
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
  const auto result = nom::init(argc, argv, std::cout, std::cerr,
    nom::InitHints::NO_CHDIR);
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

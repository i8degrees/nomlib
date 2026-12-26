#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#include "nomlib/audio/audio.hpp"
#include "nomlib/graphics/RenderWindow.hpp"
#include "nomlib/system/EventHandler.hpp"
#include "nomlib/system/SDLApp.hpp"
#include "nomlib/system/filesystem.hpp"
#include "nomlib/system/init.hpp"

namespace {

using namespace nom::audio;

void print_usage(std::ostream& out)
{
  out << "\nUsage: nom_astream [nomlib options] [path/file.ogg]\n"
         "Controls:\n"
         "  k                 Toggle pause / resume (or replay after EOF)\n"
         "  m                 Toggle mute\n"
         "  UP / DOWN         Adjust master volume (+/- 0.10)\n"
         "  LEFT / j          Seek backward 4 seconds\n"
         "  RIGHT / l         Seek forward 4 seconds\n"
         "  Shift+N           Jump to start of track\n"
         "  Shift+P           Jump near end of track\n"
         "  q / ESC           Quit\n";
}

bool parse_track_argument(int argc, char* argv[],
                          nom::filesystem::path& track_path,
                          std::ostream& err)
{
  bool has_track = false;
  bool positional_only = false;

  for(int idx = 1; idx < argc; ++idx) {
    const char* arg = argv[idx];
    if(arg == nullptr) {
      continue;
    }

    if(!positional_only) {
      if(std::strcmp(arg, "--") == 0) {
        positional_only = true;
        continue;
      }
      // Skip options already consumed by nom::init().
      if(std::strcmp(arg, "--priority") == 0 ||
         std::strcmp(arg, "--ratelimit") == 0) {
        ++idx;
        continue;
      }
      if(std::strncmp(arg, "--priority=", 11) == 0 ||
         std::strncmp(arg, "--ratelimit=", 12) == 0 ||
         std::strcmp(arg, "--no-ratelimit") == 0) {
        continue;
      }
      if(arg[0] == '-' && arg[1] != '\0') {
        err << "Unknown option: " << arg << '\n';
        print_usage(err);
        return false;
      }
    }

    if(has_track) {
      err << "Unexpected extra argument: " << arg << '\n';
      print_usage(err);
      return false;
    }

    track_path = nom::filesystem::path(arg);
    has_track = true;
  }

  if(!has_track) {
    track_path = nom::filesystem::path("Resources/tests/audio/ALAudioTest") /
                 "laura_ff1-s16-mono.ogg";
  }

  return true;
}

class StreamApp : public nom::SDLApp
{
public:
  StreamApp(nom::EventHandler& events, const nom::filesystem::path& file)
    : file_(file), events_(events)
  {
    set_event_handler(this->events_);
  }

  bool on_init() override
  {
    std::string title = "nom_astream";
    if(this->file_.has_filename()) {
      title += " - " + this->file_.filename().string();
    }
    if(!this->window_.create(title, nom::Size2i(480, 270), SDL_WINDOW_SHOWN)) {
      return false;
    }
    this->window_.update();
    SoundManager::add_sound(this->file_.native(), true);
    this->sfx_ = SoundManager::find_sound(this->file_.native());
    this->device_ = AudioDeviceLocator::instance();
    if(!this->sfx_ || !this->device_ || this->sfx_->duration() <= 0.0 ||
       this->sfx_->channels() <= 0) {
      NOM_LOG_CRIT(NOM_LOG_CATEGORY_AUDIO, "Could not start stream:",
                   this->file_.native());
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
  nom::filesystem::path file_;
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
    if(result == nom::InitResult::Help) {
      print_usage(std::cout);
    }
    return result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }

  nom::filesystem::path track_path;
  if(!parse_track_argument(argc, argv, track_path, std::cerr)) {
    return NOM_EXIT_FAILURE;
  }

  if(!nom::filesystem::is_regular_file(track_path)) {
    std::cerr << "Audio file not found: " << track_path.native() << '\n';
    return NOM_EXIT_FAILURE;
  }

  std::atexit(nom::quit);
  if(!nom::audio::init_audio(32)) {
    NOM_LOG_CRIT(NOM_LOG_CATEGORY_AUDIO, "Failed to init audio subsystem.");
    return NOM_EXIT_FAILURE;
  }
  std::atexit(nom::audio::shutdown_audio);

  nom::EventHandler events;
  StreamApp app(events, track_path);
  return app.on_init() ? app.Run() : NOM_EXIT_FAILURE;
}

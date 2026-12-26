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
using nom::filesystem::path;

void print_usage(std::ostream& out)
{
  out << "\nUsage: nom_aplay [nomlib options] [path/file.wav]\n"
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

bool parse_arguments(int argc, char* argv[], path& sample_path,
                     bool& has_custom_sample, bool& has_priority_flag,
                     std::ostream& err)
{
  has_custom_sample = false;
  has_priority_flag = false;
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
      if(std::strcmp(arg, "--priority") == 0) {
        has_priority_flag = true;
        ++idx;
        continue;
      }
      if(std::strncmp(arg, "--priority=", 11) == 0) {
        has_priority_flag = true;
        continue;
      }
      if(std::strcmp(arg, "--ratelimit") == 0) {
        ++idx;
        continue;
      }
      if(std::strncmp(arg, "--ratelimit=", 12) == 0 ||
         std::strcmp(arg, "--no-ratelimit") == 0) {
        continue;
      }
      if(arg[0] == '-' && arg[1] != '\0') {
        err << "Unknown option: " << arg << '\n';
        print_usage(err);
        return false;
      }
    }

    if(has_custom_sample) {
      err << "Unexpected extra argument: " << arg << '\n';
      print_usage(err);
      return false;
    }

    sample_path = path(arg);
    has_custom_sample = true;
  }

  return true;
}

class PlaybackApp : public nom::SDLApp
{
public:
  PlaybackApp(nom::EventHandler& events, const path& custom_file,
              bool has_custom_file)
    : custom_file_(custom_file),
      has_custom_file_(has_custom_file),
      events_(events)
  {
    set_event_handler(this->events_);
  }

  bool on_init() override
  {
    std::string title = "nom_aplay";
    if(this->has_custom_file_ && this->custom_file_.has_filename()) {
      title += " - " + this->custom_file_.filename().string();
    }
    if(!this->window_.create(title, nom::Size2i(480, 270), SDL_WINDOW_SHOWN)) {
      return false;
    }
    this->window_.update();
    this->device_ = AudioDeviceLocator::instance();
    if(!this->device_) return false;
    this->device_->set_master_volume(1.0f);

    if(this->has_custom_file_) {
      this->first_ = load_sample(this->custom_file_);
      if(!this->first_) {
        return false;
      }
      this->device_->play_sound(this->first_, 1.0f);
      return true;
    }

    const path directory("Resources/tests/audio/ALAudioTest");
    this->first_ = load_sample(directory / "4s.wav");
    SoundManager::add_sound((directory / "audio-channel-front-center.wav").native(), false);
    this->second_ = load_sample(directory / "audio-channel-rear-center.wav");
    return this->first_ && this->second_;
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
        if(shift && this->first_) {
          const auto state = this->device_->playback_state(this->first_);
          if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
            this->device_->play_sound(this->first_, 1.0f);
          }
          auto pos = this->first_->duration() - 1.0;
          if(pos < 0.0) {
            pos = 0.0;
          }
          this->device_->seek_sound(this->first_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
        }
      } break;

      case SDLK_n: {
        const bool shift = (ev.key.mod & KMOD_SHIFT) != 0;
        if(shift && this->first_) {
          const auto state = this->device_->playback_state(this->first_);
          if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
            this->device_->play_sound(this->first_, 1.0f);
          }
          const auto pos = 0.0;
          this->device_->seek_sound(this->first_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
        }
      } break;

      case SDLK_k: {
        if(!this->device_ || !this->first_) {
          break;
        }
        const auto state = this->device_->playback_state(this->first_);
        if(state == SOURCE_STATE_INITIAL || state == SOURCE_STATE_STOPPED) {
          this->device_->play_sound(this->first_, 1.0f);
          this->device_->seek_sound(this->first_, 0.0);
        } else if(state == SOURCE_STATE_PAUSED) {
          this->device_->set_playback_state(this->first_, SOURCE_STATE_PLAYING);
        } else {
          this->device_->pause(this->first_);
        }
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback paused:",
                     this->device_->paused(this->first_));
      } break;

      case SDLK_m: {
        this->device_->muted() ? this->device_->unmute()
                               : this->device_->mute();
        NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Master volume:",
                     this->device_->master_volume(), " ", "[m]:",
                     this->device_->muted());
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
        if(this->first_) {
          auto pos = this->device_->playback_position(this->first_) - 4.0;
          if(pos < 0.0) {
            pos = 0.0;
          }
          this->device_->seek_sound(this->first_, pos);
          NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
        }
      } break;

      case SDLK_RIGHT:
      case SDLK_l: {
        if(this->first_) {
          const auto pos = this->device_->playback_position(this->first_) + 4.0;
          if(pos < this->first_->duration()) {
            this->device_->seek_sound(this->first_, pos);
            NOM_LOG_INFO(NOM_LOG_CATEGORY_AUDIO, "Playback position:", pos);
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

    while(this->running() && (this->has_custom_file_ || seconds < 16)) {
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
        if(!this->running()) return NOM_EXIT_SUCCESS;
      }

      const auto now = Clock::now();
      const auto delta =
        std::chrono::duration<nom::real32>(now - last_update).count();
      if(delta >= 0.05f) {
        last_update = now;
        this->device_->update(delta);
      }

      if(now >= next_tick) {
        ++seconds;
        next_tick += std::chrono::seconds(1);
        if(!this->has_custom_file_) {
          if(seconds == 2) this->device_->play_sound(this->first_, 1.0f);
          if(seconds == 4) this->device_->play_sound(this->second_, 0.15f);
        }
        std::cout << "T " << seconds << '\n' << "E "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count() << '\n';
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
    if(sample && sample->total_bytes() > 0 && sample->channels() > 0 &&
       sample->frequency() > 0.0f) {
      std::cout << file.native() << ": " << sample->total_bytes() << " bytes, "
                << sample->channels() << " channels, " << sample->frequency() << " Hz\n";
      return sample;
    }

    std::cerr << "Could not load sample: " << file.native() << '\n';
    return nullptr;
  }

  path custom_file_;
  bool has_custom_file_ = false;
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
    if(result == nom::InitResult::Help) {
      print_usage(std::cout);
    }
    return result == nom::InitResult::Error ? NOM_EXIT_FAILURE : NOM_EXIT_SUCCESS;
  }

  path sample_path;
  bool has_custom_sample = false;
  bool has_priority_flag = false;
  if(!parse_arguments(argc, argv, sample_path, has_custom_sample,
                      has_priority_flag, std::cerr)) {
    return NOM_EXIT_FAILURE;
  }

  if(has_custom_sample && !nom::filesystem::is_regular_file(sample_path)) {
    std::cerr << "Audio file not found: " << sample_path.native() << '\n';
    return NOM_EXIT_FAILURE;
  }

  std::atexit(nom::quit);
  if(!nom::audio::init_audio(32)) {
    std::cerr << "Failed to initialize audio.\n";
    return NOM_EXIT_FAILURE;
  }
  std::atexit(nom::audio::shutdown_audio);

  if(!has_priority_flag) {
    nom::ConsoleLogger::set_all_priorities(nom::NOM_LOG_PRIORITY_CRITICAL);
  }

  nom::EventHandler events;
  PlaybackApp app(events, sample_path, has_custom_sample);
  return app.on_init() ? app.Run() : NOM_EXIT_FAILURE;
}

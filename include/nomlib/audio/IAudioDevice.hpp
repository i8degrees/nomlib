#pragma once

#include "export.hpp"
#include "nomlib/types.hpp"
#include "nomlib/math/Matrix.hpp"
#include "nomlib/audio/ISoundSource.hpp"

namespace nom {
namespace audio {

//class RenderWindow;
class Sound;

// Pure abstract interface class
// ?? Rename to IAudioDriver
class NOM_EXPORT IAudioDevice
{
  public:
    virtual ~IAudioDevice() {}

    virtual void release() = 0;

    virtual void update(nom::real32 delta) = 0;

    virtual void add_source(ISoundSource* node) = 0;
    virtual void play_sound(Sound* s) = 0;
    virtual void play_sound(Sound* s, const nom::Point3f& pos) = 0;
    virtual void play_sound(Sound* s, SoundPriority p) = 0;
    virtual void play_sound(Sound* s, nom::real32 gain) = 0;

    virtual Matrix4& listener() { return this->listener_; }
    virtual void set_listener(const Matrix4& node) { this->listener_ = node; }
    virtual nom::real32 master_volume() const = 0;
    virtual void set_master_volume(nom::real32 gain) = 0;
    virtual bool muted() const { return false; }
    virtual void mute() {}
    virtual void unmute() {}
    virtual nom::real64 playback_position(Sound* s) const { (void)s; return 0.0; }
    virtual void seek_sound(Sound* s, nom::real64 pos) { (void)s; (void)pos; }
    virtual nom::uint32 playback_state(nom::audio::Sound* s) const { (void)s; return SOURCE_STATE_INITIAL; }
    virtual void set_playback_state(nom::audio::Sound* s, nom::uint32 state) { (void)s; (void)state; }
    virtual bool paused(nom::audio::Sound* s) const { (void)s; return false; }
    virtual void pause(nom::audio::Sound* s) { (void)s; }

  protected:
    IAudioDevice() {}

  private:
    Matrix4 listener_;
};

} // namespace audio
} // namespace nom

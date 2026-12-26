#pragma once

#include "export.hpp"
#include "nomlib/types.hpp"
#include "nomlib/audio/SoundFile.hpp"
#include "nomlib/math/Matrix.hpp"
#include "nomlib/audio/IAudioDevice.hpp"
#include "nomlib/audio/ALAudioContext.hpp"
#include "nomlib/audio/ISoundSource.hpp"
#include "nomlib/audio/AL/OpenAL.hpp"

#include <vector>

class Matrix4;

namespace nom {
namespace audio {

// Forward declarations
class ISoundSource;
class Sound;
struct OALSource;
//class RenderWindow;

using SoundSourceIterator = std::vector<ISoundSource*>::iterator;

// SoundSystem impl
class NOM_EXPORT ALAudioRenderer: public IAudioDevice
{
  public:
    // Default constructor
    ALAudioRenderer();
    ALAudioRenderer(nom::uint32 channels);

    virtual ~ALAudioRenderer();
    virtual void release() override;

    // used by ALAudioSource::update
    // audio sources attached by this method are part of the emitters
    // container (managed by this class)
    // (see ALAudioRenderer::update).
    virtual void add_source(ISoundSource* node) override;

    // audio sources attached by this method are part of the temporary
    // emitters container (managed by this class).
    virtual void play_sound(Sound* s) override;

    // audio sources attached by this method are part of the temporary
    // emitters container (managed by this class).
    virtual void play_sound(Sound* s, const nom::Point3f& pos) override;

    // audio sources attached by this method are part of the temporary
    // emitters container (managed by this class).
    virtual void play_sound(Sound* s, SoundPriority p) override;

    // audio sources attached by this method are part of the temporary
    // emitters container (managed by this class).
    virtual void play_sound(Sound* s, nom::real32 gain) override;

    //virtual void set_listener(const Matrix4& node) override;

    // responsible for updating emitters && temporary emitters and must be
    // called inside the main game loop
    virtual void update(nom::real32 delta) override;

    // Return a free source (from the number of channels specified at init)
    OALSource* source();

    virtual nom::real32 master_volume() const override;
    virtual void set_master_volume(nom::real32 gain) override;
    virtual bool muted() const override;
    virtual void mute() override;
    virtual void unmute() override;
    virtual nom::real64 playback_position(nom::audio::Sound* s) const override;
    virtual void seek_sound(nom::audio::Sound* s, nom::real64 pos) override;
    virtual nom::uint32 playback_state(nom::audio::Sound* s) const override;
    virtual void set_playback_state(nom::audio::Sound* s, nom::uint32 state) override;
    virtual bool paused(nom::audio::Sound* s) const override;
    virtual void pause(nom::audio::Sound* s) override;


  private:
    //void init_audio(int32 channels);
    void initialize(nom::uint32 channels);
    void update_listener();
    //void update_temps(real32 delta);
    //void update_internal(real32 delta);
    void cull_nodes();
    void detach_sources(SoundSourceIterator from, SoundSourceIterator to);
    void attach_sources(SoundSourceIterator from, SoundSourceIterator to);

    // Relocate to ALAudioContext or IAudioContext?
    Matrix4 listener_;
    // OpenAL audio sources that are in use -- this can be greater than the
    // number of channels specified at init time
    std::vector<OALSource*> sources_;
    // container for audio source emitters that are expected to be around for
    // some time, i.e.: streaming sources.
    std::vector<ISoundSource*> emitters_;
    // container for audio source emitters that are not expected to be around
    // but for a brief time.
    std::vector<ISoundSource*> temporary_emitters_;

    // nom::real32 saved_gain_;

    ALCdevice* impl_;
    ALAudioContext* ctx_;
};

NOM_EXPORT bool extension_available(const char* key);
NOM_EXPORT int /*ALenum*/ enum_available(const char* key);
NOM_EXPORT void* device_function(const ALCchar* fn);

// Convert from nomlib's native AudioFormat enumeration to
// the equivalent OpenAL format.
//
// AudioFormat -> AL_FORMAT_XXX
// num_channels == 1 == AL_FORMAT_MONO
// num_channels == 2 == AUDIO_FORMAT_AL_FORMAT_STEREO
// ...
// ?? Rename to openal_format
NOM_EXPORT ALenum channel_format(nom::uint32 num_channels, nom::audio::AudioFormat channel_format);

// Convert from nomlib's native AudioCaps enumeration to
// the equivalent OpenAL format.
//
// CAPS_FORMAT_MONO_S8 -> AL_FORMAT_MONO8
//
//ALenum channel_format(uint32 num_channels, AudioCaps channel_format);

} // namespace audio
} // namespace nom

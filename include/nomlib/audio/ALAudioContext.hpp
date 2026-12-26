#pragma once

#include "export.hpp"
#include "nomlib/types.hpp"
#include "nomlib/audio/AL/OpenAL.hpp"
#include "nomlib/audio/IAudioContext.hpp"

namespace nom {
namespace audio {

class NOM_EXPORT ALAudioContext: public IAudioContext
{
  public:
    ALAudioContext();
    ALAudioContext(ALCdevice* dev);

    virtual ~ALAudioContext();

    ALCcontext* context() const;
    void set_context(ALCdevice* dev);

    // Shutdown our OpenAL context
    virtual void release() override;

    virtual void resume() override; // unwind (begin)
    virtual void pause() override; // suspsned
    virtual bool connected() override; // ALC_CONNECTED extension
    virtual bool valid() override; // ctx_ != nullptr

    virtual nom::real32 master_volume() const override;
    virtual void set_master_volume(nom::real32 gain) override;

    virtual bool muted() const override;
    virtual void mute() override;
    virtual void unmute() override;

    virtual void update(nom::real32 delta) override;
    //virtual void render(nom::real32 delta) override;
  private:
    ALCdevice* device() const;

    void initialize(ALCdevice* dev);

    ALCcontext* ctx_;
};

NOM_EXPORT bool context_extension(const char* key, ALCdevice* target);
NOM_EXPORT int /*ALenum*/ enum_available(const char* key);
NOM_EXPORT void* context_function(ALCdevice* target, const ALCchar* fn);

} // namespace audio
} // namespace nom

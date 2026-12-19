

#include "nomlib/audio/AudioDeviceLocator.hpp"
#include "nomlib/audio/IAudioDevice.hpp" // IAudioRenderer
#include "nomlib/audio/ALAudioRenderer.hpp"
#include "nomlib/audio/ALAudioContext.hpp"

// Private forward declarations
class IAudioRenderer;

using namespace nom;
using namespace nom::audio;

namespace nom {
namespace audio {

// Static initializations
ptr_renderer AudioDeviceLocator::audio_ = nullptr;

AudioDeviceLocator::~AudioDeviceLocator()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);

  AudioDeviceLocator::release();
}

// static
bool AudioDeviceLocator::initialized()
{
  return AudioDeviceLocator::audio_ != nullptr;
}

// static
void AudioDeviceLocator::release()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);

  delete AudioDeviceLocator::audio_;
  AudioDeviceLocator::audio_ = nullptr;
}

// static
void AudioDeviceLocator::initialize()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);
  AudioDeviceLocator::audio_ = create_audio_renderer(128);
}

// static
ptr_renderer AudioDeviceLocator::instance() {
  if(AudioDeviceLocator::audio_ == nullptr) {
    AudioDeviceLocator::initialize();
  }

  return AudioDeviceLocator::audio_;
}

#if 0
ptr_ctx AudioDeviceLocator::context() {
  if(AudioDeviceLocator::audio_ == nullptr) {
    AudioDeviceLocator::initialize();
  }

  return AudioDeviceLocator::audio_->context();
}
#endif

// static
void AudioDeviceLocator::setup_provider(ptr_renderer service)
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);

  if(service == nullptr) {
    AudioDeviceLocator::initialize();
  }

  AudioDeviceLocator::audio_ = service;
}

// private function
ptr_renderer create_audio_renderer(uint32 channels)
{
  return(new ALAudioRenderer(channels));
}

} // namespace audio
} // namespace nom

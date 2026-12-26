
#include "nomlib/audio/init.hpp"
#include "nomlib/audio/ALAudioRenderer.hpp"
#include "nomlib/audio/AudioDeviceLocator.hpp"
#include "nomlib/audio/SoundManager.hpp"

#include <iostream>

using namespace nom;

namespace nom {
namespace audio {

bool init_audio(uint32 channels)
{
  auto dev = new ALAudioRenderer(channels);
  if(dev == nullptr) {
    std::cerr << "Failed to allocate memory for audio system." << std::endl;
    return false;
  }

  AudioDeviceLocator::setup_provider(dev);
  return true;
}

void shutdown_audio()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);
  // 1. Detach and delete OpenAL sources while both the OpenAL context and
  //    managed Sound objects are still alive.
  if(AudioDeviceLocator::initialized()) {
    AudioDeviceLocator::instance()->release();
  }
  // 2. Delete cached Sound objects (and their OpenAL buffers) while the
  //    OpenAL context and device are still current.
  SoundManager::free_sounds();
  // 3. Destroy the OpenAL context and close the audio device.
  AudioDeviceLocator::release();
}

#if defined(EXPERIMENTAL)
bool init_audio_input(uint32 channels)
{
  auto dev = new ALAudioRenderer();
}
#endif

} // namespace audio
} // namespace nom

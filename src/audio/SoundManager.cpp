
#include "nomlib/audio/AL/OpenAL.hpp"
#include "nomlib/audio/SoundManager.hpp"
#include "nomlib/audio/Sound.hpp"
#include "nomlib/audio/StreamSound.hpp"
#if defined(NOM_USE_LIBOGG)
  #include "nomlib/audio/OggSound.hpp"
#else
  #include "nomlib/audio/StreamSound.hpp"
#endif

#include <map>

using namespace std;
using namespace nom;
// using namespace nom::priv;

using SoundIterator = std::map<std::string, nom::audio::Sound*>::iterator;

namespace nom {
namespace audio {

// static
std::map<std::string, Sound*> SoundManager::sounds;

// static
void SoundManager::add_sound(const std::string& name, bool streaming) {
  Sound *s = SoundManager::find_sound(name);

  if(!s) {
    //std::string extension = name.substr(name.length()-3,3);

    if(streaming == false) {
      s = new Sound();
      if(!s->open(name)) {
        delete s;
        return;
      }

      AL_CLEAR_ERR();
      AL_CHECK_ERR(alGenBuffers(1, &s->buffer()));
      NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO,
                      "SoundManager::add_sound(", s->buffer(),
                      ") - Creating a new Sound with the name of ", name);

      AL_CLEAR_ERR();
      AL_CHECK_ERR(alBufferData(s->buffer(), s->format(), s->data(),
        s->total_bytes(), (ALsizei)s->frequency()));
    } else if(streaming == true) {
#if defined(NOM_USE_LIBOGG)
      OggSound* stream = new OggSound();
#else
      StreamSound* stream = new StreamSound();
#endif
      if(!stream->open(name)) {
        delete stream;
        return;
      }

      NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO,
                      "SoundManager::add_sound(", stream->buffer(),
                      ") - Creating a new streaming Sound with the name of ",
                      name);
      s = stream;
    }

    sounds.insert(std::make_pair(name, s));
  } else {
    NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO,
                    "SoundManager::add_sound() - The sound ", name,
                    " to be added already exists (cached)");
  }
}

// static
Sound* SoundManager::find_sound(const std::string& name) {
  SoundIterator s = sounds.find(name);
  return (s != sounds.end() ? s->second : NULL);
}

// static
void SoundManager::remove_sound(const std::string& name) {
  SoundIterator s = sounds.find(name);
  if(s != sounds.end()) {
    NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO, "Removing sound ", name,
                    " from the cache...");
    Sound* sound = s->second;
    sounds.erase(s);
    delete sound;
  }
}

// static
void SoundManager::free_sounds() {
  NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO, "SoundManager::free_sounds()");

  for(SoundIterator i = sounds.begin(); i != sounds.end(); ) {
    NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "Goodbye ",
                  i->second->filename_);
    Sound* sound = i->second;
    i = sounds.erase(i);
    delete sound;
  }
}

} // namespace audio
} // namespace nom

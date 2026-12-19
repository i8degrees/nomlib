#include "nomlib/audio/StreamSound.hpp"
#include "nomlib/audio/libsndfile/SoundFileReader.hpp"

// Private dependency
#include "nomlib/audio/AL/OpenAL.hpp"

using namespace nom;
using namespace nom::audio;

namespace nom {
namespace audio {

StreamSound::StreamSound()
{
  NOM_LOG_TRACE(NOM_LOG_CATEGORY_AUDIO, nom::LogPriority::NOM_LOG_PRIORITY_DEBUG);

  this->streaming_ = true;
}

StreamSound::~StreamSound()
{
  NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "StreamSound::~StreamSound(",
                this->filename_, ")");

  this->close();
  NOM_DELETE_PTR(this->fp_);
}

void StreamSound::close()
{
  NOM_ASSERT(this->fp_ != nullptr);

  this->fp_->close();
}

StreamSound::StreamSound(const std::string& filename)
{
  NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO, "StreamSound::StreamSound(", filename, ")");
  this->open(filename);
}

bool StreamSound::open(const std::string& filename)
{
  NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO, "StreamSound::open(", filename, ")");
  if(this->fp_ != nullptr) {
    this->fp_->close();
    NOM_DELETE_PTR(this->fp_);
  }
  this->fp_ = new SoundFileReader();

  NOM_ASSERT(this->fp_ != nullptr);
  if(this->fp_ == nullptr) {
    // TODO(JEFF): Handle out of memory allocation error
    return false;
  }

  this->filename_ = filename;
  this->streaming_ = true;
  this->init(filename);
  return true;
}

// not impl
StreamSound::StreamSound(int16* samples, uint32 format, int channels)
{
  this->streaming_ = true;
  this->init(samples, format, channels);
}

real64 StreamSound::stream(uint32 buffer, real64 pos)
{
  NOM_ASSERT(this->fp_ != nullptr);
  if(this->fp_ == nullptr) {
    return 0.0;
  }

  // 'pos' is seconds remaining until EOF, flowing from duration() down to
  // zero. We rely on the file cursor advancing sequentially across calls;
  // explicit seeking is not needed for the engine's linear streaming model.
  NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "StreamSound::stream(", buffer,
                ", ", pos, ")");

  int16* pcmData = this->data();
  size_type frames_buffered = 0;
  size_type bytes_buffered = 0;

  // Fill one BUFFERLENGTH byte chunk (matching the old OggSound chunk size).
  const size_type bytes_per_frame = this->channels() * sizeof(int16);
  while(bytes_buffered < BUFFERLENGTH) {
    size_type bytes_remaining = BUFFERLENGTH - bytes_buffered;
    size_type frames_remaining = bytes_remaining / bytes_per_frame;
    if(frames_remaining == 0) {
      break;
    }

    int64 read_result = this->fp_->read(
      pcmData + (frames_buffered * this->channels()), AUDIO_FORMAT_S16,
      static_cast<int64>(frames_remaining));

    if(read_result > 0) {
      frames_buffered += static_cast<size_type>(read_result);
      bytes_buffered = frames_buffered * bytes_per_frame;
    } else if(read_result == 0) {
      NOM_LOG_VERBOSE(NOM_LOG_CATEGORY_AUDIO, "read result was zero");
      break; // EOF
    } else {
      std::cerr << "ERROR: stream decoding failure" << std::endl;
      return 0.0;
    }
  }

  if(frames_buffered == 0) {
    return 0.0;
  }

  // alBufferData expects the size in bytes.
  alBufferData(buffer, this->format(), pcmData,
    static_cast<ALsizei>(bytes_buffered), this->frequency());

  NOM_LOG_DEBUG(NOM_LOG_CATEGORY_AUDIO, "read frames: ",
                (real32)frames_buffered);

  // bitrate() is the *compressed* rate for Vorbis/MP3, so derive the chunk
  // duration from the decoded PCM frame count and sample rate.
  if(this->frequency() <= 0.0f) {
    return 0.0;
  }

  // Return the duration of the buffered audio (seconds).
  return static_cast<real64>(frames_buffered) / this->frequency();
}

real64 StreamSound::position()
{
  if(this->fp_ == nullptr || this->frequency() <= 0.0f) {
    return 0.0;
  }

  int64 frame = this->fp_->seek(0, SEEK_CUR);
  return frame >= 0 ? static_cast<real64>(frame) / this->frequency() : 0.0;
}

void StreamSound::seek(real64 pos)
{
  if(this->fp_ == nullptr || this->frequency() <= 0.0f) {
    return;
  }

  if(pos >= 0.0 && pos < this->duration()) {
    int64 frame = static_cast<int64>(pos * this->frequency());
    this->fp_->seek(frame, SEEK_SET);
  }
}

// Private scope - member methods

void StreamSound::init(const std::string& filename)
{
  super::init(filename);

  delete[] this->samples_;
  this->samples_ = new int16[BUFFERLENGTH * this->channels() * sizeof(int16)];
  // this->fp_->read(this->samples_, AUDIO_FORMAT_S16, (BUFFERLENGTH*2));
}

void StreamSound::init(int16* samples, uint32 format, int channels)
{
  super::init(samples, format, channels);
}

} // namespace audio
} // namespace nom

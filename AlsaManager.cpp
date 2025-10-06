#include "AlsaManager.hpp"
#include "SpdlogManager.hpp"

// Constructor: Initialize ALSA PCM handle
AlsaAudio::AlsaAudio(const std::string &device, snd_pcm_stream_t stream)
    : handle_(nullptr), currentRate_(0), currentFormat_(SND_PCM_FORMAT_UNKNOWN),
      currentChannels_(0) {
  int err;
  if ((err = snd_pcm_open(&handle_, device.c_str(), stream, 0)) < 0) {
    throw std::runtime_error("Cannot open PCM device: " +
                             std::string(snd_strerror(err)));
  }
}

// Destructor: Clean up
AlsaAudio::~AlsaAudio() {
  if (handle_) {
    snd_pcm_drain(handle_);
    snd_pcm_close(handle_);
  }
}

template <typename T>
void AlsaAudio::playBuffer(T *buffer, size_t frames, unsigned int sampleRate,
                           snd_pcm_format_t format, unsigned int channels) {
  if (!handle_) {
    throw std::runtime_error("PCM handle not initialized");
  }

  // Check if format is supported
  if (!isFormatSupported(format)) {
    throw std::runtime_error("Unsupported PCM format");
  }

  // Reconfigure if sample rate, format, or channels changed
  if (sampleRate != currentRate_ || format != currentFormat_ ||
      channels != currentChannels_) {
    configure(sampleRate, format, channels);
    currentRate_ = sampleRate;
    currentFormat_ = format;
    currentChannels_ = channels;
  }

  // Prepare the interface
  int err;
  if ((err = snd_pcm_prepare(handle_)) < 0) {
    throw std::runtime_error("Cannot prepare PCM: " +
                             std::string(snd_strerror(err)));
  }

  // Write buffer (type T must match format, e.g., int8_t for S8, int16_t for
  // S16_LE)
  snd_pcm_sframes_t written = snd_pcm_writei(handle_, buffer, frames);
  if (written < 0) {
    if (written == -EPIPE) { // Underrun
      spdlog::warn("Underrun occurred, attempting recovery...");
      snd_pcm_prepare(handle_);
      // Retry the write after recovery
      written = snd_pcm_writei(handle_, buffer, frames);
      if (written < 0) {
        throw std::runtime_error("Write failed after underrun recovery: " +
                                 std::string(snd_strerror(written)));
      }
    } else {
      throw std::runtime_error("Write failed: " +
                               std::string(snd_strerror(written)));
    }
  }

  if (written != static_cast<snd_pcm_sframes_t>(frames)) {
    spdlog::warn("Short write: {} frames instead of {}", written, frames);
    // This is often not critical, just log it
  }

  // Wait for the audio to actually play (timing control)
  // Calculate how long this chunk should take to play
  long microseconds = (frames * 1000000L) / sampleRate;
  if (microseconds > 0) {
    usleep(microseconds);
  }
}

// Check if format is supported
bool AlsaAudio::isFormatSupported(snd_pcm_format_t format) const {
  return format == SND_PCM_FORMAT_S8 || format == SND_PCM_FORMAT_S16_LE ||
         format == SND_PCM_FORMAT_S24_LE || format == SND_PCM_FORMAT_S32_LE;
}

void AlsaAudio::configure(unsigned int sampleRate, snd_pcm_format_t format,
                          unsigned int channels) {
  int err;
  snd_pcm_hw_params_t *hw_params;
  snd_pcm_hw_params_alloca(&hw_params);

  // Initialize hardware params
  if ((err = snd_pcm_hw_params_any(handle_, hw_params)) < 0) {
    throw std::runtime_error("Cannot initialize hardware params: " +
                             std::string(snd_strerror(err)));
  }

  // Set interleaved access
  if ((err = snd_pcm_hw_params_set_access(handle_, hw_params,
                                          SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
    throw std::runtime_error("Cannot set access type: " +
                             std::string(snd_strerror(err)));
  }

  // Set format
  if ((err = snd_pcm_hw_params_set_format(handle_, hw_params, format)) < 0) {
    throw std::runtime_error("Cannot set format: " +
                             std::string(snd_strerror(err)));
  }

  // Set channels
  if ((err = snd_pcm_hw_params_set_channels(handle_, hw_params, channels)) <
      0) {
    throw std::runtime_error("Cannot set channels: " +
                             std::string(snd_strerror(err)));
  }

  // Set sample rate
  int dir = 0;
  unsigned int requestedRate = sampleRate;
  if ((err = snd_pcm_hw_params_set_rate_near(handle_, hw_params, &requestedRate,
                                             &dir)) < 0) {
    throw std::runtime_error("Cannot set sample rate: " +
                             std::string(snd_strerror(err)));
  }
  if (requestedRate != sampleRate) {
    spdlog::warn("Warning: Requested {} Hz, got {} Hz", sampleRate,
                 requestedRate);
    sampleRate = requestedRate;
  }

  // Apply params
  if ((err = snd_pcm_hw_params(handle_, hw_params)) < 0) {
    throw std::runtime_error("Cannot apply hardware params: " +
                             std::string(snd_strerror(err)));
  }

  // Drop any existing stream if not first configuration
  // if (currentRate_ != 0) {
  //     snd_pcm_drop(handle_);
  // }
}

void AlsaAudio::drain() {
  if (handle_) {
    int err = snd_pcm_drain(handle_);
    if (err < 0) {
      spdlog::warn("Drain failed: {}", snd_strerror(err));
    }
  }
}

// Explicit template instantiations
template void AlsaAudio::playBuffer<int8_t>(int8_t *buffer, size_t frames,
                                            unsigned int sampleRate,
                                            snd_pcm_format_t format,
                                            unsigned int channels);
template void AlsaAudio::playBuffer<int16_t>(int16_t *buffer, size_t frames,
                                             unsigned int sampleRate,
                                             snd_pcm_format_t format,
                                             unsigned int channels);
template void AlsaAudio::playBuffer<int32_t>(int32_t *buffer, size_t frames,
                                             unsigned int sampleRate,
                                             snd_pcm_format_t format,
                                             unsigned int channels);
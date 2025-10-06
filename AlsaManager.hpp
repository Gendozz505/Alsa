#pragma once

#include "Common.hpp"

#include <alsa/asoundlib.h>
#include <stdexcept>
#include <string>

class AlsaAudio {
public:
  // Constructor: Initialize ALSA PCM handle
  AlsaAudio(const std::string &device = "default",
            snd_pcm_stream_t stream = SND_PCM_STREAM_PLAYBACK);

  // Destructor: Clean up
  ~AlsaAudio();

  // Play a buffer with specified sample rate and format
  template <typename T>
  void playBuffer(T *buffer, size_t frames, unsigned int sampleRate,
                  snd_pcm_format_t format, unsigned int channels = 1);

  // Get current configuration
  unsigned int getCurrentRate() const { return currentRate_; }
  snd_pcm_format_t getCurrentFormat() const { return currentFormat_; }
  unsigned int getCurrentChannels() const { return currentChannels_; }

  // Check if device is available
  bool isDeviceAvailable() const { return handle_ != nullptr; }
  
  // Drain the ALSA buffer to ensure all audio is played
  void drain();
  
  // Get ALSA handle for direct access
  snd_pcm_t* getHandle() const { return handle_; }

private:
  snd_pcm_t *handle_;
  unsigned int currentRate_;
  snd_pcm_format_t currentFormat_;
  unsigned int currentChannels_;

  // Check if format is supported
  bool isFormatSupported(snd_pcm_format_t format) const;

  // Configure PCM with new sample rate and format
  void configure(unsigned int sampleRate, snd_pcm_format_t format,
                 unsigned int channels = 1);
};
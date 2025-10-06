#pragma once

#include "AlsaManager.hpp"
#include <atomic>
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>

class WavPlayer {
public:
  // Constructor: Initialize with WAV file path and optional ALSA device
  WavPlayer(const std::string &filename, const std::string &device = "default");

  // Destructor: Clean up resources
  ~WavPlayer();

  // Play the WAV file in chunks
  void play(size_t chunkSize);

  // Stop playback (thread-safe)
  void stop();

  // Get WAV file information
  unsigned int getSampleRate() const { return sampleRate_; }
  snd_pcm_format_t getFormat() const { return format_; }
  size_t getTotalFrames() const { return totalFrames_; }
  size_t getDurationSeconds() const { return totalFrames_ / sampleRate_; }
  unsigned int getChannels() const { return channels_; }
  unsigned int getBitsPerSample() const { return bitsPerSample_; }

private:
  std::string filename_;
  std::unique_ptr<AlsaAudio> audio_;
  std::unique_ptr<std::ifstream> file_;
  snd_pcm_format_t format_;
  unsigned int sampleRate_;
  unsigned int channels_;
  unsigned int bitsPerSample_;
  size_t bytesPerSample_;
  size_t totalFrames_;
  std::atomic<bool> shouldStop_{false};

  // Parse WAV header and validate
  void parseHeader();

  // Convert bits per sample to ALSA format
  snd_pcm_format_t bitsToAlsaFormat(uint16_t bitsPerSample) const;
};
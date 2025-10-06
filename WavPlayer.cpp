#include "WavPlayer.hpp"
#include "SpdlogManager.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

WavPlayer::WavPlayer(const std::string &filename, const std::string &device)
    : filename_(filename), audio_(std::make_unique<AlsaAudio>(device)),
      file_(std::make_unique<std::ifstream>(filename, std::ios::binary)),
      format_(SND_PCM_FORMAT_UNKNOWN), sampleRate_(0), channels_(0),
      bitsPerSample_(0), bytesPerSample_(0), totalFrames_(0),
      shouldStop_(false) {
  if (!file_->is_open()) {
    throw std::runtime_error("Cannot open WAV file: " + filename);
  }
  parseHeader();
}

WavPlayer::~WavPlayer() = default;

void WavPlayer::parseHeader() {
  // Read RIFF header
  char riff[4], wave[4];
  uint32_t fileSize;

  file_->read(riff, 4);
  file_->read(reinterpret_cast<char *>(&fileSize), 4);
  file_->read(wave, 4);

  if (!*file_ || std::string(riff, 4) != "RIFF" ||
      std::string(wave, 4) != "WAVE") {
    throw std::runtime_error(
        "Invalid WAV file format - missing RIFF/WAVE header");
  }

  // Search for fmt chunk
  bool fmtFound = false;
  while (*file_ && !fmtFound) {
    char chunkId[4];
    uint32_t chunkSize;

    file_->read(chunkId, 4);
    file_->read(reinterpret_cast<char *>(&chunkSize), 4);

    if (!*file_) {
      throw std::runtime_error("Failed to read WAV chunks");
    }

    std::string chunkName(chunkId, 4);

    if (chunkName == "fmt ") {
      if (chunkSize < 16) {
        throw std::runtime_error("Invalid fmt chunk size");
      }

      // Read fmt chunk data
      uint16_t audioFormat, numChannels, blockAlign, bitsPerSample;
      uint32_t sampleRate, byteRate;

      file_->read(reinterpret_cast<char *>(&audioFormat), 2);
      file_->read(reinterpret_cast<char *>(&numChannels), 2);
      file_->read(reinterpret_cast<char *>(&sampleRate), 4);
      file_->read(reinterpret_cast<char *>(&byteRate), 4);
      file_->read(reinterpret_cast<char *>(&blockAlign), 2);
      file_->read(reinterpret_cast<char *>(&bitsPerSample), 2);

      if (!*file_) {
        throw std::runtime_error("Failed to read fmt chunk data");
      }

      // Skip any extra fmt data
      if (chunkSize > 16) {
        file_->seekg(chunkSize - 16, std::ios::cur);
      }

      // Validate format
      if (audioFormat != 1) { // PCM
        throw std::runtime_error("Only PCM WAV files are supported");
      }
      if (numChannels != 1 && numChannels != 2) {
        throw std::runtime_error(
            "Only mono and stereo WAV files are supported");
      }

      // Store parameters
      sampleRate_ = sampleRate;
      channels_ = numChannels;
      bitsPerSample_ = bitsPerSample;
      format_ = bitsToAlsaFormat(bitsPerSample);
      bytesPerSample_ = bitsPerSample / 8;

      fmtFound = true;
    } else {
      // Skip unknown chunk
      file_->seekg(chunkSize, std::ios::cur);
    }
  }

  if (!fmtFound) {
    throw std::runtime_error("fmt chunk not found in WAV file");
  }

  // Search for data chunk
  bool dataFound = false;
  while (*file_ && !dataFound) {
    char chunkId[4];
    uint32_t chunkSize;

    file_->read(chunkId, 4);
    file_->read(reinterpret_cast<char *>(&chunkSize), 4);

    if (!*file_) {
      throw std::runtime_error("Failed to read data chunk");
    }

    std::string chunkName(chunkId, 4);

    if (chunkName == "data") {
      totalFrames_ = chunkSize / (bytesPerSample_ * channels_);
      dataFound = true;
    } else {
      // Skip unknown chunk
      file_->seekg(chunkSize, std::ios::cur);
    }
  }

  if (!dataFound) {
    throw std::runtime_error("data chunk not found in WAV file");
  }
}

snd_pcm_format_t WavPlayer::bitsToAlsaFormat(uint16_t bitsPerSample) const {
  switch (bitsPerSample) {
  case 8:
    return SND_PCM_FORMAT_S8;
  case 16:
    return SND_PCM_FORMAT_S16_LE;
  case 24:
    return SND_PCM_FORMAT_S24_LE;
  case 32:
    return SND_PCM_FORMAT_S32_LE;
  default:
    throw std::runtime_error("Unsupported bits per sample: " +
                             std::to_string(bitsPerSample));
  }
}

void WavPlayer::stop() { shouldStop_ = true; }

void WavPlayer::play(size_t chunkSize) {
  if (!file_ || !file_->is_open()) {
    throw std::runtime_error("WAV file not open");
  }

  shouldStop_ = false; // Reset stop flag
  std::vector<char> buffer(chunkSize * bytesPerSample_ * channels_);
  size_t framesLeft = totalFrames_;
  size_t totalFramesPlayed = 0;

  spdlog::info("Starting playback: {} frames, {} Hz, {} bits, {} channels",
               totalFrames_, sampleRate_, bytesPerSample_ * 8, channels_);

  try {
    while (framesLeft > 0 && !shouldStop_) {
      size_t framesToRead = std::min(chunkSize, framesLeft);
      size_t bytesToRead = framesToRead * bytesPerSample_ * channels_;

      file_->read(buffer.data(), bytesToRead);
      if (file_->gcount() != static_cast<std::streamsize>(bytesToRead)) {
        throw std::runtime_error("Failed to read WAV data: expected " +
                                 std::to_string(bytesToRead) + " bytes, got " +
                                 std::to_string(file_->gcount()));
      }

      // Play chunk based on format
      if (format_ == SND_PCM_FORMAT_S8) {
        audio_->playBuffer(reinterpret_cast<int8_t *>(buffer.data()),
                           framesToRead, sampleRate_, format_, channels_);
      } else if (format_ == SND_PCM_FORMAT_S16_LE) {
        audio_->playBuffer(reinterpret_cast<int16_t *>(buffer.data()),
                           framesToRead, sampleRate_, format_, channels_);
      } else if (format_ == SND_PCM_FORMAT_S24_LE ||
                 format_ == SND_PCM_FORMAT_S32_LE) {
        audio_->playBuffer(reinterpret_cast<int32_t *>(buffer.data()),
                           framesToRead, sampleRate_, format_, channels_);
      }

      framesLeft -= framesToRead;
      totalFramesPlayed += framesToRead;

      // Progress logging every 10%
      if (totalFrames_ > 0 && totalFrames_ / 10 > 0 &&
          totalFramesPlayed % (totalFrames_ / 10) == 0) {
        double progress =
            (static_cast<double>(totalFramesPlayed) / totalFrames_) * 100.0;
        spdlog::info("Playback progress: {:.1f}%", progress);
      }
    }

    if (shouldStop_) {
      spdlog::info("Playback stopped by user");
    } else {
      spdlog::info("Playback completed successfully");
    }
  } catch (const std::exception &e) {
    spdlog::error("Playback failed: {}", e.what());
    throw std::runtime_error("Playback failed: " + std::string(e.what()));
  }
}
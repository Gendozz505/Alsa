#include "AlsaManager.hpp"
#include "Common.hpp"
#include "SpdlogManager.hpp"
#include "WavPlayer.hpp"

#include <alsa/asoundlib.h>
#include <atomic>
#include <boost/program_options.hpp>
#include <csignal>
#include <iostream>

namespace po = boost::program_options;

// Global signal handler
std::atomic<bool> gRunning{true};

// Global player instance for signal handling
std::unique_ptr<WavPlayer> gPlayer = nullptr;

void signalHandler(int signal) {
  spdlog::info("Received signal {}, stopping playback...", signal);
  gRunning = false;
  if (gPlayer) {
    gPlayer->stop();
  }
}

void listAlsaDevices() {
  spdlog::info("Available ALSA devices:");

  snd_ctl_t *handle;
  snd_ctl_card_info_t *info;
  snd_pcm_info_t *pcminfo;
  int card = -1;

  snd_ctl_card_info_alloca(&info);
  snd_pcm_info_alloca(&pcminfo);

  while (snd_card_next(&card) >= 0 && card >= 0) {
    char name[32];
    sprintf(name, "hw:%d", card);

    if (snd_ctl_open(&handle, name, 0) >= 0) {
      if (snd_ctl_card_info(handle, info) >= 0) {
        spdlog::info("  Card {}: {} [{}]", card,
                     snd_ctl_card_info_get_name(info),
                     snd_ctl_card_info_get_longname(info));

        int device = -1;
        while (snd_ctl_pcm_next_device(handle, &device) >= 0 && device >= 0) {
          snd_pcm_info_set_device(pcminfo, device);
          snd_pcm_info_set_subdevice(pcminfo, 0);
          snd_pcm_info_set_stream(pcminfo, SND_PCM_STREAM_PLAYBACK);

          if (snd_ctl_pcm_info(handle, pcminfo) >= 0) {
            spdlog::info("    Device {}: {}", device,
                         snd_pcm_info_get_name(pcminfo));
          }
        }
      }
      snd_ctl_close(handle);
    }
  }

  spdlog::info("  Default device: default");
}

int main(int argc, char **argv) {
  try {
    // Parse command line arguments
    po::options_description desc("ALSA WAV Player Options");
    desc.add_options()("help,h", "Show help message")(
        "file,f", po::value<std::string>()->required(), "WAV file to play")(
        "device,d", po::value<std::string>()->default_value("default"),
        "ALSA device name")("chunk-size,c",
                            po::value<size_t>()->default_value(1024),
                            "Chunk size for playback")(
        "volume,v", po::value<float>()->default_value(1.0f),
        "Volume level (0.0 to 1.0)")("verbose", "Enable verbose logging")(
        "list-devices,l", "List available ALSA devices");

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);

    if (vm.count("help")) {
      std::cout << desc << std::endl;
      return 0;
    }

    if (vm.count("list-devices")) {
      // Initialize logging first
      SpdlogManager spdlog;
      spdlog.init();
      listAlsaDevices();
      return 0;
    }

    po::notify(vm);

    // Initialize logging
    SpdlogManager spdlog;
    spdlog.init();

    // Set up signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    // Get command line arguments
    std::string filename = vm["file"].as<std::string>();
    std::string device = vm["device"].as<std::string>();
    size_t chunkSize = vm["chunk-size"].as<size_t>();

    spdlog::info("Starting ALSA WAV Player");
    spdlog::info("File: {}", filename);
    spdlog::info("Device: {}", device);
    spdlog::info("Chunk size: {} frames", chunkSize);

    // Create and configure player
    gPlayer = std::make_unique<WavPlayer>(filename, device);

    spdlog::info("WAV file info:");
    spdlog::info("  Sample rate: {} Hz", gPlayer->getSampleRate());
    spdlog::info("  Format: {} bits", gPlayer->getBitsPerSample());
    spdlog::info("  Channels: {}", gPlayer->getChannels());
    spdlog::info("  Total frames: {}", gPlayer->getTotalFrames());
    spdlog::info("  Duration: {} seconds", gPlayer->getDurationSeconds());

    // Start playback
    gPlayer->play(chunkSize);

    spdlog::info("Playback completed successfully");
    return 0;
  } catch (const po::error &ex) {
    std::cerr << "Command line error: " << ex.what() << std::endl;
    return 1;
  } catch (const std::exception &ex) {
    spdlog::error("Error: {}", ex.what());
    return 1;
  }
}

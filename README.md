# ALSA WAV Player

A high-performance, cross-platform WAV file player built with C++17, ALSA, and modern audio libraries. This project provides a robust command-line tool for playing WAV files with support for various audio formats and configurations.

## Features

- **Multi-format Support**: Plays WAV files with 8, 16, 24, and 32-bit sample depths
- **Stereo & Mono Support**: Handles both mono and stereo audio files
- **ALSA Integration**: Direct ALSA PCM interface for low-latency audio playback
- **Signal Handling**: Graceful shutdown with Ctrl+C (SIGINT) and SIGTERM
- **Progress Tracking**: Real-time playback progress logging
- **Device Management**: List and select specific ALSA audio devices
- **Robust Error Handling**: Comprehensive error recovery and logging
- **Cross-platform Build**: Support for host (x86_64) and ARM64 target builds

## Dependencies

### Required Libraries
- **ALSA**: Advanced Linux Sound Architecture (`libasound2-dev`)
- **Boost**: Program options and system libraries (`libboost-all-dev`)
- **spdlog**: Fast C++ logging library (`libspdlog-dev`)
- **fmt**: Fast formatting library (`libfmt-dev`)

### Build Tools
- **GCC/G++**: C++17 compatible compiler
- **Make**: Build system

## Installation

### Install Dependencies (Ubuntu/Debian)
```bash
make install-deps
```

### Manual Installation
```bash
sudo apt-get update
sudo apt-get install -y build-essential libasound2-dev libboost-all-dev libspdlog-dev libfmt-dev
```

## Building

### Quick Start
```bash
# Build optimized release version
make

# Build debug version with full logging
make debug

# Build for ARM64 target
make target
```

### Available Build Targets
- `make` or `make host` - Build optimized host binary
- `make debug` - Build debug binary with full logging
- `make target` - Build ARM64 target binary (requires cross-compiler)
- `make clean` - Clean all build directories
- `make help` - Show all available targets

## Usage

### Basic Usage
```bash
# Play a WAV file
./build/host/alsa_wav_player -f audio.wav

# Play with specific device
./build/host/alsa_wav_player -f audio.wav -d hw:0,0

# Play with custom chunk size
./build/host/alsa_wav_player -f audio.wav -c 2048
```

### Command Line Options
```
ALSA WAV Player Options:
  -h [ --help ]              Show help message
  -f [ --file ] arg          WAV file to play (required)
  -d [ --device ] arg        ALSA device name (default: default)
  -c [ --chunk-size ] arg    Chunk size for playback (default: 1024)
  -v [ --volume ] arg        Volume level (0.0 to 1.0) (default: 1)
  --verbose                  Enable verbose logging
  -l [ --list-devices ]      List available ALSA devices
```

### Examples

#### List Available Audio Devices
```bash
./build/host/alsa_wav_player --list-devices
```

#### Play with Verbose Logging
```bash
./build/host/alsa_wav_player -f music.wav --verbose
```

#### Play with Custom Settings
```bash
./build/host/alsa_wav_player -f stereo_music.wav -d hw:1,0 -c 4096 -v 0.8
```

## Project Structure

```
Alsa/
├── AlsaManager.hpp/cpp     # ALSA PCM interface wrapper
├── WavPlayer.hpp/cpp       # WAV file parsing and playback logic
├── SpdlogManager.hpp/cpp   # Logging configuration
├── Main.cpp                # Command-line interface and main logic
├── Common.hpp              # Common includes and definitions
├── Makefile                # Build configuration
└── README.md              # This file
```

## Architecture

### Core Components

1. **AlsaManager**: Low-level ALSA PCM interface wrapper
   - Handles device initialization and configuration
   - Manages audio format conversion and buffer management
   - Provides template-based audio buffer playback

2. **WavPlayer**: High-level WAV file player
   - Parses WAV file headers and validates format
   - Manages file I/O and chunked playback
   - Supports interruptible playback with signal handling

3. **SpdlogManager**: Logging configuration
   - Configurable log levels and formatting
   - Colorized console output
   - Performance-optimized logging

### Audio Pipeline

```
WAV File → Header Parsing → Chunk Reading → ALSA Buffer → Audio Output
    ↓              ↓              ↓              ↓
Format Validation → Progress Logging → Error Recovery → Device Management
```

## Supported Audio Formats

- **Sample Rates**: Any standard rate (8kHz, 44.1kHz, 48kHz, 96kHz, etc.)
- **Bit Depths**: 8, 16, 24, 32 bits per sample
- **Channels**: Mono (1 channel) and Stereo (2 channels)
- **Format**: PCM WAV files only (uncompressed)
- **WAV Variants**: Supports standard WAV files with additional chunks (bext, LIST, etc.)

## Error Handling

The player includes comprehensive error handling for:
- **File I/O Errors**: Missing files, read failures, invalid formats
- **ALSA Errors**: Device initialization, format negotiation, underruns
- **Signal Handling**: Graceful shutdown on interruption
- **Memory Management**: RAII-based resource management

## Performance Features

- **Chunked Playback**: Configurable buffer sizes for optimal performance
- **Underrun Recovery**: Automatic recovery from audio buffer underruns
- **Memory Efficiency**: Streaming playback without loading entire file
- **Low Latency**: Direct ALSA interface for minimal audio latency

## Development

### Debugging
```bash
# Build debug version
make debug

# Run with debug logging
./build/debug/alsa_wav_player_debug -f test.wav --verbose
```

### Code Style
- C++17 standard compliance
- RAII resource management
- Exception-safe error handling
- Comprehensive logging

## Troubleshooting

### Common Issues

1. **"Cannot open PCM device"**
   - Check if ALSA is properly installed
   - Verify audio device permissions
   - Use `--list-devices` to see available devices

2. **"Invalid WAV file format"**
   - Ensure file is a valid WAV file
   - Check that the file contains RIFF/WAVE headers
   - Verify the file is not corrupted

3. **"Unsupported PCM format"**
   - Ensure WAV file is PCM format (not compressed)
   - Check bit depth is 8, 16, 24, or 32 bits
   - Verify sample rate is supported by your audio device

4. **"Underrun occurred"**
   - Increase chunk size with `-c` option
   - Close other audio applications
   - Check system audio configuration

### Debug Information
```bash
# Enable verbose logging
./build/host/alsa_wav_player -f audio.wav --verbose

# List available devices
./build/host/alsa_wav_player --list-devices
```

## License

This project is open source. Please check the license file for details.

## Contributing

Contributions are welcome! Please ensure:
- Code follows C++17 standards
- All changes are tested
- Error handling is comprehensive
- Documentation is updated

## Future Enhancements

- [ ] Support for additional audio formats (MP3, FLAC, etc.)
- [ ] Volume control implementation
- [ ] Playlist support
- [ ] Real-time audio effects
- [ ] Network streaming capabilities
- [ ] GUI interface option

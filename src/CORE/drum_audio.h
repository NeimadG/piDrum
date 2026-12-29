
#ifdef BUILD_SIMU
#ifndef PIDRUM_AUDIO_H_
#define PIDRUM_AUDIO_H_
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdint>

struct WavHeader {
    char riff[4];       // "RIFF"
    uint32_t size;
    char wave[4];       // "WAVE"
    char fmt[4];        // "fmt "
    uint32_t fmtSize;
    uint16_t audioFormat, numChannels;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign, bitsPerSample;
    char data[4];       // "data"
    uint32_t dataSize;
};

class PiDrum_file_audio
{
  public:
    WavHeader _header;
    std::vector<uint8_t> _data;
    std::vector<float> _samples;
    uint32_t _numFrames;

    PiDrum_file_audio(std::string i_file, float i_volume = 1);

    uint32_t dataSize(){ return _samples.size();}
    uint32_t format() {return _header.audioFormat;}
    struct WavHeader& header() {return _header;}
    std::vector<float>& floatData(){return _samples;}
    uint32_t frames(){return _numFrames;}
};

#endif
#endif


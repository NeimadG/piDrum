
#ifdef BUILD_SIMU
#include "drum_audio.h"

PiDrum_file_audio::PiDrum_file_audio(std::string i_file, float i_volume)
{
  _numFrames = 0;
  std::ifstream f(i_file, std::ios::binary);
  if (f)
  {
    f.read(reinterpret_cast<char*>(&_header), sizeof(_header));
    _data = std::vector<uint8_t>(_header.dataSize);

    f.read(reinterpret_cast<char*>(_data.data()), _header.dataSize);
    _numFrames = _header.dataSize / _header.blockAlign;
    printf("Ouverture de %s, format %d canaux %d, profondeur %d dataSize %d frames %d blockAlign %d\n",
        i_file.c_str(),
        _header.audioFormat,
        _header.numChannels,
        _header.bitsPerSample,
        uint32_t(_data.size()),
        _numFrames,
        _header.blockAlign);

    // conversion en float
    for (uint32_t i = 0 ; i < _data.size() ; i += _header.blockAlign / _header.numChannels)
    {
      switch(_header.audioFormat)
      {
        case 1: //WAVE_FORMAT_PCM
          int64_t s;
          switch(_header.bitsPerSample)
          {
            case 8:
              _samples.push_back(i_volume * ((int32_t(_data[i]) - 128) / 255.0f));
              break;

            case 16:
              s = *((int16_t*)(&_data[i]));
              _samples.push_back(i_volume * (s / 32768.0));
              break;

            case 24:
              int32_t s32;
              memcpy(&s32, &_data[i], 3);
              _samples.push_back(i_volume * (s32 / 8388608.0));
              break;

            case 32:
              s = *((int32_t*)(&_data[i]));
              _samples.push_back(i_volume * (s / 2147483648.0));
              break;
          }
          break;

          default:
            break;
      }
    }

    if (_samples.size() == 0)
    {
      printf("Echec chargement\n");
    }
  }
}


#endif

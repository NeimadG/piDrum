
#ifndef __SoundItem__H
#define __SoundItem__H

#include <stdio.h>
#include <stdlib.h>
#include <memory>
#include <stdint.h>
#include "Types.h"

#define POWER_RESOLUTION_MS 10
#define POWER_RESOLUTION_SAMPLE_COUNT (POWER_RESOLUTION_MS * 44100 / 1000)

//la classe transforme automatiquement 
//44100
//flottant (cible 16bits)
//Stereo
//entrelace

/*
struct SItemConfig
{
    float _leftFactor;
    float _rightFactor;
    float _volume;

    void reset()
    {
      _leftFactor  = 0.5f;
      _rightFactor = 0.5f;
    }
    SItemConfig()
    {
      reset();
    }
};
*/


typedef STypedArray<float> SAudioBuffer;
typedef STypedArray<float> SPowerBuffer;


class SoundItem
{
  public:
    enum EComplementaryProfile
    {
      E_CP_NONE,
      E_CP_DEC_POWER,
    };

  public:
    SAudioBuffer _buffer;
    SPowerBuffer _powerBuffer;
    unsigned int _sampleCount;

  private:
    uint32_t _powerSmplResolution;
    std::string _filename;

  public:
    SoundItem();
    ~SoundItem();
    void reset();

    bool load(const char* i_infile, EComplementaryProfile i_profile = E_CP_NONE, uint32_t i_powerSmplResolution = POWER_RESOLUTION_SAMPLE_COUNT);
    uint32_t getPowerSampleResolution() { return _powerSmplResolution;}

    void applyDecPower(uint32_t i_powerSmplResolution = POWER_RESOLUTION_SAMPLE_COUNT);
    std::string const & getFileName() { return _filename;}
};

typedef std::auto_ptr<SoundItem> SoundItemAutoPtr;

#endif

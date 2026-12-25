/*
 * Ambiance.h
 *
 *  Created on: 8 juin 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_CORE_AMBIANCE_H_
#define SRC_CORE_AMBIANCE_H_

#include <vector>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#ifndef BUILD_SIMU
# include <FreeVerb.h>
#endif

typedef int32_t SampleType;

typedef std::vector<SampleType> SoundBuffer;
typedef std::vector<float>      SoundBufferFloat;

class Ambiance
{
  public:
    enum EAmbiance
    {
      ENone,
      EFreeVerb,
    };

    Ambiance();
    virtual ~Ambiance();

    void newBuffer(EAmbiance i_type, uint8_t i_nChannels, size_t i_rate, size_t i_msTargetDuration, size_t i_frameResolution);
    float* getNextSegment();
    char* applyEffect();



    void applyEffectNoConvert();
    char* final();

    void setType(EAmbiance i_type)
    {
      _ambianceType = i_type;
#ifndef BUILD_SIMU
      //clear de freeverb
      _freeVerb.clear();
#endif
    }

#ifndef BUILD_SIMU
    stk::FreeVerb& getFreeverb() { return _freeVerb; }
#endif

  private:
    SoundBuffer      _buffer;
    SoundBufferFloat _bufferFloatPostEffect;
    SoundBufferFloat _bufferFloat;
    char*            _pSlot;
    SampleType*      _pSSlot;
    float*           _pFSlot;
    float*           _pFSlotEndAddress;
    float*           _pFPostEffect;
    EAmbiance        _ambianceType;
    size_t           _slotChunkLen;
    uint32_t         _nChannels;

#ifndef BUILD_SIMU
    stk::FreeVerb    _freeVerb;
#endif

};

#endif /* SRC_CORE_AMBIANCE_H_ */

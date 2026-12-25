/*
 * Ambiance.cpp
 *
 *  Created on: 8 juin 2017
 *      Author: NEi-PC7
 */

#include "Ambiance.h"
#include <stddef.h>
#include "../sndDefs.h"

Ambiance::Ambiance():
  _pSlot(NULL),
  _pSSlot(NULL),
  _pFSlot(NULL),
  _pFSlotEndAddress(NULL),
  _pFPostEffect(NULL),
  _ambianceType(ENone),
  _slotChunkLen(0),
  _nChannels(0)
{
#ifndef BUILD_SIMU
  _freeVerb.setEffectMix(1.0f); //que le resultat de l'effet
  _freeVerb.setRoomSize(57.0f/127.0f);
  _freeVerb.setDamping(42.0f/127.0f);
#endif
}

Ambiance::~Ambiance()
{
}

void Ambiance::newBuffer(EAmbiance i_type, uint8_t i_nChannels, size_t i_rate, size_t i_msTargetDuration, size_t i_frameResolution)
{
  size_t nFrames = (i_msTargetDuration * 0.001f) * i_rate;
  size_t nChunks = (nFrames / i_frameResolution) + 1;
  _slotChunkLen  = i_nChannels * i_frameResolution;
  size_t floatBufferLength = nChunks * _slotChunkLen;
  size_t length  = i_frameResolution * i_nChannels;
  _bufferFloat.clear();
  _bufferFloat.reserve(floatBufferLength);
  _bufferFloat.assign(floatBufferLength, 0.0f);
  _buffer.reserve(length);
  _buffer.assign(length, 0);
  _pSSlot        = _buffer.data();
  _pSlot         = (char*)_buffer.data();
  _pFSlot        = _bufferFloat.data();
  _pFSlotEndAddress = _pFSlot + floatBufferLength;

  _bufferFloatPostEffect.reserve(length);
  _bufferFloatPostEffect.assign(length, 0.0f);
  _pFPostEffect = _bufferFloatPostEffect.data();

  _ambianceType = i_type;

  _nChannels = i_nChannels;
}

float* Ambiance::getNextSegment()
{
  _pFSlot += _slotChunkLen;
  if(_pFSlot >= _pFSlotEndAddress)
  {
    _pFSlot = _bufferFloat.data();
  }

  memset(_pFSlot, 0, _bufferFloat.size() * sizeof(float));
  return _pFSlot;
}

void Ambiance::applyEffectNoConvert()
{
  switch(_ambianceType)
  {
    default:
    case ENone:
      //copie simple
      memcpy(_pFPostEffect, _pFSlot, _slotChunkLen * sizeof(float));
      break;

    case EFreeVerb:
#ifndef BUILD_SIMU
      //fusionner le son recu precedemment avec l'historique
      for(uint32_t i = 0 ; i < _slotChunkLen ; i += 2)
      {
        //stereo
        _pFPostEffect[i    ] = _freeVerb.tick(_pFSlot[i], _pFSlot[i + 1], 0);
        _pFPostEffect[i + 1] = _freeVerb.lastOut(1);
      }
#else
      memcpy(_pFPostEffect, _pFSlot, _slotChunkLen * sizeof(float));
#endif
      break;
  }

  memset(_pFSlot, 0, _slotChunkLen * sizeof(float));
}

char* Ambiance::final()
{
  //conversion de type et mixage avec le segment courant
  for(uint32_t i = 0 ; i < _slotChunkLen ; i++)
  {
    //printf("%f + %f\n", _pFPostEffect[i], _pFSlot[i]);
    _pSSlot[i] = (SampleType)SOUND_FLOAT_MULT(_pFPostEffect[i] + _pFSlot[i]);
  }
  return _pSlot;
}

char* Ambiance::applyEffect()
{
  switch(_ambianceType)
  {
    default:
    case ENone:
      //transformation simple de float vers SampleType
      for(size_t i = 0 ; i < _slotChunkLen ; i++)
      {
        _pSSlot[i] = (SampleType)SOUND_FLOAT_MULT(_pFSlot[i]);
      }
      break;

    case EFreeVerb:
#ifndef BUILD_SIMU
      //fusionner le son recu precedemment avec l'historique
      for(uint32_t i = 0 ; i < _slotChunkLen ; i += 2)
      {
        //stereo
        _pSSlot[i    ] = (SampleType)SOUND_FLOAT_MULT(_freeVerb.tick(_pFSlot[i], _pFSlot[i + 1], 0));
        _pSSlot[i + 1] = (SampleType)SOUND_FLOAT_MULT(_freeVerb.lastOut(1));
      }
#else
      //transformation simple de float vers SampleType
      for(size_t i = 0 ; i < _slotChunkLen ; i++)
      {
        _pSSlot[i] = (SampleType)SOUND_FLOAT_MULT(_pFSlot[i]);
      }
#endif
      break;
  }

  return _pSlot;
}


#include "ItemPlayer.h"
#include <algorithm>
#include <math.h>
#include "utils.h"
#include "defs.h"
#include "sndDefs.h"
#include <algorithm>
#include <ostream>
#include <sstream>
#include <iomanip>
#include "Context.h"
#include <time.h>

unsigned int SoundPlayer::_finishedSoundsCount;
int SoundPlayer::_finishedSounds[MAX_ACTIVE_SOUNDS];

VectorFloatAutoPtr SoundPlayer::_attackPatternAPtr(new VectorFloat());

float EqInstrument::_eqBuffer[SOUND_CHUNK * CHANNELS];

void SPlayingContext::startFade(uint32_t i_fadeSamplesCount, uint32_t i_sampleCount, EStep i_step)
{
  if(i_fadeSamplesCount != 0 && i_step != _step)
  {
    uint32_t oldLastSample  = _lastFadeSample;
    uint32_t oldFirstSample = _startFadeSample;
    _startFadeSample        = _pc;
    _lastFadeSample         = std::min(_pc + i_fadeSamplesCount, i_sampleCount);

    //gerer les transitions
    if(_step == S_FADING_OUT)
    {
       //transition non prevue. Cas par defaut
    }
    else if(_step == S_FADING_IN)
    {
      switch(i_step)
      {
        case S_FADING_OUT:
          {
            //proportion deja faite
            float fadeInDone =  (_pc - oldFirstSample) / float(oldLastSample - oldFirstSample);

            //il reste autant de fondu en fermeture a faire que de fondu en ouverture deja fait

            uint32_t newFadeFirstPart = (1.0f - fadeInDone) * i_fadeSamplesCount;
            _startFadeSample       = _pc - newFadeFirstPart;
            _lastFadeSample        = std::min(_pc + (i_fadeSamplesCount - newFadeFirstPart), i_sampleCount);
          }
          break;

        case S_FADING_IN:
          //rien a faire
          break;

        default: //vers le cas par defaut
          break;
      }
    }
    else
    {
      //cas par defaut
    }
    _step            = i_step;
  }
}

SoundPlayer::SoundPlayer():
              _type(T_NORMAL),
              _activeSoundCount(0),
              _fadeFactor(0.0f),
              _fadeSampleCount(0),
              _volume(1.0f),
              _volumeL(1.0f),
              _volumeR(1.0f),
              _pInstrumentAttack(NULL)
{
  for(int i = 0 ; i < MAX_ACTIVE_SOUNDS ; i++)
  {
    _activeContexts[i] = &_contexts[i];

    _contexts[i]._id = i;
  }

  updateFade(0.0f);
}
SoundPlayer::SoundPlayer(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration):
              _name(i_name),
              _sound(i_sound),
              _type(i_type),
              _activeSoundCount(0),
              _fadeFactor(0.0f),
              _fadeSampleCount(0),
              _volume(1.0f),
              _volumeL(1.0f),
              _volumeR(1.0f),
              _pInstrumentAttack(NULL)
{
  for(int i = 0 ; i < MAX_ACTIVE_SOUNDS ; i++)
  {
    _activeContexts[i] = &_contexts[i];
    _contexts[i]._id = i;
  }

  updateFade(i_fadeDuration);
}

void SoundPlayer::reset(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration)
{
  _name                = i_name;
  _sound               = i_sound;
  _type                = i_type;
  _activeSoundCount    = 0;
  _fadeFactor          = 0.0f;
  _fadeSampleCount     = 0;
  _volume              = 1.0f;
  _volumeL             = 1.0f;
  _volumeR             = 1.0f;

  for(int i = 0 ; i < MAX_ACTIVE_SOUNDS ; i++)
  {
    _contexts[i].reset();
    _activeContexts[i] = &_contexts[i];
  }

  updateFade(i_fadeDuration);
}

void SoundPlayer::updateFade(float i_fadeDuration)
{
  //arreter tous les sons en cours
  stop();
  if(i_fadeDuration > 0.0f)
  {
    //on n'oublie pas qu'on travaille a 44100 Hz
    _fadeSampleCount  = 44100 * i_fadeDuration;
    _fadeFactor       = 1.0f / (float)_fadeSampleCount;
  }
  else
  {
    _fadeSampleCount = 0;
  }
}

void SoundPlayer::printActivity(const char* prefix)
{
  printf("%s (%p \"%s\", n=%d) : ", prefix, this, _name.c_str(), _activeSoundCount);

  for(int i = 0 ; i < MAX_ACTIVE_SOUNDS ; i++)
  {
    if((uint32_t)i == _activeSoundCount)
    {
      printf("] ");
    }

    printf("%d(%d) ", _activeContexts[i]->_id, _activeContexts[i]->_step);
  }

  printf("\n");
}

void SoundPlayer::getFrames(float* o_buffer, unsigned int i_frameCount)
{
  //choix attaque par defaut ou attaque specifique
  VectorFloat& attackPattern = _pInstrumentAttack == NULL ? *_attackPatternAPtr : *_pInstrumentAttack;
  uint32_t attackPatternLen = attackPattern.size();

  if(_activeSoundCount != 0 && _sound.get() != NULL)
  {
    _finishedSoundsCount = 0;
    for(unsigned int i = 0 ; i < _activeSoundCount ; i++)
    {
      SPlayingContext& ctx = *_activeContexts[i];
      if(ctx._step != S_IDLE)
      {
        if(ctx._pc < _sound->_sampleCount)
        {
          //                             nb ech. a prendre   nb ech. restant dans le son
          unsigned int nItems = std::min(i_frameCount * 2, _sound->_sampleCount - ctx._pc ); // * 2 : stereo

          unsigned int j = ctx._pc;
          uint32_t factor_index = ctx._factorOffset;

          switch(ctx._step)
          {
            case S_FADING_OUT:
              {
                uint32_t nItemsFading = std::min(ctx._lastFadeSample - j, nItems);
                uint32_t fadeDuration = ctx._lastFadeSample - ctx._startFadeSample;
                _fadeFactor = 1.0f;
                if(fadeDuration != 0)
                {
                  _fadeFactor = 1.0f / fadeDuration;
                }

                for(unsigned int k = 0 ; k < nItemsFading ; k+=2)
                {
                  float fadeFactor = (1.0f - (j - ctx._startFadeSample) * _fadeFactor);

                  fadeFactor *= ctx._attack.getFactor(j);

                  //gestion de l'attaque
                  if(factor_index < attackPatternLen)
                  {
                    fadeFactor *= attackPattern[factor_index];
                  }

                  o_buffer[k    ] += _sound->_buffer.buffer[j    ] * ctx._volumeL * fadeFactor;
                  o_buffer[k + 1] += _sound->_buffer.buffer[j + 1] * ctx._volumeR * fadeFactor;

                  j += 2;
                  factor_index += 2;
                }

                if(j >= ctx._lastFadeSample)
                {
                  j = _sound->_sampleCount; // pour terminer le son au prochain passage
                }
              }
              break;

            case S_FADING_IN:
              {
                uint32_t fadeDuration = ctx._lastFadeSample - ctx._startFadeSample;

                float fadeFactorBase = 1.0f;
                if(fadeDuration != 0)
                {
                  fadeFactorBase = 1.0f / fadeDuration;
                }

                unsigned int k = 0;
                while(k < nItems && j <= ctx._lastFadeSample )
                {
                  float fadeFactor = (j - ctx._startFadeSample) * fadeFactorBase;

                  fadeFactor *= ctx._attack.getFactor(j);

                  //gestion de l'attaque
                  if(factor_index < attackPatternLen)
                  {
                    fadeFactor *= attackPattern[factor_index];
                  }

                  o_buffer[k    ] += _sound->_buffer.buffer[j    ] * ctx._volumeL * fadeFactor;
                  o_buffer[k + 1] += _sound->_buffer.buffer[j + 1] * ctx._volumeR * fadeFactor;

                  j += 2;
                  k += 2;
                  factor_index += 2;
                }

                if(k < nItems)
                {
                  ctx._step = S_PLAYING;
                }

                while(k < nItems)
                {
                  float attackFactor = ctx._attack.getFactor(j);

                  //gestion de l'attaque
                  if(factor_index < attackPatternLen)
                  {
                    attackFactor *= attackPattern[factor_index];
                  }

                  o_buffer[k    ] += _sound->_buffer.buffer[j    ] * ctx._volumeL * attackFactor;
                  o_buffer[k + 1] += _sound->_buffer.buffer[j + 1] * ctx._volumeR * attackFactor;

                  j += 2;
                  k += 2;
                  factor_index += 2;
                }
              }
              break;

            default:
              for(unsigned int k = 0 ; k < nItems ; k += 2)
              {
                float attackFactor = ctx._attack.getFactor(j);

                //gestion de l'attaque
                if(factor_index < attackPatternLen)
                {
                  attackFactor *= attackPattern[factor_index];
                }

                o_buffer[k    ] += _sound->_buffer.buffer[j    ] * ctx._volumeL * attackFactor;
                o_buffer[k + 1] += _sound->_buffer.buffer[j + 1] * ctx._volumeR * attackFactor;

                j += 2;
                factor_index += 2;
              }
              break;
          }

          ctx._pc = j;
          ctx._factorOffset = factor_index;
        }
        else
        {
          ctx.reset();

          _finishedSounds[_finishedSoundsCount] = i;
          _finishedSoundsCount++;
        }
      }
    }

    //gerer les sons termines
    if(_finishedSoundsCount != 0)
    {
      SPlayingContext* pTmp;
      //parcourir a reculon puisque les index sont modifies
      for(int i = (int)_finishedSoundsCount - 1; i >= 0; i--)
      {
//        printf("Fin intermediaire CTX_%d(%d)", _activeContexts[_finishedSounds[i]]->_id, _activeContexts[_finishedSounds[i]]->_step);
//        printActivity("");
        pTmp = _activeContexts[_finishedSounds[i]];
        _activeContexts[_finishedSounds[i]]    = _activeContexts[_activeSoundCount - 1];
        _activeContexts[_activeSoundCount - 1] = pTmp;
        _activeSoundCount--;
      }

//      printActivity("Apres fin");
    }
  }
}


void SoundPlayer::addActiveSoundAt(uint32_t i_soundPos, uint32_t i_attackFactorOffset, float i_volume, float i_paramVol, EStep i_step, float i_fadeDuration)
{
  if(_sound.get() != NULL)
  {
#ifdef BUILD_SIMU
    printf("Demarrer le son %s volume %f\n", _sound->getFileName().c_str(), _volume);
#endif
    //si tous les emplacements sont occupes, trouver le plus ancien et l'utiliser

    uint32_t slotIndex = _activeSoundCount;

    if(_activeSoundCount >= MAX_ACTIVE_SOUNDS)
    {
      printf("ATTENTION : tous les emplacements de lecture occupes. Reutilisation de la frappe la plus ancienne.\n");
      uint32_t maxPc = _activeContexts[0]->_pc;
      slotIndex      = 0;

      for(int i = 1 ; i < MAX_ACTIVE_SOUNDS ; i++)
      {
        if(_activeContexts[i]->_pc > maxPc)
        {
          slotIndex = i;
          maxPc    = _activeContexts[i]->_pc;
        }
      }
      _activeContexts[slotIndex]->reset();
    }
    else
    {
      _activeSoundCount++;
    }


    SPlayingContext& ctx = *_activeContexts[slotIndex];
    ctx._pc              = i_soundPos;
    ctx._paramVolume     = i_paramVol;
    ctx._factorOffset    = i_attackFactorOffset;
    float volBase        = _volume * i_volume;
    ctx._volumeL         = volBase * _volumeL;
    ctx._volumeR         = volBase * _volumeR;
    ctx._attack.reset();


    if(i_step == S_FADING_IN)
    {
      ctx._step = S_FADING_IN;
      ctx._startFadeSample = i_soundPos;
      ctx._lastFadeSample  = std::min((uint32_t)(i_soundPos + (i_fadeDuration * (RATE * CHANNELS))), _sound->_sampleCount);
    }
    else
    {
      ctx._step = S_PLAYING;
    }
  }
  else
  {
    printf("ATTENTION : son indisponible\n");
  }
}

// additionner le son de i_sndPlayer dans l'objet local
void SoundPlayer::mix(SoundPlayer const *i_sndPlayer)
{
  // redimensionner si besoin le buffer local
  _sound->_buffer.reserve(std::max(_sound->_buffer.nElems, i_sndPlayer->_sound->_buffer.nElems));

  if (_sound->_buffer.nElems < _sound->_buffer.nMaxElems )
  {
    memset(&_sound->_buffer[_sound->_buffer.nElems], 0, sizeof(float) * (_sound->_buffer.nMaxElems - _sound->_buffer.nElems));
  }

  for(uint32_t i = 0 ; i < i_sndPlayer->_sound->_buffer.nElems ; i += 2)
  {
    _sound->_buffer[i    ] += i_sndPlayer->_sound->_buffer[i    ] * i_sndPlayer->_volumeL;
    _sound->_buffer[i + 1] += i_sndPlayer->_sound->_buffer[i + 1] * i_sndPlayer->_volumeR;
  }
}


void SoundPlayer::applyDecPower(uint32_t i_powerSmplResolution)
{
  if(_sound.get() != NULL)
  {
    _sound->applyDecPower(i_powerSmplResolution);
  }
}


template<typename TYPE1, typename TYPE2>
float interp(TYPE1 i_x1, TYPE2 i_y1, TYPE1 i_x2, TYPE2 i_y2, TYPE1 i_x)
{
  float propx = float(i_x - i_x1) / float(i_x2 - i_x1);
  return float(i_y1) + propx * (i_y2 - i_y1);
}

void SoundPlayer::computeAttackParam(SAttack& o_attackParams, uint8_t i_velocity)
{
  if(_attackTable.size() == 0)
  {
    o_attackParams.index = -1;
  }
  else
  {
    AttackTable::iterator itPrev = _attackTable.begin();
    AttackTable::iterator it     = _attackTable.begin();
    ++it;

    uint32_t nSamples    = std::min(size_t(ATTACK_POINTS_COUNT), _attackTable.size());
    o_attackParams.index = 0;


    float a_prev = interp(uint8_t(0), itPrev->gain_0, uint8_t(128), itPrev->gain_128, i_velocity);
    uint32_t prev_pcIndex = itPrev->ms * 2.0f * 44100.0f * 0.001f;
    for(uint32_t i = 0 ; i < nSamples ; i++)
    {
      uint32_t pcIndex = it->ms * 2.0f * 44100.0f * 0.001f;
      float duration = pcIndex - prev_pcIndex;
      float b = interp(uint8_t(0), it->gain_0, uint8_t(128), it->gain_128, i_velocity);

      o_attackParams.attackPoints[i].a = (b - a_prev) / duration;
      o_attackParams.attackPoints[i].b = a_prev - o_attackParams.attackPoints[i].a * prev_pcIndex;

      o_attackParams.attackPoints[i].pcLastIndex = pcIndex;
      a_prev = b;

      prev_pcIndex = pcIndex;
      ++it;
    }

    for(int i = nSamples ; i < ATTACK_POINTS_COUNT ; i++)
    {
      o_attackParams.attackPoints[i].a = 1.0f;
      o_attackParams.attackPoints[i].b = 0.0f;
      o_attackParams.attackPoints[i].pcLastIndex = o_attackParams.attackPoints[i - 1].pcLastIndex + 1;
    }
  }
}

void SoundPlayer::addActiveSound(float i_volumeFactor, float i_paramVol, uint8_t i_velocity)
{
  switch(_type)
  {
    default:
    case T_NORMAL:
      break;

    case T_ONE_ACTIVE:
      for(unsigned int i = 0 ; i < _activeSoundCount ; i++)
      {
        _activeContexts[i]->reset();
      }
      _activeSoundCount = 0;
      break;
  }

  // LOG("%s : lancement d'un son, velocity=%d (en cours %d), l=%f r=%f\n", _name.c_str(), i_velocity, _activeSoundCount, _volumeL, _volumeR);


  if(_sound.get() != NULL)
  {
#ifdef BUILD_SIMU
    printf("Demarrer le son %s volume %f\n", _sound->getFileName().c_str(), _volume);
#endif
    //si tous les emplacements sont occupes, trouver le plus ancien et l'utiliser

    uint32_t slotIndex = _activeSoundCount;

    if(_activeSoundCount >= MAX_ACTIVE_SOUNDS)
    {
      printf("ATTENTION : tous les emplacements de lecture occupes. Reutilisation de la frappe la plus ancienne.\n");
      uint32_t maxPc = _activeContexts[0]->_pc;
      slotIndex      = 0;

      for(int i = 1 ; i < MAX_ACTIVE_SOUNDS ; i++)
      {
        if(_activeContexts[i]->_pc > maxPc)
        {
          slotIndex = i;
          maxPc    = _activeContexts[i]->_pc;
        }
      }
      _activeContexts[slotIndex]->reset();
    }
    else
    {
      _activeSoundCount++;
    }


    SPlayingContext& ctx = *_activeContexts[slotIndex];
    ctx._pc              = 0;
    ctx._step            = S_PLAYING;
    float volBase        = _volume * i_volumeFactor;
    ctx._paramVolume     = i_paramVol;
    ctx._factorOffset    = 0;
    ctx._volumeL         = volBase * _volumeL;
    ctx._volumeR         = volBase * _volumeR;

    //parametres d'attaque
    computeAttackParam(ctx._attack, i_velocity);
  }
  else
  {
    printf("ATTENTION : son indisponible\n");
  }
}

void SoundPlayer::startFade()
{
  if(_fadeSampleCount != 0 && _sound.get() != NULL)
  {
    for(uint32_t i = 0 ; i < _activeSoundCount ; i++)
    {
      _activeContexts[i]->startFade(_fadeSampleCount, _sound->_sampleCount);
    }
  }
}


void SoundPlayer::startFadeIn(float i_fadeDuration)
{
  if(_sound.get() != NULL)
  {
    uint32_t fadeSampleCount = RATE * CHANNELS * i_fadeDuration;
    for(uint32_t i = 0 ; i < _activeSoundCount ; i++)
    {
      _activeContexts[i]->startFade(fadeSampleCount, _sound->_sampleCount, S_FADING_IN);
    }
  }
}

void SoundPlayer::startFadeOut(float i_fadeDuration)
{
  if(_sound.get() != NULL)
  {
    uint32_t fadeSampleCount = RATE * CHANNELS * i_fadeDuration;
    //LOG("FadeOut %f %d\n", i_fadeDuration, fadeSampleCount);
    for(uint32_t i = 0 ; i < _activeSoundCount ; i++)
    {
      _activeContexts[i]->startFade(fadeSampleCount, _sound->_sampleCount, S_FADING_OUT);
    }
  }
}



void SoundPlayer::stop()
{
  //LOG("%s : arret de %d sons en cours\n", _name.c_str(), _activeSoundCount);
  for(uint32_t i = 0 ; i < _activeSoundCount ; i++)
  {
    _activeContexts[i]->reset();
  }
  _activeSoundCount = 0;
}

void SoundPlayer::updatePan(float i_pan)
{
  _volumeL = 1.0f - i_pan;
  _volumeR = i_pan;
}

PlayerBase::PlayerBase(EInstrumentType i_type, std::string i_name, float i_pan, float i_volume):
    _type(i_type),
    _name(i_name),
    _pan(i_pan),
    _volume(i_volume)
{

}


SimpleSoundPlayer::SimpleSoundPlayer(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration):
 SoundPlayer(i_name, i_sound, i_type, i_fadeDuration),
 _minVelocity(0),
 _maxVelocity(128)
{

}

EqInstrument::EqInstrument():
    _useEq(false)
{
  init_3band_state(&_state1, 880, 5000, 44100);
  init_3band_state(&_state2, 880, 5000, 44100);
}

void EqInstrument::equalize(float* o_buffer, unsigned int i_count)
{
  for(unsigned int i = 0 ; i < i_count ; i++)
  {
    o_buffer[2 * i + 0] += do_3band(&_state1, _eqBuffer[2 * i + 0]);
    o_buffer[2 * i + 1] += do_3band(&_state2, _eqBuffer[2 * i + 1]);
  }
}


void EqInstrument::updateEqualizer(bool i_use, float i_b1, float i_b2, float i_b3)
{
  _useEq     = i_use;
  _state1.lg = i_b1;
  _state1.mg = i_b2;
  _state1.hg = i_b3;
  _state2.lg = _state1.lg;
  _state2.mg = _state1.mg;
  _state2.hg = _state1.hg;

//  LOG("Update EQ %d %f %f %f\n", i_use, i_b1, i_b2, i_b3);
}

SimpleInstComponent::SimpleInstComponent():
    PlayerBase(INST_SIMPLE, "", 0.5f, 1.0f),
    _fadeDuration(0.0f),
    _strategy(e_strategy_tous)
{

}

SimpleInstComponent::SimpleInstComponent(EInstrumentType i_type):
  PlayerBase(i_type, "", 0.5f, 1.0f),
  _fadeDuration(0.0f),
  _strategy(e_strategy_tous)
{

}

SimpleInstComponent::~SimpleInstComponent()
{
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    if(*it != NULL)
    {
      delete *it;
    }
  }
}


void SimpleInstComponent::setStrategy(int32_t i_strategy)
{
  _strategy = (i_strategy == e_strategy_alea) ? e_strategy_alea : e_strategy_tous;
}

int32_t SimpleInstComponent::getStrategy() const
{
  return static_cast<int32_t>(_strategy);
}

void SimpleInstComponent::trigger(uint8_t i_velocity, float i_volume)
{
  float resultVolume = i_volume * _volume * _volumeLaw.getValue(i_velocity);
  // LOG("Trigger Simple instrument %d %f (%f, vl %f) strat %d\n", i_velocity, i_volume, resultVolume, _volumeLaw.getValue(i_velocity), _strategy);

  size_t selectedSound = 0;
  if(_strategy == e_strategy_alea)
  {
    size_t eligibleSoundCount = 0;
    for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
    {
      if(*it != NULL && i_velocity >= (*it)->_minVelocity && i_velocity <= (*it)->_maxVelocity)
      {
        eligibleSoundCount++;
      }
    }

    if(eligibleSoundCount == 0)
    {
      return;
    }
    selectedSound = static_cast<size_t>(rand()) % eligibleSoundCount;
  }

  size_t currentSound = 0;
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    if(*it != NULL && i_velocity >= (*it)->_minVelocity && i_velocity <= (*it)->_maxVelocity)
    {
      if(_strategy != e_strategy_alea || currentSound == selectedSound)
      {
        (*it)->addActiveSound(resultVolume, 1.0f, i_velocity);
        if(_strategy == e_strategy_alea)
        {
          break;
        }
      }
      currentSound++;
    }
  }
}


void SimpleInstComponent::fade(uint8_t i_velocity)
{
  if(_fadeDuration != 0)
  {
    //LOG("Start fade %s!\n", _name.c_str());
    for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
    {
      if(i_velocity >= (*it)->_minVelocity && i_velocity <= (*it)->_maxVelocity)
      {
        (*it)->startFade();
      }
    }
  }
}

void SimpleInstComponent::updateFade(float i_newFade)
{
  _fadeDuration = i_newFade;
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    (*it)->updateFade(i_newFade);
  }
}

void SimpleInstComponent::updatePan(float i_newPan)
{
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    (*it)->updatePan(i_newPan);
  }
}

void SimpleInstComponent::command(const unsigned char i_command, const unsigned char /* i_note */, const unsigned char i_velocity)
{
//  printf("%10s : simple command 0x%02X velocity %d (%d), volume %f\n", _name.c_str(),
//      i_command,
//      i_velocity,
//      uint32_t(_soundList.size()),
//      _volume);
  if((i_command & 0xF0) == 0x90) //note on
  {
    trigger(i_velocity);
  }
  else if(i_command == 0xA9 && i_velocity == 0x7F && _fadeDuration != 0.0f)
  {
    fade(i_velocity);
  }
}

void SimpleInstComponent::getFrames(float* o_buffer, unsigned int i_count)
{
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->getFrames(o_buffer, i_count);
    }
  }
}


void SimpleInstComponent::updateAttack(VectorFloat* i_pVector)
{
  for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->_pInstrumentAttack = i_pVector;
    }
  }
}

void SimpleInstComponent::updateAttack(VectorFloatAutoPtr i_vector)
{
  updateAttack(i_vector.get());
  _attackVector = i_vector;
}


SimpleInstrument::SimpleInstrument(EInstrumentType i_type):
    SimpleInstComponent(i_type)
{
}

void SimpleInstrument::getFrames(float* o_buffer, unsigned int i_count)
{
  if(_useEq)
  {
    memset(_eqBuffer, 0, sizeof(_eqBuffer));
    uint32_t nDone = 0;
    uint32_t cnt   = i_count;
    while(cnt != 0)
    {
      uint32_t n = std::min(cnt, uint32_t(SOUND_CHUNK * CHANNELS));
      SimpleInstComponent::getFrames(_eqBuffer, n);

      equalize(&o_buffer[CHANNELS * nDone], n);

      cnt -= n;
      nDone   += n;
    }
  }
  else
  {
    SimpleInstComponent::getFrames(o_buffer, i_count);
  }
}


void SimpleInstrument::updateEq(bool i_use, float i_b1, float i_b2, float i_b3)
{
  updateEqualizer(i_use, i_b1, i_b2, i_b3);
}

GroupInstrument::GroupInstrument():
    PlayerBase(INST_GROUP, "group_inst", 0.5f, 1.0f)
{

}

GroupInstrument::~GroupInstrument()
{
  for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
  {
    if(*it != NULL)
    {
      delete (*it);
    }
  }
  _instruments.clear();
}

void GroupInstrument::command(const unsigned char i_command, const unsigned char /*i_note*/, const unsigned char i_velocity)
{
  if((i_command & 0xF0) == 0x90) //note on
  {
    for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
    {
      if(*it != NULL)
      {
        (*it)->trigger(i_velocity, _volume);
      }
    }
  }
  else if(i_command == 0xA9 && i_velocity == 0x7F)
  {
    for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
    {
      if(*it != NULL)
      {
        (*it)->fade(i_velocity);
      }
    }
  }
}

void GroupInstrument::getInstFrames(float* o_buffer, unsigned int i_count)
{
  for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->getFrames(o_buffer, i_count);
    }
  }
}


void GroupInstrument::getFrames(float* o_buffer, unsigned int i_count)
{
  if(_useEq)
  {
    memset(_eqBuffer, 0, sizeof(_eqBuffer));
    uint32_t nDone = 0;
    while(i_count != 0)
    {
      uint32_t n = std::min(i_count, uint32_t(SOUND_CHUNK * CHANNELS));
      getInstFrames(_eqBuffer, n);
      equalize(&o_buffer[CHANNELS * nDone], n);

      i_count -= n;
      nDone   += n;
    }
  }
  else
  {
    getInstFrames(o_buffer, i_count);
  }
}





void GroupInstrument::newEmptyGroup()
{
  float currentFadeDuration = 0.0f;

  if(!_instruments.empty())
  {
    currentFadeDuration = (*_instruments.begin())->_fadeDuration;
  }
  SimpleInstComponent* pSimpleInst = new SimpleInstComponent();
  Context::getInstance().setDefaultVolumeLaw(pSimpleInst->_volumeLaw);

  _instruments.push_back(pSimpleInst);

  updateFloat(currentFadeDuration, -1.0f, _pan);
}

void GroupInstrument::updateFloat(float i_newFadeDuration, float i_newVolume, float i_newPan)
{
  if(i_newFadeDuration != -1.0f || i_newPan != -1.0f)
  {
    for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
    {
      if(i_newFadeDuration != -1.0f && *it != NULL)
      {
        (*it)->updateFade(i_newFadeDuration);
      }
      if(i_newPan != -1.0f && *it != NULL)
      {
        (*it)->updatePan(i_newPan);
      }
    }
  }

  if(i_newVolume != -1.0f)
  {
    _volume = i_newVolume;
  }

  if(i_newPan != -1.0f)
  {
    _pan = i_newPan;
  }
}

void GroupInstrument::updateAttack(VectorFloatAutoPtr i_vector)
{
  for(SimpleInstComponentPtrList::iterator it = _instruments.begin() ; it != _instruments.end() ; ++it)
  {
    (*it)->updateAttack(i_vector.get());
  }

  _attackVector = i_vector;
}

void GroupInstrument::updateEq(bool i_use, float i_b1, float i_b2, float i_b3)
{
  updateEqualizer(i_use, i_b1, i_b2, i_b3);
}

HiHatSoundPlayer::HiHatSoundPlayer(std::string i_name):
    _strategy_random(e_strategy_tous),
    _maxLevel(HIHAT_DEFAULT_PDL_LEVEL),
    _volume(1.0f),
    _name(i_name)
{

}

void HiHatSoundPlayer::setStrategy(int32_t i_strategy)
{
  _strategy_random = (i_strategy == e_strategy_alea) ? e_strategy_alea : e_strategy_tous;
}

int32_t HiHatSoundPlayer::getStrategy() const
{
  return static_cast<int32_t>(_strategy_random);
}

HiHatSoundPlayer::~HiHatSoundPlayer()
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    delete *it;
    *it = NULL;
  }
  _sounds.clear();
}

void HiHatSoundPlayer::stop()
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->stop();
    }
  }
}

void HiHatSoundPlayer::fadeOut(float i_fadeDuration)
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->startFadeOut(i_fadeDuration);
    }
  }
}

void HiHatSoundPlayer::start(float i_hitVolume)
{
  float triggerVolume = i_hitVolume * _volume;
//  LOG("Start HiHat %f (%f*%f)\n", triggerVolume, i_hitVolume, _volume);

  size_t selectedSound = 0;
  if(_strategy_random == e_strategy_alea)
  {
    selectedSound = static_cast<size_t>(rand()) % _sounds.size();
  }

  size_t currentSound = 0;
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      if(_strategy_random == e_strategy_tous || currentSound == selectedSound)
      {
//        LOG(" HH %s\n", (*it)->getName().c_str());
        (*it)->addActiveSound(triggerVolume, i_hitVolume);
        if(_strategy_random == e_strategy_alea)
        {
          break;
        }
      }
      currentSound++;
    }
  }
}


void HHCymbals::start(float i_hitVolume)
{
  for(HHSoundPlayerMap::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(it->second != NULL)
    {
      it->second->start(i_hitVolume);
    }
  }
}

void HHCymbals::insert(uint8_t i_level, HiHatSoundPlayer* i_pPlayer)
{
  //on verifie qu'une cymbale a ce niveau n'existe pas deja
  HHSoundPlayerMap::iterator cymIt = _sounds.find(i_level);
  if(cymIt != _sounds.end() && cymIt->second != NULL)
  {
    delete cymIt->second;
    cymIt->second = NULL;
  }

  _sounds[i_level]    = i_pPlayer;
  _currentCymbalSound = _sounds.end();
}

HihatPlayer::HihatPlayer():
  PlayerBase(INST_HIHAT, "", 0.5f, 1.0f),
  _pedalNote(0)
{

}

void HihatPlayer::command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity)
{
  if(i_note == _pedalNote && (i_command & 0xF0) == 0xB0)
  {
//    LOG("pedal level %02X (%s)\n", i_velocity, _name.c_str());
    _cymbalSounds.managePedalLevel(i_velocity);
  }
  else if((i_command & 0xF0) == 0x90)
  {
    if(std::find(_hitNotes.begin(), _hitNotes.end(), i_note) != _hitNotes.end())
    {
//      LOG("hit hihat n=0x%02X v=0x%02X\n", i_note, i_velocity);

      _cymbalSounds.manageHit(_volumeLaw.getValue(i_velocity) * _volume);
    }
    else
    {
      LOG("Pas trouve de note correspondante (pdl : %02X) pour c=%02x n=%02X : ", _pedalNote, i_command, i_note);
      for(NoteList::iterator it = _hitNotes.begin() ; it != _hitNotes.end() ; ++it)
      {
        LOG("%02x ", *it);
      }
      LOGSTR("\n");
    }
  }
}

void HihatPlayer::updateVolume(float i_volume)
{
  _volume = i_volume;
}

HHCymbals::HHCymbals():
  _pedalLevel(0),
  _autoLevelIndex(-1),
  _autolevelVelocity(0),
  _locked(false),
  _pedalLevelBeforeLock(255),
 _autolevelThreshold(0),
 _autolevelEnable(false)
{
  _currentCymbalSound = _sounds.end();
}


HHCymbals::~HHCymbals()
{
  for(HHSoundPlayerMap::iterator iter = _sounds.begin() ; iter != _sounds.end() ; ++iter )
  {
    delete iter->second;
    iter->second = NULL;
  }
  _sounds.clear();
  _currentCymbalSound = _sounds.end();
}

void HHCymbals::applyPedalLevel(uint8_t i_level)
{
  //si on n'a pas de niveau courant
  if(_currentCymbalSound == _sounds.end())
  {
//    LOGSTR("Pas de niveau courant!\n");

    _currentCymbalSound = _sounds.lower_bound(i_level);
    if(_currentCymbalSound == _sounds.end())
    {
      _currentCymbalSound = --_sounds.end();
    }
//    LOG("Pas de niveau courant : dernier son %02X\n", _currentCymbalSound->first);
  }
  else
  {
//    LOG("ancien niveau 0x%02X, chercher pour 0x%02X\n", _currentCymbalSound->first, i_level);
    HHSoundPlayerMap::iterator oldSound = _currentCymbalSound;

    _currentCymbalSound = _sounds.lower_bound(i_level);
    if(_currentCymbalSound == _sounds.end())
    {
      _currentCymbalSound = --_sounds.end();
//      LOG("Niveau non trouve, prendre le dernier 0x%02X\n", _currentCymbalSound->first);
    }
    else
    {
//      LOG("Trouve nouveau niveau 0x%02X a partir de 0x%02X\n", _currentCymbalSound->first, i_level);
    }

    if(oldSound != _currentCymbalSound)
    {
      //on ne peut declencher un son sur mouvement de pedale que s'il y en a un en cours
      if(oldSound != _sounds.end() && oldSound->second != NULL)
      {
        if(_currentCymbalSound->second != NULL)
        {
          //declencher un nouveau son a partir du son courant
//          LOG("Declenchement par puissance de 0x%02X a partir du son courant 0x%02X\n", _currentCymbalSound->first, oldSound->first);

          _currentCymbalSound->second->triggerFromPower(*(oldSound->second));

//          LOG("Fondu en fermeture de 0x%02X\n", oldSound->first);
          oldSound->second->fadeOut(HIHAT_SOUND_TRANSFER_FADE_DURATION);
        }
      }
    }
//    LOG("Nouveau niveau : 0x%02X\n", _currentCymbalSound->first);
  }
}

void HHCymbals::managePedalLevel(uint8_t i_level)
{
  uint8_t level = i_level;
//  LOG("Manage Pdl %d\n", i_level);
  if(_locked == false)
  {
    //s'il y a des sons
    if(_sounds.size() != 0)
    {
      if(_autoLevelIndex != -1 && _autoLevelIndex < (int32_t)_sounds.size() && (_autolevelEnable && i_level <= _autolevelThreshold))
      {
        if(_pedalLevel != _autolevelVelocity)
        {
          level = _autolevelVelocity;
          applyPedalLevel(level);
        }
      }
      else
      {
        applyPedalLevel(i_level);
      }
    }
  }

  _pedalLevel = level;
}

void HHCymbals::manageHit(float i_hitVolume)
{
  if(!_sounds.empty())
  {
    if(_currentCymbalSound == _sounds.end())
    {
      _currentCymbalSound = _sounds.begin();
    }
    if(_currentCymbalSound->second != NULL)
    {
//      LOG("Hit HH lvl 0x%02X %s v=%f\n", _currentCymbalSound->first, _currentCymbalSound->second->_name.c_str(), i_hitVolume);
      _currentCymbalSound->second->start(i_hitVolume);
    }
  }
}

void HHCymbals::setAutolevelRef(int32_t i_index)
{
  if(i_index < (int32_t)_sounds.size())
  {
    _autoLevelIndex = i_index;

    HHSoundPlayerMap::iterator it = _sounds.begin();
    std::advance(it, _autoLevelIndex);
    _autolevelVelocity = it->first;
  }
  else
  {
    _autoLevelIndex = -1;
  }
}

void HHCymbals::lock(bool i_lock)
{
  if(i_lock)
  {
//    LOG("Gestion lock autolevel=%d locked=%d pedalLavel=%d autovelo=%d\n", _autoLevelIndex, _locked, _pedalLevel, _autolevelVelocity)
    if(_autoLevelIndex != -1 && _locked == false && _pedalLevel != _autolevelVelocity)
    {
//      LOG("AutoLock : %d\n", _autolevelVelocity);
      applyPedalLevel(_autolevelVelocity);
      _pedalLevelBeforeLock = _pedalLevel;
      _pedalLevel = _autolevelVelocity;
      _locked     = true;
    }
  }
  else if(_locked == true)
  {
    //LOG("Retablir pedale, niveau : %d\n", _pedalLevel);
    _pedalLevel = _pedalLevelBeforeLock;
    applyPedalLevel(_pedalLevel);
    _locked = false;
  }
}

void HHCymbals::resetPedalIterator()
{
  _currentCymbalSound = _sounds.end();
  managePedalLevel(_pedalLevel);
}

void HHCymbals::updatePan(float i_pan)
{
  float volL = 1.0f  - i_pan;
  float volR = i_pan;
  for(HHSoundPlayerMap::iterator it = begin() ; it != end() ; ++it)
  {
    if(it->second != NULL)
    {
      for(SoundPlayerVector::iterator sndit = it->second->_sounds.begin() ; sndit != it->second->_sounds.end() ; ++sndit)
      {
        if(*sndit != NULL)
        {
          if(i_pan != -1.0f)
          {
            (*sndit)->_volumeL = volL;
            (*sndit)->_volumeR = volR;
          }
        }
      }
    }
  }
}

void HihatPlayer::getInstFrames(float* o_buffer, unsigned int i_count)
{
  for(HHSoundPlayerMap::iterator it = _cymbalSounds.begin() ; it != _cymbalSounds.end() ; ++it)
  {
    if(it->second != NULL)
    {
      it->second->getFrames(o_buffer, i_count);
    }
  }
}

void HihatPlayer::getFrames(float* o_buffer, unsigned int i_count)
{
  if(_useEq)
  {
    memset(_eqBuffer, 0, sizeof(_eqBuffer));
    uint32_t nDone = 0;
    while(i_count != 0)
    {
      uint32_t n = std::min(i_count, uint32_t(SOUND_CHUNK * CHANNELS));
      getInstFrames(_eqBuffer, n);
      equalize(&o_buffer[CHANNELS * nDone], n);

      i_count -= n;
      nDone   += n;
    }
  }
  else
  {
    getInstFrames(o_buffer, i_count);
  }
}

void HihatPlayer::resetNoteMapping(const NoteList& i_notes)
{
  //LOG("reset note mapping (%d)!\n", i_notes.size());
  _hitNotes.clear();
  for(NoteList::const_iterator it = i_notes.begin() ; it != i_notes.end() ; ++it)
  {
    _hitNotes.push_back(*it);
  }
}

void HihatPlayer::updateAttack(VectorFloatAutoPtr i_vector)
{
  for(HHSoundPlayerMap::iterator it = _cymbalSounds.begin() ; it != _cymbalSounds.end() ; ++it)
  {
    SoundPlayerVector& sounds = (*it->second)._sounds;
    for(SoundPlayerVector::iterator sit = sounds.begin() ; sit != sounds.end() ; ++sit)
    {
      (*sit)->_pInstrumentAttack = i_vector.get();
    }
  }

  _attackVector = i_vector;
}


void HihatPlayer::updateEq(bool i_use, float i_b1, float i_b2, float i_b3)
{
  updateEqualizer(i_use, i_b1, i_b2, i_b3);
}

void HiHatSoundPlayer::triggerFromPower(HiHatSoundPlayer& i_baseSound)
{
  //on se base sur le premier son pour la gestion des declenchements sur puissance
  if(_sounds.size() != 0 && _sounds[0] != NULL && i_baseSound._sounds.size() != 0 && i_baseSound._sounds[0] != NULL)
  {
    SoundPlayer& sound      = *(_sounds[0]);
    SoundPlayer& base_sound = *(i_baseSound._sounds[0]);

    SPowerBuffer* powBuffer      = sound.getPowerBuffer();
    SPowerBuffer* base_powBuffer = base_sound.getPowerBuffer();
    if(powBuffer != NULL && powBuffer->nElems != 0 && base_powBuffer != NULL && base_powBuffer->nElems != 0)
    {
      float volumeFactor     = _volume * sound._volume;
      float baseVolumeFactor = i_baseSound._volume * base_sound._volume;

//      LOG("Trigger From Power from %f %f\n", volumeFactor, baseVolumeFactor);

//      LOG("Nombre de sons a transferer : %d\n", base_sound.getSoundCount());
      for(uint32_t i = 0 ; i < base_sound.getSoundCount() ; i++)
      {
        uint32_t base_sampleres = base_sound.getPowerSampleResolution();
        if(base_sampleres != 0)
        {
          uint32_t powerIndex = base_sound.getActiveContext(i)._pc / base_sampleres / 2;  // / 2 : stereo
          float    basePower  = 0.0f;

          if(powerIndex < base_powBuffer->nElems)
          {
            basePower = (*base_powBuffer)[powerIndex] * baseVolumeFactor;

            size_t b2 = powBuffer->nElems - 1;
//            LOG(" Snd %d (step=%d %d) pow %f - %d %f - %f >= %f ?\n", i, base_sound.getActiveContext(i)._step, base_sound.getActiveContext(i)._pc,  basePower, powerIndex, (*base_powBuffer)[powerIndex], basePower, (*powBuffer)[0] * volumeFactor);

            //recherche binaire : les puissances sont dans l'ordre decroissant
            if(basePower <= (*powBuffer)[b2] * volumeFactor)
            {
              //on ne declenche pas de nouveau son
            }
            else if(basePower >= (*powBuffer)[0] * volumeFactor)
            {
              //on declenche les sons au debut
              float paramVol = base_sound.getActiveContext(i)._paramVolume;
              float curVol   = paramVol * _volume;
              uint32_t attackFactorIndex = base_sound.getActiveContext(i)._factorOffset;
              for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
              {
                (*it)->addActiveSoundAt(0, attackFactorIndex, curVol, paramVol);
              }
            }
            else
            {
              //balises dans le son de destination
              size_t b1;
              b1 = 0;
              bool done = false;
              while(!done)
              {
//                LOG("%d (%f) ; %d (%f)\n", b1, (*powBuffer)[b1] * volumeFactor, b2, (*powBuffer)[b2] * volumeFactor);
                if(std::abs(int32_t(b2) - int32_t(b1)) <= 1)
                {
                  done = true;
                  //TODO : choisir entre b1 et b2
                  size_t bestIdx = b2;

                  uint32_t sampleres = sound.getPowerSampleResolution();
                  uint32_t pos       = bestIdx * sampleres * 2; //* 2 : stereo

                  float paramVol = base_sound.getActiveContext(i)._paramVolume;
                  float curVol   = paramVol * _volume;
                  uint32_t attackFactorIndex = base_sound.getActiveContext(i)._factorOffset;

//                  LOG(" Declenchement paramVol=%f curVol=%f attIdx=%d ts: ", paramVol, curVol, attackFactorIndex);
                  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
                  {
                    (*it)->addActiveSoundAt(pos, attackFactorIndex, curVol, paramVol, S_FADING_IN, HIHAT_SOUND_TRANSFER_FADE_DURATION);
                  }

//                  LOG(" Demarrage depuis puissance : source %f%% (%d %f), destination %f%% (%d %f)\n",
//                      100.0f * base_sound.getActiveContext(i)._pc / (float)(base_sound.getSampleCount()!=0 ? base_sound.getSampleCount() : 1),
//                      powerIndex,
//                      (*base_powBuffer)[powerIndex],
//                      100.0 * pos / (float)(sound.getSampleCount()!=0 ? sound.getSampleCount() : 1),
//                      bestIdx,
//                      (*powBuffer)[bestIdx]);
                }
                else
                {
                  size_t bt = (b2 + b1) / 2;

                  if(basePower >= (*powBuffer)[bt] * volumeFactor)
                  {
                    b2 = bt;
                  }
                  else
                  {
                    b1 = bt;
                  }
                }
              }
            }
          }
          else
          {
            LOG("powerIndex trop loin : %d / %d (pc %d, res %d)\n", powerIndex, base_powBuffer->nElems, base_sound.getActiveContext(i)._pc, base_sampleres);
          }
        }
        else
        {
          LOG("pb de resolution de puissance : %d\n", base_sampleres);
        }
      }
    }
    else
    {
      LOGSTR("Pb puissance\n");
    }
  }
}

void HiHatSoundPlayer::getFrames(float* o_buffer, unsigned int i_count)
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->getFrames(o_buffer, i_count);
    }
  }
}

HiHatPedal::HiHatPedal():
  SimpleInstrument(INST_HHPDL),
  _pedalNote(0)
{
}



bool HiHatPedal::SHiHatClose::manageLevel(uint8_t i_level, float& o_volume, float& o_mvSpeed)
{
  //LOG("SHiHatClose::manageLevel (%d %d)\n", _openThreshold, _closeThreshold);
  bool closed = false;
  o_mvSpeed = -1.0f;
  if(_openThreshold !=  _closeThreshold)
  {
    if(_hhStatus == HHS_UNDEF)
    {
      //memoriser l'etat
      _prevLevel = i_level;
      gettimeofday(&_prevLevelTime, NULL);

      if(i_level <= _openThreshold)
      {
        _hhStatus = HHS_OPEN;
      }
      else if(i_level >= _closeThreshold)
      {
        _hhStatus = HHS_CLOSE;
      }
    }
    else
    {
      if(_hhStatus == HHS_CLOSE)
      {
        if(i_level <= _openThreshold)
        {
          _hhStatus = HHS_OPEN;

          //memoriser le premier etat ouvert
          gettimeofday(&_prevLevelTime, NULL);
          _prevLevel = i_level;

//          LOG("================ OUVRIR ================\n");
        }
      }
      else if(_hhStatus == HHS_OPEN)
      {
        struct timeval time;
        gettimeofday(&time, NULL);

        if(i_level >= _closeThreshold)
        {
          _hhStatus = HHS_CLOSE;

          struct timeval elapsed;

          //temps ecoule
          elapsed = time - _prevLevelTime;

          //vitesse de fermeture (unite / us)
          float closeSpeed = 1000.0F * (float)((long)i_level - (long)_prevLevel) / (float)(elapsed.tv_sec * 1000000L + elapsed.tv_usec);
          o_mvSpeed = closeSpeed;
//          LOG("================= Fermeture %d -> %d en %ldus : %f u/ms\n", _prevLevel, i_level, elapsed.tv_sec * 1000000L + elapsed.tv_usec, closeSpeed);

          if(closeSpeed >= _volumeLawf.law.rbegin()->first)
          {
            o_volume = _volumeLawf.law.rbegin()->second;
          }
          else
          {
            o_volume = _volumeLawf.getValue(closeSpeed);
          }
          closed   = true;
        }

        _prevLevelTime = time;
        _prevLevel     = i_level;
      }
    }
  }

  return closed;
}


void HiHatPedal::command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity)
{
  if(i_note == _pedalNote && (i_command & 0xF0) == 0xB0)
  {
    //LOG("============== Gestion Pedale %d note %d (%d) =============== \n", i_velocity, i_note, _pedalNote);
    float vol = 0.0f;
    float mvSpeed = 0.0f;
    if(_pdlLevelMngr.manageLevel(i_velocity, vol, mvSpeed))
    {
      //transmettre la vitesse au gestionnaire
      QMessage qm;
      qm.id = MID_HHPDL_MOVE_SPEED;
      qm.u.f = mvSpeed;
      qsend(Context::getInstance()._cfgQueueFd, qm);
      LOG("======================== Indiquer fermeture %f\n", mvSpeed);

      float resultVolume = vol * _volume;
      //LOG("Trigger pedal instrument %d %f (%f)\n", i_velocity, vol, resultVolume);
      for(SimpleSoundPlayerPtrList::iterator it = _soundList.begin() ; it != _soundList.end() ; ++it)
      {
        (*it)->addActiveSound(resultVolume, 1.0f, i_velocity);
      }
    }
  }
}


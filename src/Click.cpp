/*
 * Click.cpp
 *
 *  Created on: 27 nov. 2018
 *      Author: NEi-PC7
 */

#include "Click.h"
#include "utils.h"


ClickPlayer::ClickPlayer()
{
  _nextSndIt = _players.begin();
}

ClickPlayer::~ClickPlayer()
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      delete *it;
    }
  }
  _players.clear();
  _sounds.clear();
}

void ClickPlayer::addSound(SoundPlayer* i_pSoundPlayer)
{
  _sounds.push_back(i_pSoundPlayer);

  //pas d'attaque pour les metronomes
  i_pSoundPlayer->_pInstrumentAttack = &_metronomeAttack;

  //balance centree
  i_pSoundPlayer->updatePan(0.5f);
}

void ClickPlayer::playAndNext(float i_volume)
{
  if(_players.size() != 0)
  {
    if(_nextSndIt != _players.end() && (*_nextSndIt).player != NULL)
    {
      (*_nextSndIt).player->addActiveSound(i_volume * (*_nextSndIt).volume);
    }

    if(_nextSndIt == _players.end())
    {
      _nextSndIt = _players.begin();
    }
    else
    {
      ++_nextSndIt;

      if(_nextSndIt == _players.end())
      {
        _nextSndIt = _players.begin();
      }
    }
  }
}

void ClickPlayer::getFrames(float* o_pBuffer, uint32_t i_nFrames)
{
  for(SoundPlayerVector::iterator it = _sounds.begin() ; it != _sounds.end() ; ++it)
  {
    if(*it != NULL)
    {
      (*it)->getFrames(o_pBuffer, i_nFrames);
    }
  }
}

void ClickPlayer::reset()
{
  _nextSndIt = _players.begin();
}

void ClickPlayer::setSoundMapping(SndDefVector& i_mapping)
{
  _players.clear();
  for(unsigned int i = 0 ; i < i_mapping.size() ; i++)
  {
    //gestion des "trous"
    if(i_mapping[i].n == -1)
    {
      _players.push_back(SSndInfo(0.0f, NULL));
    }
    else if(i_mapping.size() != 0)
    {
      _players.push_back(SSndInfo(i_mapping[i].volume,
                                 (uint32_t)i_mapping[i].n < _sounds.size() ? _sounds[i_mapping[i].n] : _sounds[0]));
    }
  }
  reset();
}

Click::Click():
  _active(false),
  _clickVolume(1.0f)
{
  memset(&_nextClickDate  , 0, sizeof(struct timeval));
  memset(&_latestClickDate, 0, sizeof(struct timeval));
  memset(&_clickPeriod    , 0, sizeof(struct timeval));
}

Click::~Click()
{

}

void Click::getFrames(float* o_pBuffer, uint32_t i_nFrames)
{
  if(_active == true)
  {
    //determiner s'il faut activer un son
    struct timeval now;
    gettimeofday(&now, NULL);
    if(TV_NOT_NULL(_clickPeriod) != 0 && (_nextClickDate <= now))
    {
      _clickPlayer.playAndNext(_clickVolume);
      _latestClickDate = _nextClickDate;

      //rattrapper un eventuel retard
      while(_nextClickDate <= now)
      {
        _nextClickDate += _clickPeriod;
      }
    }

    _clickPlayer.getFrames(o_pBuffer, i_nFrames);
  }
}

void Click::activate(bool i_activate)
{
  if(i_activate != _active)
  {
    _active = i_activate;
    if(_active == true)
    {
      //commencer au debut
      _clickPlayer.reset();

      if(TV_NOT_NULL(_clickPeriod))
      {
        gettimeofday(&_nextClickDate, NULL);
      }
    }
  }
}

void Click::setBeatPeriod(struct timeval i_period)
{
  if(TV_NOT_NULL(i_period))
  {
    _clickPeriod   = i_period;
    _nextClickDate = _latestClickDate + _clickPeriod;
  }
}


void Click::setSoundMapping(SndDefVector& i_mapping)
{
  _clickPlayer.setSoundMapping(i_mapping);
}

void Click::addSound(SoundPlayer* i_pSoundPlayer)
{
  _clickPlayer.addSound(i_pSoundPlayer);
}

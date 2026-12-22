/*
 * Click.h
 *
 *  Created on: 27 nov. 2018
 *      Author: NEi-PC7
 */

#ifndef SRC_CLICK_H_
#define SRC_CLICK_H_

#include "ItemPlayer.h"
#include <time.h>

struct SSoundDef
{
    int   n;
    float volume;
    SSoundDef(int i_n, float i_volume):
      n(i_n),
      volume(i_volume){}
};
typedef std::vector<SSoundDef> SndDefVector;

struct SSndInfo
{
    float        volume;
    SoundPlayer* player;

    SSndInfo(float i_volume, SoundPlayer* i_pSndPlayer):
      volume(i_volume),
      player(i_pSndPlayer){}
};


typedef std::vector<SSndInfo>  SndInfoVector;

class ClickPlayer
{
  public:
    ClickPlayer();
    virtual ~ClickPlayer();

    void addSound(SoundPlayer* i_pSoundPlayer);
    void getFrames(float* o_pBuffer, uint32_t i_nFrames);
    void playAndNext(float i_volume);
    void reset();
    void setSoundMapping(SndDefVector& i_mapping);

  public:
    SndInfoVector               _players;

  private:
    SoundPlayerVector           _sounds;
    SndInfoVector::iterator     _nextSndIt;
    VectorFloat                 _metronomeAttack; //Attention : vide, et ne pas toucher !
};

class Click
{
  public:
    Click();
    virtual ~Click();
    void getFrames(float* o_pBuffer, uint32_t i_nFrames);
    void activate(bool i_activate = true);
    void setBeatPeriod(struct timeval i_period);
    void setSoundMapping(SndDefVector& i_mapping);
    void addSound(SoundPlayer* i_pSoundPlayer);

  private:
    ClickPlayer                 _clickPlayer;
    struct timeval              _nextClickDate;
    struct timeval              _latestClickDate;
    struct timeval              _clickPeriod;
    bool                        _active;

  public:
    float                       _clickVolume;
};

#endif /* SRC_CLICK_H_ */

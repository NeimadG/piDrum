

#ifndef __ItemPlayer__H
#define __ItemPlayer__H


#include <stdio.h>
#include <stdlib.h>
#include <list>
#include "SoundItem.h"
#include "Types.h"
#include <vector>
#include "sndDefs.h"
#include "EQ.h"

#define MAX_ACTIVE_SOUNDS 32
#define HIHAT_DEFAULT_PDL_LEVEL 255


enum EStep
{
  S_IDLE,
  S_PLAYING,
  S_FADING_OUT,
  S_FADING_IN,
};

enum EType
{
  T_NORMAL,
  T_ONE_ACTIVE
};

enum EInstrumentType
{
  INST_UNDEFINED,
  INST_SIMPLE,
  INST_HIHAT,
  INST_GROUP,
  INST_HHPDL,
};

struct SAttackPoint
{
  uint32_t pcLastIndex;
  float    a;
  float    b;
};

#define ATTACK_POINTS_COUNT 2
struct SAttack
{
  SAttackPoint attackPoints[ATTACK_POINTS_COUNT];
  int32_t      index;

  SAttack() : index(0){}
  void reset()
  {
    index = -1;
  }

  float getFactor(uint32_t i_position)
  {
    float factor = 1.0f;
    if(index != -1)
    {
      if(i_position >= attackPoints[index].pcLastIndex)
      {
        if(index == ATTACK_POINTS_COUNT - 1)
        {
          index = -1;
        }
        else
        {
          index++;
        }
      }

      if(index != -1)
      {
        factor = attackPoints[index].a * i_position + attackPoints[index].b;
      }
    }

    return factor;
  }
};


struct SPlayingContext
{
  public:
    int          _id;
    float        _volumeL;
    float        _volumeR;
    float        _paramVolume;
    unsigned int _pc;
    EStep        _step;
    uint32_t     _startFadeSample;
    uint32_t     _lastFadeSample;
    uint32_t     _factorOffset;

    //donnees pour la moderation de l'attaque
    // modulation = A.t + B
    float        _attackA;
    float        _attackB;
    SAttack      _attack;

    SPlayingContext():
      _id(0),
      _volumeL(1.0f),
      _volumeR(1.0f),
      _paramVolume(1.0f),
      _pc(0),
      _step(S_IDLE),
      _startFadeSample(0),
      _lastFadeSample(0),
      _factorOffset(0),
      _attackA(0.0f),
      _attackB(0.0f)
    {}

    void reset()
    {
      _volumeL          = 1.0f;
      _volumeR          = 1.0f;
      _paramVolume      = 1.0f;
      _pc               = 0;
      _step             = S_IDLE;
      _startFadeSample  = 0;
      _lastFadeSample   = 0;
      _factorOffset     = 0;
      _attackA          = 0.0f;
      _attackB          = 0.0f;
      _attack.reset();
    }

    void setAttackParameters(float i_a, float i_b)
    {
      _attackA          = i_a;
      _attackB          = i_b;
    }

    void startFade(uint32_t i_fadeSamplesCount, uint32_t i_sampleCount, EStep i_step = S_FADING_OUT);
};

class SoundPlayer
{
  protected:
    std::string         _name;
    SoundItemAutoPtr    _sound;
    EType               _type;
    SPlayingContext     _contexts[MAX_ACTIVE_SOUNDS];
    SPlayingContext*    _activeContexts[MAX_ACTIVE_SOUNDS];
    uint32_t            _activeSoundCount;

    //utilise temporairement et dans une classe a la fois pour reinitialiser les sons finis
    static int          _finishedSounds[MAX_ACTIVE_SOUNDS];
    static unsigned int _finishedSoundsCount;

    float               _fadeFactor;
    float               _fadeSampleCount;
    AttackTable         _attackTable;

  public:
    float               _volume;
    float               _volumeL;
    float               _volumeR;

    //commun a tous les sons
    static VectorFloatAutoPtr  _attackPatternAPtr;
    //attaque specifique, utiliser la statique si NULL
    VectorFloat*               _pInstrumentAttack; //non possede par cette classe


  private:
    void computeAttackParam(SAttack& o_attackParams, uint8_t i_velocity);

  public:
    SoundPlayer();
    SoundPlayer(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration);
    void reset(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration);
    void getFrames(float* o_buffer, unsigned int i_count);
    void addActiveSound(float i_volumeFactor, float i_paramVol = 1.0f, uint8_t i_velocity = 0);
    void addActiveSoundAt(uint32_t i_soundPos, uint32_t i_attackFactorOffset, float i_volume, float i_paramVol = 1.0f, EStep i_step = S_PLAYING, float i_fadeDuration = 0.0f);
    const std::string& getName() const {return _name;}
    void startFade();
    void startFadeIn(float i_fadeDuration);
    void startFadeOut(float i_fadeDuration);
    void stop();
    uint32_t getSoundCount() { return _activeSoundCount;}
    void updateFade(float i_fadeDuration);
    bool isValid() const {return _sound.get() != NULL;}
    uint32_t isActive() const {return _activeSoundCount != 0;}
    void updatePan(float i_pan);
    SPowerBuffer* getPowerBuffer() {if(_sound.get() != NULL)
                                      return &(_sound->_powerBuffer);
                                    else
                                      return NULL;}
    uint32_t getPowerSampleResolution() { if(_sound.get() != NULL)
                                            return _sound->getPowerSampleResolution();
                                          else
                                            return 0;}
    uint32_t getSampleCount() { if(_sound.get() != NULL)
                                  return _sound->_buffer.nElems;
                                else
                                  return 0;}

    void applyDecPower(uint32_t i_powerSmplResolution);

    inline SPlayingContext& getActiveContext(int i) {return *_activeContexts[i];}
    inline void setAttackTable(AttackTable& i_source) {_attackTable = i_source;}
    void printActivity(const char* prefix);
    void mix(SoundPlayer const *i_sndPlayer);
    std::string const & getFileName(){return _sound->getFileName();}
};

typedef std::auto_ptr<SoundPlayer> SoundPlayerAutoPtr;
typedef std::vector<SoundPlayer*>  SoundPlayerVector;

class PlayerBase
{
  private:
    EInstrumentType    _type;
  public:
    std::string        _name;
    float              _pan;
    float              _volume;
    VolumeLaw          _volumeLaw;
    VectorFloatAutoPtr _attackVector; //attention : instance unique devant etre geree par l'objet de plus haut niveau
    PlayerBase(EInstrumentType i_type, std::string i_name, float i_pan, float i_volume);
    virtual ~PlayerBase(){}
    virtual void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity) = 0;
    virtual void getFrames(float* o_buffer, unsigned int i_count) = 0;
    virtual void resetNoteMapping(const NoteList& /*i_notes*/){}
    virtual void updateAttack(VectorFloatAutoPtr i_vector) = 0;
    const std::string& getName() const {return _name;}
    EInstrumentType    getType() const { return _type; }
};

class SimpleSoundPlayer : public SoundPlayer
{
  public:
    uint8_t     _minVelocity;
    uint8_t     _maxVelocity;

    SimpleSoundPlayer(std::string i_name, SoundItemAutoPtr& i_sound, EType i_type, float i_fadeDuration);
};

typedef std::list<SimpleSoundPlayer*> SimpleSoundPlayerPtrList;


class EqInstrument
{
  public:
    bool _useEq;

  protected:
    static float _eqBuffer[SOUND_CHUNK * CHANNELS];

  private:
    EQSTATE _state1;
    EQSTATE _state2;

  public:
    EqInstrument();
    virtual ~EqInstrument(){}
    virtual void equalize(float* o_buffer, unsigned int i_count);
    void updateEqualizer(bool i_use, float i_b1, float i_b2, float i_b3);
};

class SimpleInstComponent : public PlayerBase
{
  public:
    float                    _fadeDuration;
    SimpleSoundPlayerPtrList _soundList;
    EStrategy                _strategy;

    SimpleInstComponent();
    SimpleInstComponent(EInstrumentType i_type);
    virtual ~SimpleInstComponent();

    void setStrategy(int32_t i_strategy);
    int32_t getStrategy() const;
    void trigger(uint8_t i_velocity, float i_volume = 1.0f);
    void fade(uint8_t i_velocity);
    void updateFade(float i_newFade);
    void updatePan(float i_newPan);
    virtual void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity);
    virtual void getFrames(float* o_buffer, unsigned int i_count);
    void updateAttack(VectorFloat* i_pVector);
    virtual void updateAttack(VectorFloatAutoPtr i_vector);
    virtual void updateEq(bool /*i_use*/, float /*i_b1*/, float /*i_b2*/, float /*i_b3*/){}
};

class SimpleInstrument : public SimpleInstComponent, public EqInstrument
{
  public:
    SimpleInstrument(){}
    SimpleInstrument(EInstrumentType i_type);
    virtual ~SimpleInstrument(){}
    virtual void getFrames(float* o_buffer, unsigned int i_count);
    virtual void updateEq(bool i_use, float i_b1, float i_b2, float i_b3);
};

typedef std::auto_ptr<SimpleInstComponent> SimpleInstComponentAutoPtr;
typedef std::list<SimpleInstComponent*> SimpleInstComponentPtrList;

class GroupInstrument : public PlayerBase, public EqInstrument
{
  public:
    SimpleInstComponentPtrList _instruments;

    GroupInstrument();
    ~GroupInstrument();
    virtual void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity);
     void getInstFrames(float* o_buffer, unsigned int i_count);
    virtual void getFrames(float* o_buffer, unsigned int i_count);

    void newEmptyGroup();

    void updateFloat(float i_newFadeDuration, float i_newVolume, float i_newPan);
    virtual void updateAttack(VectorFloatAutoPtr i_vector);

    void updateEq(bool i_use, float i_b1, float i_b2, float i_b3);
};

class HiHatSoundPlayer
{
  private:

    EStrategy _strategy_random;

  public:
    uint8_t           _maxLevel;
    float             _volume;
    SoundPlayerVector _sounds;
    std::string       _name;

  public:
    HiHatSoundPlayer(std::string i_name);
    ~HiHatSoundPlayer();
    void setStrategy(int32_t i_strategy);
    int32_t getStrategy() const;
    void stop();
    void fadeOut(float i_fadeDuration);
    void start(float i_hitVolume);
    void triggerFromPower(HiHatSoundPlayer& i_baseSound);
    void getFrames(float* o_buffer, unsigned int i_count);
    //void getPowerList(SPowerList& o_powerList);
};

typedef std::auto_ptr<HiHatSoundPlayer> HHSoundPlayerAutoPtr;
typedef std::vector<HiHatSoundPlayer*> HHSoundPlayerVector;

typedef std::map<uint8_t, HiHatSoundPlayer*> HHSoundPlayerMap;
typedef std::pair<uint8_t, HiHatSoundPlayer*> HHSoundPlayerPair;

class HHCymbals
{
  private:

    uint8_t          _pedalLevel;
    int32_t          _autoLevelIndex;
    uint8_t          _autolevelVelocity;
    bool             _locked;
    uint8_t          _pedalLevelBeforeLock;
    //iterator vers le niveau de charleston en cours
    HHSoundPlayerMap::iterator _currentCymbalSound;

  public:
    uint8_t          _autolevelThreshold;
    bool             _autolevelEnable;
    HHSoundPlayerMap _sounds;

    HHCymbals();
    ~HHCymbals();

    void updatePan(float i_pan);
    void resetPedalIterator();

    void start(float i_hitVolume);
    HHSoundPlayerMap::iterator begin() { return _sounds.begin(); }
    HHSoundPlayerMap::iterator end()   { return _sounds.end();   }
    HHSoundPlayerMap::iterator find(uint8_t i_value)        { return _sounds.find(i_value);        }
    HiHatSoundPlayer*& operator[](uint8_t i_value) { HHSoundPlayerMap::iterator it = _sounds.find(i_value);
                                                     if(it == _sounds.end())
                                                     {
                                                       _sounds[i_value] = NULL;
                                                     }
                                                     it = _sounds.find(i_value);
                                                     _currentCymbalSound = _sounds.end();
                                                     return it->second;}
    uint32_t size()                    { return _sounds.size();  }
    void     insert(uint8_t i_level, HiHatSoundPlayer* i_pPlayer);
    void     managePedalLevel(uint8_t i_level);
    void     applyPedalLevel(uint8_t i_level);
    void     manageHit(float i_hitVolume);
    void     setAutolevelRef(int32_t i_index);
    void     lock(bool i_lock = true);
    bool     getLockStatus() { return _locked; }

};

class HihatPlayer : public PlayerBase, public EqInstrument
{
  public:
    HihatPlayer();

    HHCymbals           _cymbalSounds;

  public:
    uint8_t             _pedalNote;
    NoteList            _hitNotes;

    void updateVolume(float i_volume);
    virtual void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity);
    void getInstFrames(float* o_buffer, unsigned int i_count);
    virtual void getFrames(float* o_buffer, unsigned int i_count);
    virtual void resetNoteMapping(const NoteList& i_notes);
    virtual void updateAttack(VectorFloatAutoPtr i_vector);
    void updateEq(bool i_use, float i_b1, float i_b2, float i_b3);
};

class HiHatPedal : public SimpleInstrument
{
  public:

    enum EHihatStatus
    {
      HHS_UNDEF,
      HHS_OPEN,
      HHS_CLOSE
    };

    struct SHiHatClose
    {
      uint8_t        _closeThreshold;
      uint8_t        _openThreshold;
      EHihatStatus   _hhStatus;
      uint8_t        _prevLevel;
      struct timeval _prevLevelTime;
      VolumeLawF     _volumeLawf;

      SHiHatClose():
        _closeThreshold(0x00),
        _openThreshold(0xFF),
        _hhStatus(HHS_UNDEF),
        _prevLevel(0){}

      bool manageLevel(uint8_t i_level, float& o_volume, float& o_mvSpeed);

    };


    SHiHatClose      _pdlLevelMngr;

    uint8_t          _pedalNote;

    HiHatPedal();
    virtual ~HiHatPedal(){}
    virtual void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity);
};

typedef std::list<PlayerBase*> PlayerList;
typedef std::auto_ptr<PlayerBase> PlayerBaseAutoPtr;
typedef std::auto_ptr<HihatPlayer> HihatPlayerAutoPtr;


#endif

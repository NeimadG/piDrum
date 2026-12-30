#include <stdio.h>
#include <stdlib.h>
#ifndef BUILD_SIMU
#include <alsa/asoundlib.h>
#include <sndfile.h>
#endif
#include <algorithm>
#include <unistd.h>
//#include "SoundItem.h"
#include "ItemPlayer.h"
#include <sys/time.h>
#include "midi.h"
#include "ConfigManager.h"
#include "ItemPlayer.h"
#include "queue.h"
#include "sys/select.h"
#include "messages.h"
#include "Context.h"
#include "CORE/Ambiance.h"
#include <sys/resource.h>
#include <sched.h>
#include "Click.h"
#include "RecManager.h"
#include "SoundWatchdog.h"
#include "recCfg.h"

//#define RECORD_MIDI_COMMANDS

#ifdef TOGGLE_PIN_ON_NOTE_ON
#include <wiringPi.h>
int midiPinCmd = 0;
//GPIO_16
#define MINI_PIN_NUMBER 27

#endif

#include "defs.h"
#include "sndDefs.h"
#include "utils.h"

#ifndef BUILD_SIMU
snd_pcm_t* playback_handle;
snd_pcm_format_t pcm_format;
snd_pcm_hw_params_t *_hw_params;
snd_async_handler_t *pcm_callback;
#endif

struct timeval startDate;
struct timeval lastRecord;


VolumeLawsAutoPtr    globalVolumeLaws;
DrumKitAutoPtr       globalDrumKit;
SoundPlayer          globalSoundPlayer;
struct timeval       globalSoundPlayerTime;

Ambiance             globalAmbiance;

std::auto_ptr<Click> globalClick;


struct timeval cbTime;
struct timeval notifyTime;
struct timeval startAppDate;
uint32_t maxQTime       = 0;
uint32_t maxSendBufTime = 0;

uint32_t alsaCntCounter = 0;
#ifdef RECORD_MIDI_COMMANDS

#include <fstream>

#define midiCmdsFileName "midi_cmd.rec2"
#define RECORD_MIDI_COMMANDS_COUNT 4096
#define RECORD_MIDI_COMMANDS_TIMEOUT 5000
SPlayRec2 midiCmds[RECORD_MIDI_COMMANDS_COUNT];
uint32_t midiCmdsSize;
struct timeval lastMidiCmd;

void flushMidiCmds(bool i_closeFile)
{
  std::ofstream midiCmdFile(midiCmdsFileName, std::ofstream::binary |std::ofstream::app);

  for(unsigned int i = 0 ; i < midiCmdsSize ; i++)
  {
    midiCmdFile << "{" << midiCmds[i].t        << ", "
                       << midiCmds[i].p1       << ", "
                       << midiCmds[i].p2       << ", "
                       << midiCmds[i].p3       << ", "
                       << midiCmds[i].sndCycle << "}, " << std::endl;
  }

  if(i_closeFile)
  {
    midiCmdFile << "//======================" << std::endl;
    midiCmdFile << "//======================" << std::endl;
  }
}

#endif


bool useSynth = false;

//#define COMPUTE_CPU_LOAD
#ifdef COMPUTE_CPU_LOAD
#define COMPUTE_CPU_LOAD_MEAN_CNT 100
struct timeval cpu_load_total_time = {0,0};
int cpu_load_cnt = 0;
struct timeval cpu_load_cumul      = {0,0};
struct timeval cpu_load_date_a = {0, 0}, cpu_load_date_b = {0, 0};
#endif


#ifndef BUILD_SIMU
void openPlayBack(snd_pcm_t** io_pPlayback_handle)
{

  /* Open the device */
  errChk(snd_pcm_open (io_pPlayback_handle, DEVICE_NAME, SND_PCM_STREAM_PLAYBACK, 0), 1);

  //errChk(snd_pcm_hw_params_malloc (&_hw_params), 2);
  snd_pcm_hw_params_alloca(&_hw_params);
  printf("Palyback : _hw_params=%p\n", _hw_params);
  errChk(snd_pcm_hw_params_any(*io_pPlayback_handle, _hw_params), 3);
  printf("mmap support : %d\n", snd_pcm_hw_params_can_mmap_sample_resolution (_hw_params));
  errChk(snd_pcm_hw_params_set_access (*io_pPlayback_handle, _hw_params, SND_PCM_ACCESS_RW_INTERLEAVED), 4);

  errChk(snd_pcm_hw_params_set_format (*io_pPlayback_handle, _hw_params, pcm_format), 40);
  errChk(snd_pcm_hw_params_set_channels (*io_pPlayback_handle, _hw_params, CHANNELS), 5);
  unsigned int uint = RATE;
  errChk(snd_pcm_hw_params_set_rate_near (*io_pPlayback_handle, _hw_params, &uint, NULL), 6);

  snd_pcm_uframes_t bufferSize, periodSize;

  bufferSize = BUFFER_SIZE;
  errChk(snd_pcm_hw_params_set_buffer_size_near (*io_pPlayback_handle, _hw_params, &bufferSize), 7);
  periodSize = PERIOD_SIZE;
  errChk(snd_pcm_hw_params_set_period_size_near (*io_pPlayback_handle, _hw_params, &periodSize, NULL), 8);

  printf("playback : Buffer_size %d (attendu %d) | period size %d (attendu %d)\n", (int)bufferSize, BUFFER_SIZE, (int)periodSize, PERIOD_SIZE);
  if(bufferSize != BUFFER_SIZE || periodSize != PERIOD_SIZE)
  {
    printf ("ERREUR DE CONFIGURATION buffersize/periodsize : impossible d'obtenir les valeurs demandees\n");
    exit(2);
  }

  errChk(snd_pcm_hw_params (*io_pPlayback_handle, _hw_params), 9);

  // Prepare software params struct
  snd_pcm_sw_params_t *sw_params;
  snd_pcm_sw_params_malloc (&sw_params);

  // Get current parameters
  errChk(snd_pcm_sw_params_current(*io_pPlayback_handle, sw_params), 100);

  // How full the buffer must be before playback begins
  errChk(snd_pcm_sw_params_set_start_threshold(*io_pPlayback_handle, sw_params, START_THRESHOLD), 101);

  // Apply settings
  errChk(snd_pcm_sw_params(*io_pPlayback_handle, sw_params), 102);

  // And free struct again
  snd_pcm_sw_params_free(sw_params);

  printf("playback : PCM name: '%s'\n", snd_pcm_name(*io_pPlayback_handle));

  printf("playback : PCM state: %s\n", snd_pcm_state_name(snd_pcm_state(*io_pPlayback_handle)));

  unsigned int tmp;
  snd_pcm_hw_params_get_channels(_hw_params, &tmp);
  printf("playback : channels: %i \n", tmp);


  snd_pcm_hw_params_get_rate(_hw_params, &tmp, 0);
  printf("playback : rate: %d fps\n", tmp);

  errChk(snd_pcm_prepare (*io_pPlayback_handle), 10);

  printf("playback : prepare done\n");

  printf("playback : fin init\n");

}
#endif
bool errChk2(int e, const char* i_desc)
{
  bool success = true;
  if(e < 0)
  {
    success = false;
    printf("playback \"%s\" : erreur %d\n", i_desc, e);
#ifndef BUILD_SIMU
    printf("error on step \"%s\" : %d (%s)\n", i_desc, e, snd_strerror (e));
#endif
  }

  return success;
}

#ifndef BUILD_SIMU
bool openPlayBackParams(snd_pcm_t** io_pPlayback_handle,
                        snd_pcm_format_t i_pcm_format,
                        unsigned int i_rate,
                        snd_pcm_uframes_t i_periodSize,
                        snd_pcm_uframes_t i_bufferSize,
                        int i_startThreshold)
{
  bool success = true;

  std::cout << "Params : " << i_periodSize << " " << i_bufferSize << std::endl;

  /* Open the device */
  success &= errChk2(snd_pcm_open (io_pPlayback_handle, DEVICE_NAME, SND_PCM_STREAM_PLAYBACK, 0), "snd_pcm_open"); if(!success){return false;}

  snd_pcm_hw_params_alloca(&_hw_params);
  printf("Palyback : _hw_params=%p\n", _hw_params);
  success &= errChk2(snd_pcm_hw_params_any(*io_pPlayback_handle, _hw_params), "snd_pcm_hw_params_any"); if(!success){return false;}
  printf("mmap support : %d\n", snd_pcm_hw_params_can_mmap_sample_resolution (_hw_params));
  success &= errChk2(snd_pcm_hw_params_set_access (*io_pPlayback_handle, _hw_params, SND_PCM_ACCESS_RW_INTERLEAVED), "snd_pcm_hw_params_set_access"); if(!success){return false;}

  success &= errChk2(snd_pcm_hw_params_set_format (*io_pPlayback_handle, _hw_params, i_pcm_format), "snd_pcm_hw_params_set_format");  if(!success){return false;}
  success &= errChk2(snd_pcm_hw_params_set_channels (*io_pPlayback_handle, _hw_params, CHANNELS), "snd_pcm_hw_params_set_channels"); if(!success){return false;}
  success &= errChk2(snd_pcm_hw_params_set_rate_near (*io_pPlayback_handle, _hw_params, &i_rate, NULL), "snd_pcm_hw_params_set_rate_near"); if(!success){return false;}

  snd_pcm_uframes_t bufferSize, periodSize;

  bufferSize = i_bufferSize;
  success &= errChk2(snd_pcm_hw_params_set_buffer_size_near (*io_pPlayback_handle, _hw_params, &bufferSize), "snd_pcm_hw_params_set_buffer_size_near"); if(!success){return false;}
  periodSize = i_periodSize;
  success &= errChk2(snd_pcm_hw_params_set_period_size_near (*io_pPlayback_handle, _hw_params, &periodSize, NULL), "snd_pcm_hw_params_set_period_size_near"); if(!success){return false;}

  printf("playback : Buffer_size %d (attendu %d) | period size %d (attendu %d)\n", (int)bufferSize, (int)i_bufferSize, (int)periodSize, (int)i_periodSize);
  if(bufferSize != i_bufferSize || periodSize != i_periodSize)
  {
    printf ("ERREUR DE CONFIGURATION buffersize/periodsize : impossible d'obtenir les valeurs demandees\n");
    success = false;
  }

  success &= errChk2(snd_pcm_hw_params (*io_pPlayback_handle, _hw_params), "snd_pcm_hw_params"); if(!success){return false;}

  // Prepare software params struct
  snd_pcm_sw_params_t *sw_params;
  snd_pcm_sw_params_malloc (&sw_params);

  // Get current parameters
  success &= errChk2(snd_pcm_sw_params_current(*io_pPlayback_handle, sw_params), "snd_pcm_sw_params_current"); if(!success){return false;}

  // How full the buffer must be before playback begins
  success &= errChk2(snd_pcm_sw_params_set_start_threshold(*io_pPlayback_handle, sw_params, i_startThreshold), "snd_pcm_sw_params_set_start_threshold"); if(!success){return false;}

  // Apply settings
  success &= errChk2(snd_pcm_sw_params(*io_pPlayback_handle, sw_params), "snd_pcm_sw_params"); if(!success){return false;}

  // And free struct again
  snd_pcm_sw_params_free(sw_params);

  printf("playback : PCM name: '%s'\n", snd_pcm_name(*io_pPlayback_handle));

  printf("playback : PCM state: %s\n", snd_pcm_state_name(snd_pcm_state(*io_pPlayback_handle)));

  unsigned int tmp;
  snd_pcm_hw_params_get_channels(_hw_params, &tmp);
  printf("playback : channels: %i \n", tmp);


  snd_pcm_hw_params_get_rate(_hw_params, &tmp, 0);
  printf("playback : rate: %d fps\n", tmp);

  success &= errChk2(snd_pcm_prepare (*io_pPlayback_handle), "snd_pcm_prepare"); if(!success){return false;}

  printf("playback : prepare done\n");

  printf("playback : fin init\n");

  return success;
}

void testPcmSettings()
{
  int periodSize[] = {/*2, 4, 8, */16, 32, 64, 128};
  const int periodSize_len = sizeof(periodSize) / sizeof(int);

//  int periodToBufferSize[] = {1, 2, 3, 4, 5, 6, 7, 8};
//  const int periodToBufferSize_len = sizeof(periodToBufferSize) / sizeof(int);

  std::vector<int> successTest;

  for(int periodIdx = 0 ; periodIdx < periodSize_len ; ++periodIdx)
  {
    int period = periodSize[periodIdx];
    for(int periodToBufIdx = 0 ; periodToBufIdx < 128 ; ++periodToBufIdx)
    {
      int bufferSize = period * periodToBufIdx;

      if(bufferSize <= 1024)
      {
        bool res = openPlayBackParams(&playback_handle,
                                SND_PCM_FORMAT_S32_LE,
                                44100,
                                period,
                                bufferSize,
                                period);


        printf("TEST pour period = %d, buffer = %d", period, bufferSize);
        if(!res)
        {
          printf(" !!!!! ECHEC !!!!!\n");
        }
        else
        {
          printf(" Succes !\n");
          successTest.push_back(period);
          successTest.push_back(bufferSize);
        }

        snd_pcm_drop(playback_handle);
        snd_pcm_close(playback_handle);
      }


    }
  }

  printf("Liste des configurations OK : \n");
  std::vector<int>::iterator it = successTest.begin();
  while(it != successTest.end())
  {
    printf("p=%d buffer=", *it);
    ++it;
    printf("%d\n", *it);
    ++it;
  }
}
#endif
struct SSBuffer
{
    short *data;
    unsigned int size;
    unsigned int count;
    unsigned int index;
};


#ifdef DO_RECORD_PATTERNS
struct SPatternRecord
{
    unsigned long timestamp;
    unsigned char bytes[MAX_BYTES_MESSAGE];
    int nBytes;
    float stamp;
    SPatternRecord():
      nBytes(0),
      stamp(0.0f){}
};

#define MAX_RECORD_ITEMS 4096

SPatternRecord midiRecord[MAX_RECORD_ITEMS];
int midiRecordCount = 0;
#endif

typedef std::vector<SerialReader*> TPSerialReaders;
TPSerialReaders serialReaders;

void flushAllMidiIn()
{
  for(TPSerialReaders::iterator itReader = serialReaders.begin() ; itReader != serialReaders.end() ; ++itReader)
  {
    (*itReader)->flushMidiIn();
  }
}

void manageCommand(int i_msgID, void* i_pData)
{
  switch(i_msgID)
  {
    case MID_SET_LOADED_VOLUMLAW:
      //on a le droit de faire ca que s'il n'existe pas encore de kit
      if(globalDrumKit.get() == NULL)
      {
        globalVolumeLaws.reset(reinterpret_cast<VolumeLaws*>(i_pData));
      }
      else
      {
        //il faut liberer la memoire
        delete reinterpret_cast<VolumeLaws*>(i_pData);

        globalVolumeLaws.reset();

        printf("ATTENTION : tentative de mise a jour des lois de volume alors qu'un kit existe\n");
      }
      break;

    case MID_SET_LOADED_DRUMKIT:
      //il doit exister des lois de volume
      if(globalVolumeLaws.get() != NULL)
      {
        globalDrumKit.reset(reinterpret_cast<DrumKit*>(i_pData));
      }
      else
      {
        globalDrumKit.reset();
        delete reinterpret_cast<DrumKit*>(i_pData);
        printf("ATTENTION : tentative de mise a jour du kit alors qu'aucune loi de volume n'existe\n");
      }
      break;

    case MID_CREATE_NEW_KIT:
      {
        SUpdateMsg& updtMsg = *((SUpdateMsg*)i_pData);
        globalDrumKit.reset(new DrumKit);
        globalDrumKit->_name = updtMsg.str;
      }
      break;


    case MID_ADD_EMPTY_HIHAT_INSTRUMENT:
    case MID_ADD_EMPTY_SIMPLE_INSTRUMENT:
    case MID_ADD_EMPTY_GROUP_INSTRUMENT:
    case MID_ADD_EMPTY_PEDAL_INSTRUMENT:
      {
        SUpdateMsg& updtMsg = *((SUpdateMsg*)i_pData);
        std::string* pStr   = (std::string*)updtMsg.u1.pData;
        if(globalDrumKit.get() != NULL)
        {
          switch(i_msgID)
          {
            case MID_ADD_EMPTY_SIMPLE_INSTRUMENT:
              {
                SimpleInstrument* pSimpleInst = new SimpleInstrument;
                pSimpleInst->_name = *pStr;
                globalDrumKit->_itemList.push_back(pSimpleInst);
              }
              break;

            case MID_ADD_EMPTY_GROUP_INSTRUMENT:
              {
                GroupInstrument* pInst = new GroupInstrument;
                pInst->_name = *pStr;
                globalDrumKit->_itemList.push_back(pInst);
                printf("Nouvel instrument %s : %d\n", pInst->_name.c_str(), uint32_t(globalDrumKit->_itemList.size() - 1));
              }
              break;

            case MID_ADD_EMPTY_HIHAT_INSTRUMENT:
              {
                HihatPlayer* pHihatInst = new HihatPlayer;
                pHihatInst->_name = *pStr;
                globalDrumKit->_itemList.push_back(pHihatInst);
              }
              break;

            case MID_ADD_EMPTY_PEDAL_INSTRUMENT:
              {
                HiHatPedal* pHihatPdlInst = new HiHatPedal;
                pHihatPdlInst->_name = *pStr;
                globalDrumKit->_itemList.push_back(pHihatPdlInst);
              }
              break;
          }
          globalDrumKit->printInstrumentList();
        }
        delete pStr;


      }
      break;


    case MID_UPDATE_INSTRUMENT_PAN:
    case MID_UPDATE_INSTRUMENT_VOLUME:
    case MID_UPDATE_INSTRUMENT_SOUND_MIN:
    case MID_UPDATE_INSTRUMENT_SOUND_MAX:
    case MID_UPDATE_INSTRUMENT_SOUND_VOL:
    case MID_UPDATE_SOUND_SIMPLE_INSTRUMENT:
    case MID_DELETE_SOUND_SIMPLE_INSTRUMENT:
    case MID_ADD_SOUND_SIMPLE_INSTRUMENT:
    case MID_ADD_SOUND_HHPDL_INSTRUMENT:
    case MID_UPDATE_HIHAT_LEVEL_VOLUME:
    case MID_CHANGE_HIHAT_LEVEL_VALUE:
    case MID_DELETE_ITEM_NOTE_MAPPING:
    case MID_ADD_ITEM_NOTE_MAPPING:
    case MID_ADD_SOUND_HIHAT_INSTRUMENT:
    case MID_UPDATE_SOUND_HIHAT_INSTRUMENT:
    case MID_DELETE_HHIHAT_LEVEL_SOUND:
    case MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT:
    case MID_HHIHAT_SOUND_STRATEGY:
    case MID_REASSIGN_HIHAT_LEVEL_ID:
    case MID_DELETE_HHIHAT_LEVEL_GROUP:
    case MID_ADD_HIHAT_EMPTY_LEVEL:
    case MID_UPDATE_INSTRUMENT_FADE_DURATION:
    case MID_SET_INSTRUMENT_VOLUME_LAW:
    case MID_REASSIGN_HIHAT_CYMBAL_NOTE_MAPPING:
    case MID_SET_AUTOLEVEL:
    case MID_SET_AUTOLEVEL_THRESHOLD:
    case MID_UPDATE_GROUP_SOUND_VOL:
    case MID_UPDATE_SOUND_GROUP_INSTRUMENT:
    case MID_DELETE_SOUND_GROUP_INSTRUMENT:
    case MID_SET_GROUP_VOLUME_LAW:
    case MID_ADD_SOUND_GROUP_INSTRUMENT:
    case MID_ADD_GROUP_INSTRUMENT_EMPTY_GROUP:
    case MID_GROUP_SOUND_STRATEGY:
    case MID_ENABLE_AUTOLEVEL:
    case MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT:
    case MID_SET_INST_EQ:
    case MID_UPDATE_HH_PEDAL_INTRUMENT:
      {
        if(globalDrumKit.get() != NULL)
        {
          SUpdateMsg& updtMsg = *((SUpdateMsg*)i_pData);

//          LOG("Recherche de l'item a l'index %d (%d)\n", updtMsg.indexList[INDEX_ITEM], globalDrumKit->_itemList.size());
          if (updtMsg.indexList[INDEX_ITEM] < (int32_t)globalDrumKit->_itemList.size())
          {
            PlayerList::iterator it = globalDrumKit->_itemList.begin();
            std::advance(it, updtMsg.indexList[INDEX_ITEM]);

            if(it != globalDrumKit->_itemList.end())
            {
              PlayerBase*          pPlayerBase  = *it;
              SimpleSoundPlayer*   pSoundPlayer = NULL;
              SimpleInstComponent* pSimpleInst  = NULL;

              switch(i_msgID)
              {
                case MID_UPDATE_INSTRUMENT_SOUND_MIN:
                case MID_UPDATE_INSTRUMENT_SOUND_MAX:
                case MID_UPDATE_INSTRUMENT_SOUND_VOL:
                case MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT:
//                  LOG("MAJ volume %d\n", pPlayerBase->getType());
                  if(pPlayerBase->getType() == INST_SIMPLE)
                  {
                    pSimpleInst = static_cast<SimpleInstComponent*>(pPlayerBase);
                    SimpleSoundPlayerPtrList::iterator sndIt = pSimpleInst->_soundList.begin();

//                    LOG("Volume test index %d taille %d\n", updtMsg.indexList[INDEX_SUB_ITEM], pSimpleInst->_soundList.size())
                    if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pSimpleInst->_soundList.size())
                    {
                      std::advance(sndIt, updtMsg.indexList[INDEX_SUB_ITEM]);
                      pSoundPlayer = *sndIt;
                    }
                  }
                  else if(pPlayerBase->getType() == INST_GROUP)
                  {
                    //trouver le bon groupe
                    GroupInstrument*                  pGrpInst = static_cast<GroupInstrument*>(pPlayerBase);
                    SimpleInstComponentPtrList::iterator gprIt    = pGrpInst->_instruments.begin();

                    if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pGrpInst->_instruments.size())
                    {
                      std::advance(gprIt, updtMsg.indexList[INDEX_SUB_ITEM]);

                      //gprIt pointe le groupe choisi
                      //chercher le bon son
                      pSimpleInst = static_cast<SimpleInstComponent*>(*gprIt);
                      SimpleSoundPlayerPtrList::iterator sndIt = pSimpleInst->_soundList.begin();

                      if(size_t(updtMsg.indexList[INDEX_SOUND]) < pSimpleInst->_soundList.size())
                      {
                        std::advance(sndIt, updtMsg.indexList[INDEX_SOUND]);
                        pSoundPlayer = *sndIt;
                      }
                    }
                  }
                  else if(pPlayerBase->getType() == INST_HHPDL)
                  {
                    //trouver le bon groupe
                    HiHatPedal*                        pGrpInst = static_cast<HiHatPedal*>(pPlayerBase);
                    SimpleSoundPlayerPtrList::iterator sndIt    = pGrpInst->_soundList.begin();

                    if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pGrpInst->_soundList.size())
                    {
                      std::advance(sndIt, updtMsg.indexList[INDEX_SUB_ITEM]);
                      pSoundPlayer = *sndIt;
                    }
                  }
                  break;


                case MID_SET_INST_EQ:
                  if(updtMsg.floatVect.size() >= 3)
                  {
//                    LOG("MAJ inst eq %d %f %f %f %s\n", updtMsg.u1.i32, updtMsg.floatVect[0], updtMsg.floatVect[1], updtMsg.floatVect[2], pPlayerBase->getName().c_str());
                    switch(pPlayerBase->getType())
                    {
                      case INST_SIMPLE:
                        static_cast<SimpleInstComponent*>(pPlayerBase)->updateEq(updtMsg.u1.i32 != 0, updtMsg.floatVect[0], updtMsg.floatVect[1], updtMsg.floatVect[2] );
                        break;
                      case INST_GROUP:
                        static_cast<GroupInstrument*>(pPlayerBase)->updateEq(updtMsg.u1.i32 != 0, updtMsg.floatVect[0], updtMsg.floatVect[1], updtMsg.floatVect[2] );
                        break;
                      case INST_HIHAT:
                        static_cast<HihatPlayer*>(pPlayerBase)->updateEq(updtMsg.u1.i32 != 0, updtMsg.floatVect[0], updtMsg.floatVect[1], updtMsg.floatVect[2] );
                        break;

                      default:
                        LOG("Type %d inconnu\n", pPlayerBase->getType());
                        break;
                    }
                  }
                  break;

                default: break;
              }

              switch(i_msgID)
              {
                case MID_UPDATE_GROUP_SOUND_VOL:
                case MID_SET_GROUP_VOLUME_LAW:
                case MID_ADD_SOUND_GROUP_INSTRUMENT:
                  if(pPlayerBase->getType() == INST_GROUP)
                  {
                    GroupInstrument* pGroupInstrument = static_cast<GroupInstrument*>(pPlayerBase);
                    SimpleInstComponentPtrList::iterator simpleIt = pGroupInstrument->_instruments.begin();

                    printf("Commande %d - %d %d, taille %d\n", i_msgID, updtMsg.indexList[INDEX_SUB_ITEM], updtMsg.indexList[INDEX_SOUND], uint32_t(pGroupInstrument->_instruments.size()));

                    if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pGroupInstrument->_instruments.size())
                    {
                      std::advance(simpleIt, updtMsg.indexList[INDEX_SUB_ITEM]);
                      pSimpleInst = *simpleIt;

                      SimpleSoundPlayerPtrList::iterator sndIt = pSimpleInst->_soundList.begin();

                      if(size_t(updtMsg.indexList[INDEX_SOUND]) < pSimpleInst->_soundList.size())
                      {
                        std::advance(sndIt, updtMsg.indexList[INDEX_SOUND]);
                        pSoundPlayer = *sndIt;
                      }
                    }
                  }
                  break;

                default: break;
              }

              switch(i_msgID)
              {
                case MID_UPDATE_INSTRUMENT_PAN:
                  pPlayerBase->_pan = updtMsg.u1.f;
                  if(pPlayerBase->getType() == INST_SIMPLE)
                  {
                    SimpleInstComponent* pInstrument = (SimpleInstComponent*)pPlayerBase;
                    pInstrument->updatePan(updtMsg.u1.f);
                  }
                  else if(pPlayerBase->getType() == INST_HIHAT)
                  {
                    HihatPlayer* pInstrument = (HihatPlayer*)pPlayerBase;
                    pInstrument->_cymbalSounds.updatePan(updtMsg.u1.f);
                  }
                  else if(pPlayerBase->getType() == INST_GROUP)
                  {
                    GroupInstrument* pInstrument = (GroupInstrument*)pPlayerBase;
                    pInstrument->updateFloat(-1.0f, -1.0f, updtMsg.u1.f);
                  }
                  break;

                case MID_UPDATE_INSTRUMENT_VOLUME:
                  if(pPlayerBase != NULL)
                  {
                    switch(pPlayerBase->getType())
                    {
                      case INST_SIMPLE:
                      case INST_HHPDL:
                        pPlayerBase->_volume = updtMsg.u1.f;
                        break;

                      case INST_HIHAT:
                        {
                          HihatPlayer* pInstrument = (HihatPlayer*)pPlayerBase;
                          pInstrument->updateVolume(updtMsg.u1.f);
                        }
                        break;

                      case INST_GROUP:
                        {
                          GroupInstrument* pInstrument = (GroupInstrument*)pPlayerBase;
                          pInstrument->updateFloat(-1.0f, updtMsg.u1.f, -1.0f);
                        }
                        break;

                      default:
                        break;
                    }
                  }
                  break;


                case MID_SET_INSTRUMENT_VOLUME_LAW:
                  if(pPlayerBase != NULL)
                  {
                    VolumeLaw* pVl = (VolumeLaw*)updtMsg.u1.pData;
                    pPlayerBase->_volumeLaw = *pVl;
                    delete pVl;
                  }
                  break;

                case MID_UPDATE_INSTRUMENT_FADE_DURATION:
                  if(pPlayerBase != NULL)
                  {
                    if(pPlayerBase->getType() == INST_SIMPLE)
                    {
                      static_cast<SimpleInstComponent*>(pPlayerBase)->updateFade(updtMsg.u1.f);
                    }
                    else if(pPlayerBase->getType() == INST_GROUP)
                    {
                      static_cast<GroupInstrument*>(pPlayerBase)->updateFloat(updtMsg.u1.f, -1.0f, -1.0f);
                    }
                  }
                  break;

                case MID_UPDATE_INSTRUMENT_SOUND_MIN:
                  if(pSoundPlayer != NULL)
                  {
                    pSoundPlayer->_minVelocity = updtMsg.u1.i32;
                  }
                  break;
                case MID_UPDATE_INSTRUMENT_SOUND_MAX:
                  if(pSoundPlayer)
                  {
                    pSoundPlayer->_maxVelocity = updtMsg.u1.i32;
                  }
                  break;
                case MID_UPDATE_INSTRUMENT_SOUND_VOL:
                  if(pSoundPlayer)
                  {
                    pSoundPlayer->_volume = updtMsg.u1.f;
                  }
                  break;

                case MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT:
                  if(pSoundPlayer)
                  {
                    AttackTable* pTable = (AttackTable*)updtMsg.u1.pData;
                    pSoundPlayer->setAttackTable(*pTable);

                    delete pTable;
                  }
                  break;

                case MID_GROUP_SOUND_STRATEGY:
                  {
                    if(pPlayerBase->getType() == INST_GROUP)
                    {
                      GroupInstrument* pGroupInstrument = static_cast<GroupInstrument*>(pPlayerBase);
                      if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pGroupInstrument->_instruments.size())
                      {
                        SimpleInstComponentPtrList::iterator simpleIt = pGroupInstrument->_instruments.begin();
                        std::advance(simpleIt, updtMsg.indexList[INDEX_SUB_ITEM]);
                        if(*simpleIt != NULL)
                        {
                          (*simpleIt)->setStrategy(updtMsg.u1.i32);
                        }
                      }
                    }
                  }
                  break;

                case MID_UPDATE_GROUP_SOUND_VOL:
                  printf("MAJ group %d/%d/%d volume %f\n", updtMsg.indexList[INDEX_ITEM], updtMsg.indexList[INDEX_SUB_ITEM], updtMsg.indexList[INDEX_SOUND], updtMsg.u1.f);
                  if(pSoundPlayer)
                  {
                    pSoundPlayer->_volume = updtMsg.u1.f;
                  }
                  break;

                case MID_UPDATE_SOUND_SIMPLE_INSTRUMENT:
                case MID_DELETE_SOUND_SIMPLE_INSTRUMENT:
                  if(pPlayerBase->getType() == INST_SIMPLE || pPlayerBase->getType() == INST_HHPDL)
                  {
                    LOG("MAJ instrument simple/HiHatPedal : son %d\n", updtMsg.indexList[INDEX_SOUND]);
                    SimpleInstComponent* pSimpleInstComponent = static_cast<SimpleInstComponent*>(pPlayerBase);
                    SimpleSoundPlayerPtrList::iterator sndIt = pSimpleInstComponent->_soundList.begin();
                    std::advance(sndIt, updtMsg.indexList[INDEX_SOUND]);

                    if(sndIt != pSimpleInstComponent->_soundList.end())
                    {
                      if(*sndIt != NULL)
                      {
                        delete *sndIt;
                      }

                      switch(i_msgID)
                      {
                        case MID_UPDATE_SOUND_SIMPLE_INSTRUMENT:
                          if(updtMsg.u1.pData != NULL)
                          {
                            *sndIt = static_cast<SimpleSoundPlayer*>(updtMsg.u1.pData);
                          }
                          else
                          {
                            *sndIt = NULL;
                          }
                          break;

                        case MID_DELETE_SOUND_SIMPLE_INSTRUMENT:
                          pSimpleInstComponent->_soundList.erase(sndIt);
                          break;
                      }
                    }
                  }
                  break;

                case MID_SET_GROUP_VOLUME_LAW:
                  if(pSimpleInst != NULL)
                  {
                    VolumeLaw* pVl = (VolumeLaw*)updtMsg.u1.pData;
                    pSimpleInst->_volumeLaw = *pVl;
                    delete pVl;
                  }
                  break;

                case MID_ADD_GROUP_INSTRUMENT_EMPTY_GROUP:
                  if(pPlayerBase != NULL && pPlayerBase->getType() == INST_GROUP)
                  {
                    GroupInstrument* pGroup = static_cast<GroupInstrument*>(pPlayerBase);
                    pGroup->newEmptyGroup();
                  }
                  break;

                case MID_ADD_SOUND_GROUP_INSTRUMENT:
                  printf("Ajout son de groupe %p\n", pSimpleInst);
                  if(pSimpleInst != NULL)
                  {
                    printf(" a l'index %d\n", uint32_t(pSimpleInst->_soundList.size()));
                    pSimpleInst->_soundList.push_back(static_cast<SimpleSoundPlayer*>(updtMsg.u1.pData));
                  }
                  break;

                case MID_ADD_SOUND_SIMPLE_INSTRUMENT:
                  if(pPlayerBase->getType() == INST_SIMPLE)
                  {
                    SimpleInstrument* pSimpleInstrument = static_cast<SimpleInstrument*>(pPlayerBase);
                    pSimpleInstrument->_soundList.push_back(static_cast<SimpleSoundPlayer*>(updtMsg.u1.pData));
                  }
                  break;

                case MID_ADD_SOUND_HHPDL_INSTRUMENT:
                  if(pPlayerBase->getType() == INST_HHPDL)
                  {
                    HiHatPedal* phhPdl = static_cast<HiHatPedal*>(pPlayerBase);
                    phhPdl->_soundList.push_back(static_cast<SimpleSoundPlayer*>(updtMsg.u1.pData));
                  }
                  break;

                case MID_UPDATE_SOUND_GROUP_INSTRUMENT:
                case MID_DELETE_SOUND_GROUP_INSTRUMENT:
                  if(pPlayerBase->getType() == INST_GROUP)
                  {
                    GroupInstrument* pGroupInstrument = static_cast<GroupInstrument*>(pPlayerBase);
                    SimpleInstComponentPtrList::iterator simpleIt = pGroupInstrument->_instruments.begin();

                    if(size_t(updtMsg.indexList[INDEX_SUB_ITEM]) < pGroupInstrument->_instruments.size())
                    {
                      std::advance(simpleIt, updtMsg.indexList[INDEX_SUB_ITEM]);
                      SimpleInstComponent* pSimpleInst = *simpleIt;

                      SimpleSoundPlayerPtrList::iterator sndIt = pSimpleInst->_soundList.begin();

                      if(size_t(updtMsg.indexList[INDEX_SOUND]) < pSimpleInst->_soundList.size())
                      {
                        std::advance(sndIt, updtMsg.indexList[INDEX_SOUND]);

                        if(*sndIt != NULL)
                        {
                          delete *sndIt;
                        }

                        switch(i_msgID)
                        {
                          case MID_UPDATE_SOUND_GROUP_INSTRUMENT:
                            if(updtMsg.u1.pData != NULL)
                            {
                              *sndIt = static_cast<SimpleSoundPlayer*>(updtMsg.u1.pData);
                              updtMsg.u1.pData = NULL;
                            }
                            else
                            {
                              *sndIt = NULL;
                            }
                            break;

                          case MID_DELETE_SOUND_GROUP_INSTRUMENT:
                            pSimpleInst->_soundList.erase(sndIt);
                            break;
                        }
                      }
                    }
                  }
                  break;

                case MID_DELETE_ITEM_NOTE_MAPPING:
                  globalDrumKit->deleteNoteMapping(pPlayerBase, updtMsg.noteList);
                  break;

                case MID_ADD_ITEM_NOTE_MAPPING:
                  printf("Ajouter note a %s\n", pPlayerBase->_name.c_str());

                  globalDrumKit->addNoteMapping(pPlayerBase, updtMsg.noteList);
                  break;

                case MID_ADD_HIHAT_EMPTY_LEVEL:
                  if(pPlayerBase->getType() == INST_HIHAT)
                  {
                    HihatPlayer* hhPlayer = static_cast<HihatPlayer*>(pPlayerBase);
                    HiHatSoundPlayer* pNewHiHatLavel = new HiHatSoundPlayer("");
                    pNewHiHatLavel->_maxLevel        = updtMsg.indexList[INDEX_SOUND];
                    pNewHiHatLavel->_volume          = 1.0f;
                    hhPlayer->_cymbalSounds.insert(updtMsg.indexList[INDEX_SOUND], pNewHiHatLavel);
                  }
                  break;

              case MID_REASSIGN_HIHAT_LEVEL_ID:
                if(pPlayerBase->getType() == INST_HIHAT)
                {
                  HihatPlayer* hhPlayer = static_cast<HihatPlayer*>(pPlayerBase);
                  hhPlayer->_pedalNote = updtMsg.u1.ui32;
                }
                break;

              case MID_REASSIGN_HIHAT_CYMBAL_NOTE_MAPPING:
                if(pPlayerBase->getType() == INST_HIHAT)
                {
                  HihatPlayer* hhPlayer = static_cast<HihatPlayer*>(pPlayerBase);
                  hhPlayer->resetNoteMapping(updtMsg.noteList);
                }
                break;

              case MID_SET_AUTOLEVEL:
              case MID_SET_AUTOLEVEL_THRESHOLD:
              case MID_ENABLE_AUTOLEVEL:
                if(pPlayerBase->getType() == INST_HIHAT)
                {
                  HihatPlayer* hhPlayer = static_cast<HihatPlayer*>(pPlayerBase);
                  switch(i_msgID)
                  {
                    case MID_SET_AUTOLEVEL:
                      hhPlayer->_cymbalSounds.setAutolevelRef(updtMsg.u1.i32);
                      break;

                    case MID_SET_AUTOLEVEL_THRESHOLD:
                      hhPlayer->_cymbalSounds._autolevelThreshold = static_cast<uint8_t>(updtMsg.u1.i32);
                      break;

                    case MID_ENABLE_AUTOLEVEL:
                      hhPlayer->_cymbalSounds._autolevelEnable = updtMsg.u1.i32 == 0 ? false : true;
                      break;
                  }
                }
                break;

                case MID_CHANGE_HIHAT_LEVEL_VALUE:
                case MID_UPDATE_HIHAT_LEVEL_VOLUME :
                case MID_DELETE_HHIHAT_LEVEL_SOUND:
                case MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT:
                case MID_HHIHAT_SOUND_STRATEGY:
                case MID_ADD_SOUND_HIHAT_INSTRUMENT:
                case MID_UPDATE_SOUND_HIHAT_INSTRUMENT:
                case MID_DELETE_HHIHAT_LEVEL_GROUP:
                  if(pPlayerBase->getType() == INST_HIHAT)
                  {
                    HihatPlayer* hhPlayer = static_cast<HihatPlayer*>(pPlayerBase);
                    //rechercher l'ancienne paire
                    HHSoundPlayerMap::iterator levelIt = hhPlayer->_cymbalSounds._sounds.find(updtMsg.indexList[INDEX_SOUND]);

                    if(levelIt != hhPlayer->_cymbalSounds._sounds.end())
                    {
                      switch(i_msgID)
                      {
                        case MID_CHANGE_HIHAT_LEVEL_VALUE:
                          {
                            //voir s'il existe une paire a l'adresse de la nouvelle
                            HHSoundPlayerMap::iterator levelItNew = hhPlayer->_cymbalSounds._sounds.find(updtMsg.u1.i32);
                            if(levelItNew == hhPlayer->_cymbalSounds._sounds.end())
                            {
                              //emplacement libre => on deplace
                              hhPlayer->_cymbalSounds._sounds[updtMsg.u1.i32] = levelIt->second;
                              levelIt->second = NULL;
                              hhPlayer->_cymbalSounds._sounds.erase(levelIt);
                            }
                            else
                            {
                              //emplacement occupe : on echange
                              HiHatSoundPlayer* swap = levelItNew->second;
                              levelItNew->second     = levelIt->second;
                              levelIt->second        = swap;
                            }

                            /*LOGSTR("HH levels : \n")
                            for(levelItNew = hhPlayer->_cymbalSounds._sounds.begin() ; levelItNew != hhPlayer->_cymbalSounds._sounds.end() ; ++levelItNew)
                            {
                              LOG(" %d %s\n", levelItNew->first, levelItNew->second->_name.c_str());
                            }*/

                          }
                          break;

                        case MID_UPDATE_HIHAT_LEVEL_VOLUME :
                          if(levelIt != hhPlayer->_cymbalSounds._sounds.end() && levelIt->second != NULL)
                          {
                            levelIt->second->_volume = updtMsg.u1.f;
                          }
                          break;

                        case MID_DELETE_HHIHAT_LEVEL_SOUND:
                          if(levelIt != hhPlayer->_cymbalSounds._sounds.end() && levelIt->second != NULL)
                          {
                            if(updtMsg.indexList[INDEX_SUB_ITEM] < (int32_t)levelIt->second->_sounds.size())
                            {
                              delete levelIt->second->_sounds[updtMsg.indexList[INDEX_SUB_ITEM]];
                              levelIt->second->_sounds[updtMsg.indexList[INDEX_SUB_ITEM]] = NULL;
                              levelIt->second->_sounds.erase(levelIt->second->_sounds.begin() + updtMsg.indexList[INDEX_SUB_ITEM]);
                            }
                          }
                          break;


                        case MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT:
                          if(levelIt != hhPlayer->_cymbalSounds._sounds.end() && levelIt->second != NULL)
                          {
                            if(updtMsg.indexList[INDEX_SUB_ITEM] < (int32_t)levelIt->second->_sounds.size())
                            {
                              levelIt->second->_sounds[updtMsg.indexList[INDEX_SUB_ITEM]]->_volume = updtMsg.u1.f;
                            }
                          }
                          break;

                        case MID_HHIHAT_SOUND_STRATEGY:
                          if(levelIt != hhPlayer->_cymbalSounds._sounds.end() && levelIt->second != NULL)
                          {
                            levelIt->second->setStrategy(updtMsg.u1.i32);
                          }
                          break;

                        case MID_ADD_SOUND_HIHAT_INSTRUMENT:
                        case MID_UPDATE_SOUND_HIHAT_INSTRUMENT:
                          if(levelIt != hhPlayer->_cymbalSounds._sounds.end() && levelIt->second != NULL)
                          {
                            if(i_msgID == MID_ADD_SOUND_HIHAT_INSTRUMENT)
                            {
                              levelIt->second->_sounds.push_back(static_cast<SoundPlayer*>(updtMsg.u1.pData));
                            }
                            else //MID_UPDATE_SOUND_HIHAT_INSTRUMENT
                            {
                              SoundPlayerVector::iterator itSnd = levelIt->second->_sounds.begin();
                              std::advance(itSnd, updtMsg.indexList[INDEX_SUB_ITEM]);
                              if(itSnd != levelIt->second->_sounds.end())
                              {
                                if(*itSnd != NULL)
                                {
                                  delete *itSnd;
                                }

                                *itSnd = static_cast<SoundPlayer*>(updtMsg.u1.pData);
                              }
                              else
                              {
                                delete static_cast<SoundPlayer*>(updtMsg.u1.pData);
                                updtMsg.u1.pData = NULL;
                              }
                            }
                          }
                          else
                          {
                            delete static_cast<SoundPlayer*>(updtMsg.u1.pData);
                            updtMsg.u1.pData = NULL;
                          }

                          hhPlayer->_cymbalSounds.resetPedalIterator();

                          break;

                        case MID_DELETE_HHIHAT_LEVEL_GROUP:
                          {
                            if(levelIt->second != NULL)
                            {
                              delete levelIt->second;
                            }
                            hhPlayer->_cymbalSounds._sounds.erase(levelIt);
                            hhPlayer->_cymbalSounds.resetPedalIterator();
                          }
                          break;

                        case MID_SET_AUTOLEVEL:
                          hhPlayer->_cymbalSounds.setAutolevelRef(updtMsg.u1.i32);
                          break;

                        case MID_SET_AUTOLEVEL_THRESHOLD:
                          hhPlayer->_cymbalSounds._autolevelThreshold = static_cast<uint8_t>(updtMsg.u1.i32);
                          LOG("Nouveau seuil HH %d\n", hhPlayer->_cymbalSounds._autolevelThreshold);
                          break;
                      }
                    }
                  }
                  else
                  {
                    LOGSTR("ATTENTION : message specifique a un hihat utilise sur un autre type d'instrument\n");
                  }
                  break;


                case MID_UPDATE_HH_PEDAL_INTRUMENT:
                  if(pPlayerBase->getType() == INST_HHPDL)
                  {
                    HiHatPedal* hhPedal = static_cast<HiHatPedal*>(pPlayerBase);

                    VectorFloat::iterator valIt = updtMsg.floatVect.begin();

                    hhPedal->_pdlLevelMngr._closeThreshold = *valIt;
                    ++valIt;
                    hhPedal->_pdlLevelMngr._openThreshold = *valIt;
                    ++valIt;

                    float a, b;
                    hhPedal->_pdlLevelMngr._volumeLawf.law.clear();
                    a = *valIt;
                    ++valIt;
                    b = *valIt;
                    ++valIt;
                    hhPedal->_pdlLevelMngr._volumeLawf.law[a] = b;
                    a = *valIt;
                    ++valIt;
                    b = *valIt;
                    ++valIt;
                    hhPedal->_pdlLevelMngr._volumeLawf.law[a] = b;
                    hhPedal->_pdlLevelMngr._volumeLawf.min = hhPedal->_pdlLevelMngr._volumeLawf.law.begin()->first;
                    hhPedal->_pdlLevelMngr._volumeLawf.max = hhPedal->_pdlLevelMngr._volumeLawf.law.rbegin()->first;
                    hhPedal->_pdlLevelMngr._volumeLawf.print();


                  }
                  else
                  {
                    LOGSTR("ATTENTION : message specifique a un pedal_instrument utilise sur un autre type d'instrument\n");
                  }
                  break;
              }
            }
            else
            {
              LOG("Impossible de trouver d'instrument a la position %d\n", updtMsg.indexList[INDEX_ITEM]);
            }
          }
        }
        else
        {
          LOG("ATTENTION : pas de kit courant\n");
        }
      }
      break;

    case MID_NEW_PREVIEW_SAMPLE:
      {
        SoundItemAutoPtr sndAPtr(static_cast<SoundItem*>(i_pData));
        globalSoundPlayer.reset("preview", sndAPtr, T_NORMAL, 0.0f);
        globalSoundPlayer.updatePan(0.5f);
        gettimeofday(&globalSoundPlayerTime, NULL);
      }
      break;

    case MID_STOP_PREVIEW:
      {
        SoundItemAutoPtr sndAPtr;
        globalSoundPlayer.reset("preview", sndAPtr, T_NORMAL, 0.0f);
      }
      break;

    default:
      printf("ERREUR : type de commande inatendue : %d\n", i_msgID);
      break;
  }
}


void manageCommand(QMessage& i_inputMsg)
{
  switch(i_inputMsg.id)
  {
    case MID_DELETE_INSTRUMENT:
      if(globalDrumKit.get() != NULL)
      {
        if (i_inputMsg.u.i < (int32_t)globalDrumKit->_itemList.size())
        {
          PlayerList::iterator it = globalDrumKit->_itemList.begin();
          std::advance(it, i_inputMsg.u.i);
          globalDrumKit->deleteInstrument(it);
        }
      }
      break;


    case MID_DELETE_GROUP:
      if(globalDrumKit.get() != NULL)
      {
        if (i_inputMsg.u.i < (int32_t)globalDrumKit->_itemList.size())
        {
          PlayerList::iterator it = globalDrumKit->_itemList.begin();
          std::advance(it, i_inputMsg.u.i);

          if((*it)->getType() == INST_GROUP)
          {
            GroupInstrument* pGrp = (GroupInstrument*)(*it);
            if(size_t(i_inputMsg.u2.i) < pGrp->_instruments.size())
            {
              SimpleInstComponentPtrList::iterator grpIt = pGrp->_instruments.begin();
              std::advance(grpIt, i_inputMsg.u2.i);
              if((*grpIt) != NULL)
              {
                delete *grpIt;
              }
              pGrp->_instruments.erase(grpIt);
            }
          }
        }
      }
      break;

    case MID_STOP_CURRENT_KIT:
      globalDrumKit.reset();
      break;

    case MID_TOGGLE_LOCK_HIHAT:
      if(globalDrumKit.get() != NULL)
      {
        globalDrumKit->setHiHatsLock(i_inputMsg.u.i != 0);
      }
      break;

#ifndef BUILD_SIMU
    case MID_SET_FREEVERB_DAMPING:
      globalAmbiance.getFreeverb().setDamping(i_inputMsg.u.f);
      break;

    case MID_SET_FREEVERB_WIDTH:
      globalAmbiance.getFreeverb().setWidth(i_inputMsg.u.f);
      break;

    case MID_SET_FREEVERB_MIX:
      globalAmbiance.getFreeverb().setEffectMix(i_inputMsg.u.f);
      break;

    case MID_SET_FREEVERB_SIZE:
      globalAmbiance.getFreeverb().setRoomSize(i_inputMsg.u.f);
      break;
#endif
    case MID_UPDATE_INSTRUMENT_ATTACK:
      if(globalDrumKit.get() != NULL)
      {
        DrumKit& drumKit = *globalDrumKit;
        PlayerList::iterator it = drumKit._itemList.begin();

        VectorFloatAutoPtr vfap((VectorFloat*)i_inputMsg.u2.pData);
        if(i_inputMsg.u.ui < drumKit._itemList.size())
        {
          std::advance(it, i_inputMsg.u.ui);
          (*it)->updateAttack(vfap);
        }
      }
      break;

    case MID_SET_CLICK:
      globalClick.reset((Click*)i_inputMsg.u.pData);
      break;

    case MID_SET_CLICK_TEMPO:
      if(globalClick.get() != NULL)
      {
        struct timeval period;
        period.tv_sec  = i_inputMsg.u.ul;
        period.tv_usec = i_inputMsg.u2.ul;
        globalClick->setBeatPeriod(period);
      }
      break;

    case MID_SET_CLICK_ACTIVATE:
      if(globalClick.get() != NULL)
      {
        globalClick->activate(i_inputMsg.u.i != 0);
      }
      break;

    case MID_SET_CLICK_VOLUME:
      if(globalClick.get() != NULL)
      {
        globalClick->_clickVolume = i_inputMsg.u.f;
      }
      break;

    case MID_SET_CLICK_SND_MAPPING:
      if(globalClick.get() != NULL)
      {
        SndDefVector* psndMapping = (SndDefVector*)i_inputMsg.u.pData;
        globalClick->setSoundMapping(*psndMapping);
        delete psndMapping;
      }
      break;

    default:
      printf("ERREUR : type de commande inattendue : %d (traitement msg)\n", i_inputMsg.id);
      break;
  }
}

uint32_t maxCmdUs     = 0;
uint32_t maxGetFrames = 0;
uint32_t maxReverb    = 0;
uint32_t maxProc      = 0;
short workBuffer[WORK_BUFFER_SIZE / sizeof(short)]; //on fait �a pour aligner le buffer
char* pWorkBuffer = (char*)&(workBuffer[0]);


mqd_t soundQueueFd  = 0;


void handleSoundQueueMessage(QMessage& inputMsg)
{
  switch(inputMsg.id)
  {
    case MID_DISABLE_SYNTH:
      useSynth = false;
      printf("=======================================\n");
      printf("= Desactivation de la synthese        =\n");
      printf("=======================================\n");
      break;
    case MID_ENABLE_SYNTH:
      useSynth = true;
      printf("=======================================\n");
      printf("= Activation de la synthese           =\n");
      printf("=======================================\n");
      flushAllMidiIn();
      break;

    case MID_ENABLE_AMBIANCE:
      if(inputMsg.u.i != 0)
      {
        globalAmbiance.setType(Ambiance::EFreeVerb);
      }
      else
      {
        globalAmbiance.setType(Ambiance::ENone);
      }
      break;

    case MID_UPDATE_INSTRUMENT_PAN:
    case MID_UPDATE_INSTRUMENT_VOLUME:
    case MID_UPDATE_INSTRUMENT_SOUND_MIN:
    case MID_UPDATE_INSTRUMENT_SOUND_MAX:
    case MID_UPDATE_INSTRUMENT_SOUND_VOL:
    case MID_UPDATE_SOUND_SIMPLE_INSTRUMENT:
    case MID_DELETE_SOUND_SIMPLE_INSTRUMENT:
    case MID_ADD_SOUND_SIMPLE_INSTRUMENT:
    case MID_ADD_SOUND_HHPDL_INSTRUMENT:
    case MID_UPDATE_HIHAT_LEVEL_VOLUME:
    case MID_CHANGE_HIHAT_LEVEL_VALUE:
    case MID_DELETE_ITEM_NOTE_MAPPING:
    case MID_ADD_ITEM_NOTE_MAPPING:
    case MID_ADD_SOUND_HIHAT_INSTRUMENT:
    case MID_UPDATE_SOUND_HIHAT_INSTRUMENT:
    case MID_DELETE_HHIHAT_LEVEL_SOUND:
    case MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT:
    case MID_HHIHAT_SOUND_STRATEGY:
    case MID_REASSIGN_HIHAT_LEVEL_ID:
    case MID_DELETE_HHIHAT_LEVEL_GROUP:
    case MID_ADD_HIHAT_EMPTY_LEVEL:
    case MID_UPDATE_INSTRUMENT_FADE_DURATION:
    case MID_SET_INSTRUMENT_VOLUME_LAW:
    case MID_ADD_EMPTY_HIHAT_INSTRUMENT:
    case MID_ADD_EMPTY_SIMPLE_INSTRUMENT:
    case MID_ADD_EMPTY_GROUP_INSTRUMENT:
    case MID_ADD_EMPTY_PEDAL_INSTRUMENT:
    case MID_REASSIGN_HIHAT_CYMBAL_NOTE_MAPPING:
    case MID_SET_AUTOLEVEL:
    case MID_SET_AUTOLEVEL_THRESHOLD:
    case MID_CREATE_NEW_KIT:
    case MID_UPDATE_GROUP_SOUND_VOL:
    case MID_UPDATE_SOUND_GROUP_INSTRUMENT:
    case MID_DELETE_SOUND_GROUP_INSTRUMENT:
    case MID_SET_GROUP_VOLUME_LAW:
    case MID_ADD_SOUND_GROUP_INSTRUMENT:
    case MID_ADD_GROUP_INSTRUMENT_EMPTY_GROUP:
    case MID_GROUP_SOUND_STRATEGY:
    case MID_ENABLE_AUTOLEVEL:
    case MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT:
    case MID_SET_INST_EQ:
    case MID_UPDATE_HH_PEDAL_INTRUMENT:
      manageCommand(inputMsg.id, inputMsg.u.pData);
      delete (SUpdateMsg*)inputMsg.u.pData;
      break;

    case MID_SET_LOADED_VOLUMLAW:
    case MID_SET_LOADED_DRUMKIT:
    case MID_NEW_PREVIEW_SAMPLE:
    case MID_STOP_PREVIEW:
      manageCommand(inputMsg.id, inputMsg.u.pData);
      break;

    case MID_DELETE_INSTRUMENT:
    case MID_DELETE_GROUP:
    case MID_STOP_CURRENT_KIT:
    case MID_TOGGLE_LOCK_HIHAT:
    case MID_SET_FREEVERB_DAMPING:
    case MID_SET_FREEVERB_WIDTH:
    case MID_SET_FREEVERB_MIX:
    case MID_SET_FREEVERB_SIZE:
    case MID_UPDATE_INSTRUMENT_ATTACK:
    case MID_SET_CLICK:
    case MID_SET_CLICK_TEMPO:
    case MID_SET_CLICK_ACTIVATE:
    case MID_SET_CLICK_VOLUME:
    case MID_SET_CLICK_SND_MAPPING:
      manageCommand(inputMsg);
      break;

    case MID_SET_ATTACK_FACTORS:
      SoundPlayer::_attackPatternAPtr.reset((VectorFloat*)inputMsg.u.pData);

      //ne pas laisser le tableau vide
      if(SoundPlayer::_attackPatternAPtr.get() == NULL)
      {
        SoundPlayer::_attackPatternAPtr.reset(new VectorFloat());
      }

      LOG("Facteurs d'attaque %d\n", uint32_t(SoundPlayer::_attackPatternAPtr->size()));
      break;


    default : printf("A traiter\n"); break;
  }
}

void processSoundQueue()
{
  QMessage inputMsg;
  if(qretrieve(soundQueueFd, inputMsg))
  {
    handleSoundQueueMessage(inputMsg);
  }
}

#define EXEC_INFO_TIMES_COUNT 10
#define EXEC_TIME_MAX_ITER 50
struct STimeInfo
{
    struct timeval times[EXEC_INFO_TIMES_COUNT];
};
struct SExecInfo
{
    uint32_t iterCnt;
    struct timeval startTime;
    struct timeval endTime;

    STimeInfo iterations[EXEC_TIME_MAX_ITER];
};

//#define RECORD_SAMPLES (2 * 44100 * 2 * 30)
//#ifdef RECORD_SAMPLES
//short recordWave[RECORD_SAMPLES];
//uint32_t recordWave_pos = 0;
//#endif


//struct timeval beginWriteDate;
//std::vector<uint32_t> waitDelays;
//#define WAIT_DELAY_MAX 200

#ifndef BUILD_SIMU
void fillSilence(snd_pcm_t* playBackHandle)
{
  static char silenceBuffer[BUFFER_SIZE * CHANNELS * SAMPLE_DEPTH] = {0};
  long silenceRes = snd_pcm_writei(playBackHandle, silenceBuffer, BUFFER_SIZE);
  LOG("Silence : %ld\n", silenceRes);
  if(silenceRes < 0)
  {
    LOG("ERREUR ecriture initiale du silence %s\n", snd_strerror (silenceRes));
  }
}
#endif

#define TARGET_NICE -15

//temp
int amixer_main(int argc, char** argv);

bool gTraces = false;
std::string portIhm = "ttyACM0";
std::string portPiezo;



int main(int argc, char** argv)
{
//  waitDelays.reserve(WAIT_DELAY_MAX);

  for(int i = 0 ; i < argc ; i++)
  {
    if(strcmp(argv[i], "-t") == 0)
    {
      gTraces = true;
    }
    else if((strcmp(argv[i], "-portIhm") == 0) && (i < argc - 1))
    {
      portIhm = argv[i + 1];
    }
    else if((strcmp(argv[i], "-portPiezo") == 0) && (i < argc - 1))
    {
      portPiezo = argv[i + 1];
    }
  }


#ifdef RECORD_MIDI_COMMANDS
  midiCmdsSize = 0;
#endif

  LOG("Demarrage piDrum\n");
  LOG("Traces : %d, portIHM:'%s', portPiezo:'%s'\n", gTraces, portIhm.c_str(), portPiezo.c_str());
  //sleep(5);
  gettimeofday(&startAppDate, NULL);
  pid_t pid = getpid();

  int prevNice = nice(0);
  LOG("Nice courant : %d\n", prevNice);
  if(prevNice <= TARGET_NICE)
  {
    LOG("Relever nice : %d + %d\n", prevNice, TARGET_NICE - prevNice);
	
#ifndef BUILD_SIMU
    nice(TARGET_NICE - prevNice);
#endif
  }
  else
  {
    int curNice  = nice(-1);
    LOG("Nice -1 : %d\n", curNice);
    while(curNice != prevNice && curNice > TARGET_NICE)
    {
      prevNice = curNice;
      curNice = nice(-1);
    }
  }

  LOG("Nice final %d\n", nice(0));

  //Scheduler FIFO
  sched_param sp;
  sp.sched_priority = 90;
  sched_setscheduler(pid, SCHED_FIFO, &sp);

  errno = 0;

  memset(&sp, 0, sizeof(sp));
  int s_param = sched_getparam(pid, &sp);

  if(s_param == -1 && errno != 0)
  {
    LOG("Erreur priorite\n");
    perror("Erreur priorite\n");
  }
  else
  {
    LOG("Priorite : %d\n", sp.sched_priority);
  }

  int sc = sched_getscheduler(pid);
  if(sc < 0)
  {
    perror("Erreur sched_getscheduler");
  }
  else
  {
    LOG("Scheduler : %d (%s)\n", sc, (sc == SCHED_OTHER ? "OTHER" :
                                     (sc == SCHED_BATCH ? "BATCH" :
                                     (sc == SCHED_IDLE  ? "IDLE"  :
                                     (sc == SCHED_FIFO  ? "FIFO"  :
                                     (sc == SCHED_RR    ? "RR"    : "??"))))) );
  }

  LOG("PID : %d\n", pid);

  globalAmbiance.newBuffer(Ambiance::EFreeVerb, CHANNELS, RATE, 0, SOUND_CHUNK);


#ifdef TOGGLE_PIN_ON_NOTE_ON
  if(wiringPiSetup () == -1)
  {
    printf("Echec init wiringPi\n");
  }
  else
  {
    printf("Succes init wiringPi\n");
    pinMode (MINI_PIN_NUMBER, OUTPUT) ;
  }
#endif


  ////////////////////////////////////
  //Fonctions de test divers et varies
  // midiTestLoopBack( 10 );
  // testLatenceHitToMidi();
  ////////////////////////////////////

  //creation du context
  Context::instance(DEFAULT_CONFIG_FILE);

  //ouverture de la file pour la tache de son
  soundQueueFd = openQueue(Q_SOUND_NAME, Q_MAX_MSG, O_RDONLY, Q_MAX_MSG_SIZE);

  //ouverture de la file vers le synthetiseur
  Context::getInstance()._cfgQueueFd = openQueue(Q_CFG_NAME, Q_MAX_MSG, O_WRONLY, Q_MAX_MSG_SIZE);

  Context::getInstance()._recQueueFd = openQueue(Q_REC_NAME, Q_MAX_MSG, O_WRONLY, Q_MAX_MSG_SIZE);

  //instancier le config manager et le gestionnaire d'enregistrement
  RecManager::createInstance().start();
  ConfigManager configManager;

  //lancement de l'interface config

  configManager.start();

  //Attente de la configuration initiale
  bool cfgDone = false;
  while(!cfgDone)
  {
    QMessage inputMsg;
    if(qretrieve(soundQueueFd, inputMsg))
    {
      handleSoundQueueMessage(inputMsg);

      if(globalDrumKit.get() != NULL && globalVolumeLaws.get() != NULL)
      {
        cfgDone = true;
        printf("Config initiale recue\n");
      }
    }
    else
    {
      sleep(1);
    }
  }
  sleep(1);


  //temp
  //testPcmSettings();

#ifndef BUILD_SIMU
  pcm_format = SND_PCM_FORMAT_S32;
#endif

  struct timeval now;
  struct timeval dummy;

  gettimeofday(&startDate, NULL);
  lastRecord      = startDate;

  // float baseDurationus = 1000000.0f * (4 * 60.0f / float(tempo)) / float(tempoBase);
  // long patternDuration = tempoBase * baseDurationus;
  // int currentPatternPos = 0;

  //int patternLeft = 4;
  bool done = false;

  SerialReader* preader = new SerialReader("ttyAMA0", B38400);
  preader->start();
  serialReaders.push_back(preader);

  if(portPiezo.length() != 0)
  {
    SerialReader* preader = new SerialReader(portPiezo, B230400);
    preader->start();
    serialReaders.push_back(preader);
  }

#ifndef BUILD_SIMU
  openPlayBack(&playback_handle);
  printf("playback : PCM state: %s\n", snd_pcm_state_name(snd_pcm_state(playback_handle)));
#endif
  struct timeval tempTime;

#define HIST_SIZE 2000
#define HIST_NELEMS 10
  int histPos  = 0;
  static struct timeval histLoop[HIST_SIZE][HIST_NELEMS];
  memset(histLoop, 0, sizeof(histLoop));

#define EXEC_INFO_SIZE 100
  SExecInfo einfo[EXEC_INFO_SIZE];
  uint32_t execInfoCnt = 0;
  memset(einfo, 0, sizeof(einfo));

  struct timeval baseSec;
  gettimeofday(&baseSec, NULL);


  /*struct timespec nsDuration;
  nsDuration.tv_sec  = 0;
  nsDuration.tv_nsec = 50;*/



  //watchdog
  SoundWatchdog sndWD;
  sndWD.start();

  try
  {
    LOG("Lancement sequenceur !\n");

    flushAllMidiIn();

    LOG("Midi flushed\n");

#ifdef RECORD_MIDI_COMMANDS
    gettimeofday(&lastMidiCmd, NULL);
#endif

    static struct timeval prevLoopTime;
    gettimeofday(&prevLoopTime, NULL);

    struct timeval loopStartTime;
    gettimeofday(&loopStartTime, NULL);


    uint32_t loopCnt = 0;
    uint32_t maxloopcnt = 500;
    std::vector<uint32_t> v1, v1_, v2, v2_;
    v1.reserve(maxloopcnt);
    v1_.reserve(maxloopcnt);
    v2.reserve(maxloopcnt);
    v2_.reserve(maxloopcnt);

    struct timeval lastWriteDate;

#ifndef BUILD_SIMU
    //preremplir le buffer de silence
    fillSilence(playback_handle);
#endif

    gettimeofday(&lastWriteDate, NULL);

    sndWD.post();

    while(!done /*&& histPos < HIST_SIZE - 1*/)
    {
      int histLoopIdx = 0;
      gettimeofday(&now, NULL);
      histLoop[histPos][histLoopIdx++] = now; //0
      timeval_subtract (dummy, now, baseSec);
      //uint32_t locdiff = dummy.tv_sec * 1000000 + dummy.tv_usec;

      //printf("Loop %u us\n", locdiff);
      prevLoopTime = now;

     /* if(dummy.tv_sec > 5)
      {
        printf("Fin du sequencement\n");
        done = true;
      }*/

      // if(gpioRead(gpioNum) != msgInState)
      // {
      // msgInState = gpioRead(gpioNum);
      // gettimeofday(&gpioToggleDate, NULL);
      // //printf("Basculement GPIO\n");
      // }

      loopCnt++;
      static int ePipeCnt = 0;

      sndWD.post();

      /*if(ePipeCnt >= 5)
        done = true;
*/
      gettimeofday(&tempTime, NULL);

      //si besoin calculer ici le temps qu'a pris la boucle ...

      histLoop[histPos][histLoopIdx++] = tempTime; //1

      //recuperer le son

      memset(pWorkBuffer, 0, SOUND_CHUNK * FRAME_SIZE);

      float *fBuffer = globalAmbiance.getNextSegment();

      if(useSynth && globalDrumKit.get() != NULL && globalVolumeLaws.get() != NULL)
      {
        struct timeval cmdStart, cmdEnd, cmdRes;

        gettimeofday(&cmdStart, NULL);
        globalDrumKit->getFrames(fBuffer, SOUND_CHUNK);
        gettimeofday(&cmdEnd, NULL);

        timeval_subtract (cmdRes, cmdEnd, cmdStart);
        uint32_t locdiff = cmdRes.tv_sec * 1000000 + cmdRes.tv_usec;
        if(locdiff > maxGetFrames)
        {
          maxGetFrames = locdiff;
        }
      }

      //s'il y a un aper�u en cours
      if(globalSoundPlayer.isValid())
      {
        if(globalSoundPlayer.isActive())
        {
          globalSoundPlayer.getFrames(fBuffer, SOUND_CHUNK);
          //si c'est fini
          if(!globalSoundPlayer.isActive())
          {
            gettimeofday(&globalSoundPlayerTime, NULL);
          }
        }
        else
        {
          struct timeval loc_now, loc_dummy;
          gettimeofday(&loc_now, NULL);
          timeval_subtract (loc_dummy, loc_now, globalSoundPlayerTime);
          if(loc_dummy.tv_sec != 0 || loc_dummy.tv_usec >= 500000)
          {
            globalSoundPlayer.addActiveSound(1.0f);
          }
        }
      }

      //appliquer l'ambiance


      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //2

      histLoop[histPos][HIST_NELEMS - 1] = histLoop[histPos][0];
      histLoop[histPos][HIST_NELEMS - 2] = histLoop[histPos][0];

      static struct timeval startWrite;
      static struct timeval endWrite;
      static struct timeval writeDuration;
      gettimeofday(&startWrite, NULL);

      SExecInfo& curExecInfo = einfo[execInfoCnt];
      curExecInfo.iterCnt = 0;
      curExecInfo.startTime = startWrite;

      {

        struct timeval loc_now, loc_dummy;
        gettimeofday(&loc_now, NULL);
        timeval_subtract (loc_dummy, loc_now, now);
        uint32_t locdiff = loc_dummy.tv_sec * 1000000 + loc_dummy.tv_usec;
        if(locdiff > maxProc)
        {
          maxProc = locdiff;
          LOG("Max Proc : %dus\n", maxProc);
        }
      }


      if(v1.size() < maxloopcnt)
      {
        struct timeval loc_now, loc_dummy;
        gettimeofday(&loc_now, NULL);
        timeval_subtract (loc_dummy, loc_now, loopStartTime);
        uint32_t locdiff = loc_dummy.tv_sec * 1000000 + loc_dummy.tv_usec;

        v1.push_back(locdiff);
        v1_.push_back(0);
      }

      if(v1.size() < maxloopcnt)
      {
        struct timeval loc_now, loc_dummy;
        gettimeofday(&loc_now, NULL);
        timeval_subtract (loc_dummy, loc_now, loopStartTime);
        uint32_t locdiff = loc_dummy.tv_sec * 1000000 + loc_dummy.tv_usec;

        v1.push_back(locdiff);
        v1_.push_back(1);
      }
//        LOGSTR("suite\n");


#if !defined(NO_SOUND) || defined(CAPTURE_SOUND)
      globalAmbiance.applyEffectNoConvert();

      //gestion metronome
      if(globalClick.get() != NULL)
      {
        globalClick->getFrames(fBuffer, SOUND_CHUNK);
      }

      //gestion de la lecture de ce qui a ete enregistre
      RecManager::getFrames(fBuffer, SOUND_CHUNK);

      char* chunkWithEffects = globalAmbiance.final();
#endif

//#ifdef RECORD_SAMPLES
//        if(recordWave_pos + (SOUND_CHUNK * 2 * 2) > RECORD_SAMPLES)
//        {
//          done = true;
//        }
//        else
//        {
//          memcpy(&recordWave[recordWave_pos], chunkWithEffects, (SOUND_CHUNK * 2 * 2));
//          recordWave_pos += (SOUND_CHUNK * 2 * 2);
//        }
//#endif

      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //3

#ifdef COMPUTE_CPU_LOAD
      gettimeofday(&cpu_load_date_a, NULL);
      if(cpu_load_date_b.tv_sec != 0 || cpu_load_date_b.tv_usec != 0)
      {
        cpu_load_cumul += (cpu_load_date_a - cpu_load_date_b);

        cpu_load_cnt++;

        if(cpu_load_cnt == COMPUTE_CPU_LOAD_MEAN_CNT)
        {
          struct timeval total = (cpu_load_date_a - cpu_load_total_time);
          int64_t cumul   = cpu_load_cumul.tv_sec * 1000000 + cpu_load_cumul.tv_usec;
          int64_t total64 = total.tv_sec * 1000000          + total.tv_usec;
          int64_t final   = (100 * cumul) / total64;
          LOG("charge : %lld (cumul %lld, total64 %lld, b %ld.%06ld, a %ld.%06ld)\n", final, cumul, total64, cpu_load_date_b.tv_sec, cpu_load_date_b.tv_usec, cpu_load_date_a.tv_sec, cpu_load_date_a.tv_usec);

          memset(&cpu_load_cumul, 0, sizeof(cpu_load_cumul));
          cpu_load_cnt        = 0;
          cpu_load_total_time = cpu_load_date_a;
        }
      }
      else
      {
        cpu_load_total_time = cpu_load_date_a;
      }
#endif

//        gettimeofday(&beginWriteDate, NULL);

      bool gotEpipe = false;
      //ecrire le son en mode bloquant
      uint32_t pos           = 0;
      uint32_t framesLeft    = SOUND_CHUNK;
      //ecriture en plusieurs fois
      while(framesLeft != 0)
      {
        gettimeofday(&startWrite, NULL);

        STimeInfo& timeInfo = curExecInfo.iterations[curExecInfo.iterCnt];
        timeInfo.times[0] = startWrite;
		long res = 0;
#if defined(NO_SOUND) or defined(BUILD_SIMU)
        res = framesLeft;
        struct timespec ts = {0, 100000};
        nanosleep(&ts, NULL);
#else
        res = snd_pcm_writei(playback_handle, &chunkWithEffects[pos], std::min(framesLeft, (uint32_t)SOUND_WRITE_SEGMENT_SIZE));
#endif

        gettimeofday(&endWrite, NULL);
        timeval_subtract(writeDuration, endWrite, startWrite);
        histLoop[histPos][HIST_NELEMS - 1].tv_sec  += writeDuration.tv_sec;
        histLoop[histPos][HIST_NELEMS - 1].tv_usec += writeDuration.tv_usec;
        while(histLoop[histPos][HIST_NELEMS - 1].tv_usec >= 1000000)
        {
          histLoop[histPos][HIST_NELEMS - 1].tv_usec -= 1000000;
          histLoop[histPos][HIST_NELEMS - 1].tv_sec++;
        }

        timeInfo.times[1] = endWrite;

        if(res < 0)
        {
          if(-res == EPIPE)
          {
            gotEpipe = true;
            //gettimeofday(&histLoop[histPos][HIST_NELEMS - 1], NULL);
            LOG("================ EPIPE ================== %d (boucle %d)\n", framesLeft, loopCnt);
            ePipeCnt++;

            QMessage qm;
            qm.id = MID_PIPE_CNT_UPDATE;
            qm.u.i = ePipeCnt;
            qsend(Context::getInstance()._cfgQueueFd, qm);

            gettimeofday(&startWrite, NULL);
            timeInfo.times[2] = startWrite;
            int errcode = 0;
#ifndef BUILD_SIMU
			errcode = snd_pcm_recover(playback_handle, res, 1);
#endif
            LOG("Resultat recover : %d\n", errcode);
            if(errcode < 0)
            {
#ifndef BUILD_SIMU
              LOG("ERREUR Echec recover %s\n", snd_strerror (errcode));
#endif
            }
#ifndef BUILD_SIMU
            //re-remplir le buffer son de silence
            fillSilence(playback_handle);
#endif

            gettimeofday(&endWrite, NULL);
            timeInfo.times[3] = endWrite;
            timeval_subtract (writeDuration, endWrite, startWrite);
            histLoop[histPos][HIST_NELEMS - 2].tv_sec  += writeDuration.tv_sec;
            histLoop[histPos][HIST_NELEMS - 2].tv_usec += writeDuration.tv_usec;
            while(histLoop[histPos][HIST_NELEMS - 2].tv_usec >= 1000000)
            {
              histLoop[histPos][HIST_NELEMS - 2].tv_usec -= 1000000;
              histLoop[histPos][HIST_NELEMS - 2].tv_sec++;
            }

            if(errcode < 0)
            {
#ifndef BUILD_SIMU
              printf("erreur fatale %d : %s\n", errcode, snd_strerror (errcode));
#endif
            }

            gettimeofday(&timeInfo.times[4], NULL);

          }
          else if(-res == EAGAIN)
          {

            gettimeofday(&timeInfo.times[5], NULL);
            //ne rien faire
            //nanosleep(&nSleep, NULL);
          }
          else
          {
#ifndef BUILD_SIMU
            printf ("erreur %ld (boucle %d): %s (EAGAIN=%d, EBADFD=%d, EPIPE=%d, ESTRPIPE=%d)\n", res, loopCnt, snd_strerror (res), EAGAIN, EBADFD, EPIPE, ESTRPIPE);
            //on ferme et on reouvre le driver
            snd_pcm_drop(playback_handle);
            snd_pcm_close(playback_handle);
            openPlayBack(&playback_handle);
#endif
          }
        }
        else
        {
          gettimeofday(&timeInfo.times[6], NULL);
          framesLeft -= res;
          pos        += res * CHANNELS * SAMPLE_DEPTH; //CHANNELS canaux, SAMPLE_DEPTH octets par canal
        }


        gettimeofday(&timeInfo.times[EXEC_INFO_TIMES_COUNT - 1], NULL);

        if(curExecInfo.iterCnt < EXEC_TIME_MAX_ITER - 1)
        {
          curExecInfo.iterCnt++;
        }
      }
      gettimeofday(&curExecInfo.endTime, NULL);
      gettimeofday(&lastWriteDate, NULL);

      alsaCntCounter++;


//        waitDelays.push_back(uint32_t((curExecInfo.endTime.tv_sec * 1000000LL + curExecInfo.endTime.tv_usec) - (beginWriteDate.tv_sec * 1000000LL + beginWriteDate.tv_usec)));
//        if(waitDelays.size() == WAIT_DELAY_MAX)
//        {
//          std::ostringstream ostr;
//          for(std::vector<uint32_t>::iterator it = waitDelays.begin() ; it != waitDelays.end() ; ++it )
//          {
//            ostr << *it << std::endl;
//          }
//          LOG(ostr.str().c_str());
//
//          waitDelays.clear();
//        }

#ifdef COMPUTE_CPU_LOAD
      gettimeofday(&cpu_load_date_b, NULL);
#endif

      if(v1.size() < maxloopcnt)
      {
        struct timeval loc_now, loc_dummy;
        gettimeofday(&loc_now, NULL);
        timeval_subtract (loc_dummy, loc_now, loopStartTime);
        uint32_t locdiff = loc_dummy.tv_sec * 1000000 + loc_dummy.tv_usec;

        v1.push_back(locdiff);
        v1_.push_back(2);
      }

      if(gotEpipe)
      {
        if(execInfoCnt < EXEC_INFO_SIZE - 1)
        {
          execInfoCnt++;
        }
      }
      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //4


#ifdef CAPTURE_SOUND
      manageCapture(chunkWithEffects, SOUND_CHUNK * FRAME_SIZE);
#endif

      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //5

      //voila, il nous reste du temps pour lire le midi ...

      gettimeofday(&now, NULL);

      int nBytes = 0;
      unsigned char* pBuffer = NULL;
#ifdef PLAY_REC2
      while(manageMidiRec2(now, pBuffer, nBytes))
#else
      for(TPSerialReaders::iterator itReader = serialReaders.begin() ; itReader != serialReaders.end() ; ++itReader)
      {
        while((*itReader)->traiterMidi(now, pBuffer, nBytes))
#endif
      {
        if(nBytes == 3)
        {
#ifdef TOGGLE_PIN_ON_NOTE_ON
          digitalWrite (MINI_PIN_NUMBER, (midiPinCmd == 0 ? 1 : 0));
          if(midiPinCmd == 0)
          {
            midiPinCmd = 1;
          }
          else
          {
            midiPinCmd = 0;
          }
#endif

          //transmettre la commande MIDI au gestionnaire

          QMessage qm;
          qm.id = MID_MIDI_CMD;
          char* midiBuffer = new char[nBytes + 1];
          midiBuffer[0] = nBytes;
          memcpy(&midiBuffer[1], pBuffer, nBytes);
          qm.u.pData = midiBuffer;
          qsend(Context::getInstance()._cfgQueueFd, qm);

          //enregistrer
#ifdef RECORD_MIDI_COMMANDS
          if(midiCmdsSize >= RECORD_MIDI_COMMANDS_COUNT)
          {
            flushMidiCmds(false);
            midiCmdsSize = 0;
          }

          struct timeval midiNow;
          gettimeofday(&midiNow, NULL);
          dummy = midiNow - lastMidiCmd;


          midiCmds[midiCmdsSize].t = ((dummy.tv_sec * 1000000LL) + dummy.tv_usec) / 1000LL;
          midiCmds[midiCmdsSize].p1 = pBuffer[0];
          midiCmds[midiCmdsSize].p2 = pBuffer[1];
          midiCmds[midiCmdsSize].p3 = pBuffer[2];
          midiCmds[midiCmdsSize].sndCycle = alsaCntCounter;
          midiCmdsSize ++;
          lastMidiCmd = midiNow;
#endif


          LOG("midi cmd : 0x%02X, 0x%02X, 0x%02X\n", pBuffer[0], pBuffer[1], pBuffer[2]);
          if(useSynth && globalDrumKit.get() != NULL)
          {
            struct timeval cmdStart, cmdEnd, cmdRes;

            gettimeofday(&cmdStart, NULL);
            globalDrumKit->command(pBuffer[0], pBuffer[1], pBuffer[2]);
            gettimeofday(&cmdEnd, NULL);

            timeval_subtract (cmdRes, cmdEnd, cmdStart);
            uint32_t locdiff = cmdRes.tv_sec * 1000000 + cmdRes.tv_usec;
            if(locdiff > maxCmdUs)
            {
              LOG("New cmd max %d us\n", locdiff);
              maxCmdUs = locdiff;
            }
          }
        }

        //reinit pour le prochain tour
        nBytes = 0;
      }
#ifndef PLAY_REC2
      }
#endif

#ifdef RECORD_MIDI_COMMANDS
      struct timeval midiNow;
      gettimeofday(&midiNow, NULL);
      dummy = midiNow - lastMidiCmd;

      if(midiCmdsSize == 0)
      {
        lastMidiCmd = midiNow;
      }

      if(midiCmdsSize != 0 && (((dummy.tv_sec * 1000000LL) + dummy.tv_usec) / 1000LL) >= RECORD_MIDI_COMMANDS_TIMEOUT)
      {
        flushMidiCmds(true);
        lastMidiCmd = midiNow;
        midiCmdsSize = 0;
      }
#endif



      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //6
      //et traiter les messages de la file
      while(!isEmpty(soundQueueFd))
      {
        processSoundQueue();
      }


      gettimeofday(&histLoop[histPos][histLoopIdx++], NULL); //7

      if(histPos < HIST_SIZE - 1)
      {
        histPos++;
      }
    }
  }
  catch (std::exception& e)
  {
    printf("Exception \n");
  }
  catch (...)
  {
    printf("Exception ... \n");
  }

#ifndef BUILD_SIMU
  snd_pcm_drop(playback_handle);
  printf("dropped\n");
  snd_pcm_close (playback_handle);
  printf("closed\n");
#endif

  for(TPSerialReaders::iterator itReader = serialReaders.begin() ; itReader != serialReaders.end() ; ++itReader)
  {
    (*itReader)->stop();
    (*itReader)->join();
    delete *itReader;
  }
  serialReaders.clear();

  //if(midiin != NULL) delete midiin;

#ifdef DO_RECORD_PATTERNS
  for(int i = 0 ; i < midiRecordCount ; i++)
  {
    printf("{%ld, %f, %d, {", midiRecord[i].timestamp, midiRecord[i].stamp, midiRecord[i].nBytes);
    for(int j = 0 ; j < midiRecord[i].nBytes ; j++)
    {
      printf("0x%02X, ", midiRecord[i].bytes[j]);
    }
    printf("}},\n");
  }
#endif

  configManager.stop();
  configManager.join();

  for(int i = 0 ; i < histPos ; i++)
  {
    for(int j = 0 ; j < HIST_NELEMS ; j++)
    {
      static struct timeval diffres;
      timeval_subtract (diffres, histLoop[i][j], startAppDate);

      //printf("%4ld,%06ld\t", (histLoop[i][j].tv_sec =! 0 ? histLoop[i][j].tv_sec - startAppDate.tv_sec : 0), histLoop[i][j].tv_usec);
      printf("%4ld,%06ld\t", diffres.tv_sec, diffres.tv_usec);
    }
    printf("\n");
  }


#define EXEC_INFO_TIMES_COUNT 10
#define EXEC_TIME_MAX_ITER 50

//  for(uint32_t i = 0 ; i < execInfoCnt ; i++)
//  {
//    if(einfo[i].iterCnt != 0)
//    {
//      static struct timeval diffres;
//      timeval_subtract (&diffres, &einfo[i].startTime, &startAppDate);
//      printf("%u\t%4ld,%06ld\t", i, diffres.tv_sec, diffres.tv_usec);
//      timeval_subtract (&diffres, &einfo[i].endTime, &einfo[i].startTime);
//      printf("%4ld,%06ld\n", diffres.tv_sec, diffres.tv_usec);
//      for(uint32_t j = 0 ; j < einfo[i].iterCnt ; j++)
//      {
//        printf(" %u\t", j);
//        for(uint32_t h = 1 ; h < EXEC_INFO_TIMES_COUNT ; h++)
//        {
//          timeval_subtract (&diffres, &einfo[i].iterations[j].times[h], &einfo[i].iterations[j].times[0]);
//          printf("%4ld,%06ld\t", diffres.tv_sec, diffres.tv_usec);
//        }
//        printf("\n");
//      }
//    }
//  }

  sndWD.stop();

  return 0;
}

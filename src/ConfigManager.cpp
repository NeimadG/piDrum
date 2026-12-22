
#include "ConfigManager.h"
#include <stdio.h>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include "StreamSocket.h"
#include "alias_cast.h"
#include <string.h>
#include <fstream>
#include <iostream>
#include "messages.h"
#include "serial.h"
#include "utils.h"

extern std::string portIhm;

char ConfigManager::_messageBuffer[MESSAGE_BUFFER_SIZE];

ConfigManager::ConfigManager():
    Thread(10),
    _saveCfgTimeout(0),
    _synthMsgQueue(0)
{

}


void ConfigManager::onStart()
{
  LOG("Infos ConfigManager\n");

  int policy = 0;
  sched_param sp;
  memset(&sp, 0, sizeof(sp));
  int s_param = pthread_getschedparam(pthread_self(), &policy, &sp);

  if(s_param == -1 && errno != 0)
  {
    LOG("Erreur priorite\n");
    perror("Erreur priorite\n");
  }
  else
  {
    LOG("Scheduler : %d (%s)\n", policy, (policy == SCHED_OTHER ? "OTHER" :
                                     (policy == SCHED_BATCH ? "BATCH" :
                                     (policy == SCHED_IDLE  ? "IDLE"  :
                                     (policy == SCHED_FIFO  ? "FIFO"  :
                                     (policy == SCHED_RR    ? "RR"    : "??"))))) );
    LOG("Priorite : %d\n", sp.sched_priority);
  }

  //ouverture de la file vers le synthetiseur
  Context::getInstance()._configManagerQueue = openQueue(Q_SOUND_NAME, Q_MAX_MSG, O_WRONLY, Q_MAX_MSG_SIZE);

  //ouverture de la file vers la tache ConfigManager
  _synthMsgQueue = openQueue(Q_CFG_NAME, Q_MAX_MSG, O_RDONLY, Q_MAX_MSG_SIZE);

  _ioWatcher.addReadMonitoring(&_synthMsgQueue);

  Context::getInstance().load();

  //tenter d'ouvrir en boucle le port serie
  while( openSerial((std::string("/dev/") + portIhm).c_str()) == false )
  {
    usleep(100000);
  }
  usleep(100000);

  _ioWatcher.addReadMonitoring(getSerialFd());
  printf("Serial FD %d\n", *getSerialFd());
  //demarrer la machine d etat
  printf("Demarrage ME\n");
  _ihmStateMachine.setState(ISM::IhmStateMachine::ISM_STARTUP);

  printf("Configuration par defaut chargee\n");


  Context::getInstance()._serialTimeout     = _ioWatcher.createNewTimer();
  Context::getInstance()._sndPreviewTimeout = _ioWatcher.createNewTimer();
  Context::getInstance()._hihatLockTimeout  = _ioWatcher.createNewTimer();
  Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._sndPreviewTimeout, Context::TC_CREATE_TIMEOUT, 500));


  //lancer le timer pour la sauvegarde
  _saveCfgTimeout = _ioWatcher.createNewTimer();
  FWK::timeval_t pto = {1, 0};
  _ioWatcher.setPeriodical(_saveCfgTimeout, pto, true);
}

void ConfigManager::onExecute()
{
  //executer les commandes de gestion des timers
  for(Context::TimerCmdList::iterator it = Context::getInstance()._timeCmds.begin() ;
                                      it != Context::getInstance()._timeCmds.end()  ;
                                      ++it)
  {
    switch(it->cmd)
    {
      case Context::TC_DELETE:
        _ioWatcher.clearTimer(it->id);
        break;
      case Context::TC_STOP:
        _ioWatcher.stopTimer(it->id);
        break;
      case Context::TC_START_TIMEOUT:
        {
          FWK::timeval_t tv;
          tv.tv_sec  = it->ms / 1000;
          tv.tv_usec = (it->ms % 1000) * 1000;
          _ioWatcher.setTimeout(it->id, tv);
        }
        break;
      case Context::TC_CREATE_TIMEOUT:
        {
          FWK::timeval_t tv;
          tv.tv_sec  = it->ms / 1000;
          tv.tv_usec = (it->ms % 1000) * 1000;
          _ioWatcher.setTimeout(it->id, tv, false);
        }
        break;
      case Context::TC_START_PERIODICAL:
        {
          FWK::timeval_t tv;
          tv.tv_sec  = it->ms / 1000;
          tv.tv_usec = (it->ms % 1000) * 1000;
          _ioWatcher.setPeriodical(it->id, tv);
        }
        break;
      case Context::TC_RESTART:
        _ioWatcher.stopTimer(it->id);
        _ioWatcher.startTimer(it->id);
        break;
    }
  }
  Context::getInstance()._timeCmds.clear();

  _ioWatcher.waitForIOReady();

  for(FWK::IOWatcher::const_iterator iter = _ioWatcher.begin() ; iter != _ioWatcher.end() ; ++iter)
  {
    if(iter->type == FWK::IO_READ && iter->ptr == (void*)getSerialFd())
    {
      _ihmStateMachine.handleSerialData();
    }
    else if(iter->type == FWK::IO_READ && iter->ptr == (void*)&_synthMsgQueue)
    {
      QMessage qm;
      if(qretrieve(_synthMsgQueue, qm))
      {
        _ihmStateMachine.handleQueueMessage(qm);
      }

      //gerer la suppression de donnees le cas echeant
      if(qm.id == MID_MIDI_CMD)
      {
        char* pChar = (char*)qm.u.pData;
        delete[] pChar;
      }
    }
    else if(iter->type == FWK::IO_TIMEOUT)
    {
      _ihmStateMachine.onTimer(iter->timerId);

      if(iter->timerId == _saveCfgTimeout)
      {
        Context::getInstance().handleSaveConfig();
      }
    }
    else
    {
      printf("select inconnu : %d %p\n", iter->type, iter->ptr);
    }
  }
}


void ConfigManager::onEnd()
{
}



#ifndef __ConfigManager_H_
#define __ConfigManager_H_

#include "Thread.h"
#include "pugixml.hpp"
#include "TcpServer.h"
#include "IOWatcher.h"
#include "queue.h"
#include "IhmStateMachine.h"
#include "Context.h"
#include "defs.h"

#define MAX_MESSAGE_SIZE (1024*1024)
#define ENDOFMESSAGE_SIZE (1 + sizeof(uint32_t))
#define MESSAGE_BUFFER_SIZE (MAX_MESSAGE_SIZE + ENDOFMESSAGE_SIZE)

class ConfigManager : public FWK::Thread
{
  private:
    FWK::IOWatcher           _ioWatcher;
    static char              _messageBuffer[MESSAGE_BUFFER_SIZE];

    ISM::IhmStateMachine     _ihmStateMachine;

    FWK::IoTimerId           _saveCfgTimeout;
    mqd_t                    _synthMsgQueue;      //messages vers la tache de config

  protected:
    virtual void onStart();
    virtual void onExecute();
    virtual void onEnd();

  public:
    ConfigManager();

};


#endif

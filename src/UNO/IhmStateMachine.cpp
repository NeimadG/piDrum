/*
 * IhmStateMachine.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "IhmStateMachine.h"
#include "serial.h"
#include <unistd.h>
#include "PAGES/ihmStartupState.h"
#include "PAGES/MainPageState.h"
#include "PAGES/AudioPageState.h"
#include "PAGES/KitPageState.h"
#include "PAGES/ProgPageState.h"
#include "PAGES/ProgPageNewItemState.h"
#include "PAGES/BrowserPageState.h"
#include "PAGES/HiHatProgPageState.h"
#include "PAGES/HiHatLvlPageState.h"
#include "PAGES/RenamePageState.h"
#include "PAGES/VolLawPage.h"
#include "PAGES/GroupPageState.h"
#include "PAGES/ProgPageDefGroupState.h"
#include "PAGES/EffectPageState.h"
#include "PAGES/AttackProgPage.h"
#include "PAGES/AttEffectPage.h"
#include "PAGES/ClickPageState.h"
#include "PAGES/RecordPageState.h"
#include "PAGES/EquIndPageState.h"
#include "PAGES/HHPedalPage.h"

namespace ISM
{
  IhmStateMachine::IhmStateMachine():
    UnoBaseState("IhmStateMachine", NULL, ISM_STATE_NB)
  {
    //creer les items communs
    UnoBaseState::initCommonItems();

    //instancier les etats
    addState(new STARTUP::ihmStartupState(this));
    addState(new MAIN::MainPageState(this));
    addState(new AUDIO::AudioPageState(this));
    addState(new KITPROG::KitPageState(this));
    addState(new PROGNEW::ProgPageNewItemState(this));
    addState(new PROG::ProgPageState(this));
    addState(new BROWSE::BrowserPageState(this));
    addState(new HHPROG::HiHatProgPageState(this));
    addState(new HHPROGLVL::HiHatLvlPageState(this));
    addState(new RNM::RenamePageState(this));
    addState(new VOLLAW::VolLawPageState(this));
    addState(new GRPPROG::GroupPageState(this));
    addState(new DEFGROUP::ProgPageDefGroupState(this));
    addState(new EFFECT::EffectPageState(this));
    addState(new ATTACKPROG::AttackProgPage(this));
    addState(new ATTACK_EFFECT::AttEffectPage(this));
    addState(new CLICK::ClickPageState(this));
    addState(new RECORD::RecordPageState(this));
    addState(new EQUIND::EquIndPageState(this));
    addState(new HHPDL::HHPedalPage(this));



    deactivate();

    //couleur pour effacer les dessins
    _clearColor[0] = 255;
    _clearColor[1] = 255;
    _clearColor[2] = 255;
  }

  IhmStateMachine::~IhmStateMachine()
  {
    closeSerial();
  }

  void IhmStateMachine::handleData(const ParamValue& /*i_field*/)
  {
    //todo
  }

  void IhmStateMachine::handleSerialData()
  {
    static_cast<UnoBaseState*>(getDeepestState())->handleFrame();
  }

  void IhmStateMachine::handleQueueMessage(const QMessage& i_qm)
  {
    //traiter les cas generiques

    switch(i_qm.id)
    {
      case MID_PIPE_CNT_UPDATE:
        Context::getInstance()._epipeCnt = i_qm.u.i;
        break;

      case MID_RECORD_DATA_CHUNK:
        Context::getInstance()._recordChunks.push_back((SRecChunk*)i_qm.u.pData);
        break;
    }


    static_cast<UnoBaseState*>(getDeepestState())->handleMessage(i_qm);
  }

  void IhmStateMachine::onTimer(FWK::IoTimerId i_id)
  {
    if(i_id == Context::getInstance()._serialTimeout)
    {
      onSerialTimeout();
    }
    else if(i_id == Context::getInstance()._hihatLockTimeout)
    {
      onHiHatLockTimeout();
    }
    else
    {
      static_cast<UnoBaseState*>(getDeepestState())->onTimer(i_id);
    }
  }

  void IhmStateMachine::onHiHatLockTimeout()
  {
    Context::getInstance()._hiHatLockReady = true;
    if(Context::getInstance()._previousHihatLockStatus != Context::getInstance()._pendingHihatLockStatus)
    {
      static_cast<UnoBaseState*>(getDeepestState())->handleHihatLockBtn(Context::getInstance()._pendingHihatLockStatus);
    }
    Context::getInstance()._pendingHihatLockStatus = E_NONE;
  }

  void IhmStateMachine::onSerialTimeout()
  {
    //reset de la comunication
    static_cast<UnoBaseState*>(getDeepestState())->resetComm();

    //reset de la machine d'etats
    deactivate();
    setState(ISM_STARTUP);
  }
};

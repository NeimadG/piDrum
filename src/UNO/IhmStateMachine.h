/*
 * IhmStateMachine.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_IHMSTATEMACHINE_H_
#define SRC_UNO_IHMSTATEMACHINE_H_

#include "UnoBaseState.h"

namespace ISM
{
  class IhmStateMachine : public UnoBaseState
  {
    public:
      enum EIhmStateMachineState
      {
        ISM_STARTUP,
        ISM_MAIN_PAGE,
        ISM_AUDIO,
        ISM_KIT_PAGE,
        ISM_PROG_NEWITEM,
        ISM_PROG_PAGE,
        ISM_FILE_BROWSER,
        ISM_HIHAT_PROG_PAGE,
        ISM_HIHAT_LEVEL_PROG_PAGE,
        ISM_RENAME_PAGE,
        ISM_VOLLAW_PAGE,
        ISM_PROG_GROUP,
        ISM_PROG_DEFROUP,
        ISM_EFFECT_PAGE,
        ISM_ATTACK_PROG_PAGE,        //configuration statique de l'attaque en fonction de la velocite
        ISM_EFFECT_ATTACK_PROG_PAGE, //configuration de l'attaque associee a l'effet courant
        ISM_CLICK_CONFIG_PAGE,
        ISM_RECORD_PAGE,
        ISM_EQIND_PAGE,
        ISM_HHPEDAL_PAGE,

        ISM_STATE_NB, //en dernier toujours
      };
    public:
      IhmStateMachine();
      virtual ~IhmStateMachine();


    public:
      void handleSerialData();
      void onSerialTimeout();
      void onHiHatLockTimeout();
      void onTimer(FWK::IoTimerId i_id);
      void handleQueueMessage(const QMessage& i_qm);

    protected:
      virtual void handleData(const ParamValue& i_field);
      virtual void onPageEntry(){}
      virtual void onPageExit(){}
  };
};

#endif /* SRC_UNO_IHMSTATEMACHINE_H_ */

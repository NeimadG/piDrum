/*
 * hmStartupState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_IHMSTARTUPSTATE_H_
#define SRC_UNO_IHMSTARTUPSTATE_H_

#include "UnoBaseState.h"
#include "../Types.h"

namespace ISM
{
  namespace STARTUP
  {
    class ihmStartupState : public UnoBaseState
    {
      public:
        ihmStartupState(StateMachine* i_parentState);
        virtual ~ihmStartupState();

      protected:
        virtual void onPageEntry();
        virtual void onPageExit();
        virtual void handleData(const ParamValue& i_field);
        virtual void onEndCom();
    };
  };
};

#endif /* SRC_UNO_IHMSTARTUPSTATE_H_ */

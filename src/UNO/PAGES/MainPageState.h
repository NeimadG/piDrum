/*
 * MainPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_MAINPAGESTATE_H_
#define SRC_UNO_PAGES_MAINPAGESTATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace MAIN
  {
    class MainPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_KITNAME = CI_NUMBER,
          P_VOLUME,
          P_ENABLE_SYNTH
        };

      public:
        MainPageState(StateMachine* i_parentState);
        virtual ~MainPageState();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit(){}
    };
  };
};

#endif /* SRC_UNO_PAGES_MAINPAGESTATE_H_ */

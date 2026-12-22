/*
 * ProgPageNewItemState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_PROGPAGENEWSTATE_H_
#define SRC_UNO_PAGES_PROGPAGENEWSTATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace PROGNEW
  {
    class ProgPageNewItemState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE = CI_NUMBER,
          P_NEW_ITEM_LABEL,
          P_NEW_ITEM_FRAME,
          P_NEW_SIMPLE_ITEM,
          P_NEW_HIHAT_ITEM,
          P_NEW_GROUP_ITEM,
          P_NEW_PEDAL_ITEM,
        };

      public:
        ProgPageNewItemState(StateMachine* i_parentState);
        virtual ~ProgPageNewItemState();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit(){}
    };
  };
};

#endif /* SRC_UNO_PAGES_PROGPAGENEWSTATE_H_ */

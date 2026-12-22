/*
 * AttackProgPage.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_ATTACKPROGSTATE_H_
#define SRC_UNO_PAGES_ATTACKPROGSTATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace ATTACKPROG
  {
    class AttackProgPage : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE = CI_NUMBER,
          P_LABEL_INIT,

          P_T_LABEL,
          P_GAIN_LABEL_0,
          P_GAIN_LABEL_128,
          P_T_0,
          P_GAIN_0_0,
          P_GAIN_0_128,
          P_T_A,
          P_GAIN_A_0,
          P_GAIN_A_128,
          P_T_B,
          P_GAIN_B_0,
          P_GAIN_B_128,

          P_HELP,
        };

      private:
        float   _factor;
        int32_t _duration;

        AttackTable        _existingAttack;
        AttackTable        _setAttack;
        pugi::xml_document _setNode;

      public:
        AttackProgPage(StateMachine* i_parentState);
        virtual ~AttackProgPage();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit();
        void updateLawDisp();
    };
  };
};

#endif /* SRC_UNO_PAGES_PROGPAGENEWSTATE_H_ */

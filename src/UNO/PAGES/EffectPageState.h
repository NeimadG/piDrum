

#ifndef SRC_UNO_PAGES_EFFECTPAGETATE_H_
#define SRC_UNO_PAGES_EFFECTPAGETATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace EFFECT
  {
    class EffectPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_EFFECTNAME,

          P_BG_DAMPING,
          P_BG_ROOMSIZE,
          P_BG_MIX,
          P_BG_WIDTH,
          P_CHECKBOX,
          P_NEW_EFFECT,

          P_ATTACK_TITLE,
          P_ATTACK_GAIN,
          P_ATTACK_LABEL_2,
          P_ATTACK_DURATION,
          P_ATTACK_MS,
          P_EQ,
        };

      private:
        uint32_t _gain;
        uint32_t _duration;


      public:
        EffectPageState(StateMachine* i_parentState);
        virtual ~EffectPageState();

      protected:
        virtual void handleData(const ParamValue& i_field);
        void refreshAll();

        virtual void onPageEntry();
        virtual void onPageExit();
        virtual void onEndCom();

    };
  };
};

#endif

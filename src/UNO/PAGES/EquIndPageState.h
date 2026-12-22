

#ifndef SRC_UNO_PAGES_EQINDPAGETATE_H_
#define SRC_UNO_PAGES_EQINDPAGETATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace EQUIND
  {
    class EquIndPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_INSTNAME,
          P_EFFECT_NAME,

          P_EQBAND1,
          P_EQBAND2,
          P_EQBAND3,

          P_CHECKBOX_USEEQ,
        };

      private:
        pugi::xml_node       _currentInstrument;
        uint32_t             _currentInstrumentOffset;
        pugi::xml_node       _currentInstrumentEffect;

        uint32_t paramToBG(float i_fValue);
        float bgToParam(uint32_t i_value);

      public:
        EquIndPageState(StateMachine* i_parentState);
        virtual ~EquIndPageState();

      protected:
        void handleData(const ParamValue& i_field);
        virtual void onPageEntry();
        virtual void onPageExit();
        virtual void onEndCom();
        void updateItems();
    };
  };
};

#endif

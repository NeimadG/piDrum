

#ifndef SRC_UNO_PAGES_CLICKPAGESTATE_H_
#define SRC_UNO_PAGES_CLICKPAGESTATE_H_

#include "UnoBaseState.h"

typedef std::vector<Line*> ItemPVector;
typedef std::map<int, Line*> ItemPMap;

namespace ISM
{
  namespace CLICK
  {
    class ClickPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_METRONOME_NAME,
          P_TEMPO,
          P_BARLEN,
          P_SUBDIV,
          P_VOLUME,
          P_ACTIVATE_CHKBX,
        };

      private:
        ItemPMap     _pulseUnitDic;
        stringVector _metronomeNames;

      public:
        ClickPageState(StateMachine* i_parentState);
        virtual ~ClickPageState();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit(){}
        virtual void onEndCom();
    };
  };
};

#endif

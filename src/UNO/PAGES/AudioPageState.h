

#ifndef SRC_UNO_PAGES_AUDIOPAGETATE_H_
#define SRC_UNO_PAGES_AUDIOPAGETATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"

#define HEADSET_BG_COLOR_R 10
#define HEADSET_BG_COLOR_G 10
#define HEADSET_BG_COLOR_B 10
#define HEADSET_BG_COLOR HEADSET_BG_COLOR_R,HEADSET_BG_COLOR_G,HEADSET_BG_COLOR_B
#define HEADSET_BG_SEL_COLOR_R 180
#define HEADSET_BG_SEL_COLOR_G 180
#define HEADSET_BG_SEL_COLOR_B 180

#define LINEOUT_BG_COLOR_R   0
#define LINEOUT_BG_COLOR_G 210
#define LINEOUT_BG_COLOR_B  10
#define LINEOUT_BG_COLOR LINEOUT_BG_COLOR_R,LINEOUT_BG_COLOR_G,LINEOUT_BG_COLOR_B
#define LINEOUT_BG_SEL_COLOR_R 180
#define LINEOUT_BG_SEL_COLOR_G 240
#define LINEOUT_BG_SEL_COLOR_B 180

namespace ISM
{
  namespace AUDIO
  {
    class AudioPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_PAGE_RIGHT,
          P_KITNAME,
          P_EQNAME,
          P_NEWKIT,
          P_COPYKIT,

          P_ROUTE_ENTREE,

          //gains analogique et numerique
          P_ANALOGGAIN,
          P_DIGITALGAIN,

          P_EQBAND1,
          P_EQBAND2,
          P_EQBAND3,
          P_EQBAND4,
          P_EQBAND5,

          P_VOLUME,
          P_INMIX,
          P_VOLUME_LINEOUT,
          P_INMIX_LINEOUT,
          P_CHECKBOX_KIT,
          P_CHECKBOX_AMB,
          P_EFFECT,
          P_TEMPO,
          P_PIPE_CNT
        };

      private:
        ItemIdToXmlAttribute _itemAttribute;
        SEqContext*          _pEqCtx;

      private:
        void refreshXmlBinding();

      public:
        AudioPageState(StateMachine* i_parentState);
        virtual ~AudioPageState();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit(){}
        virtual void onEndCom();

      public:
        virtual void handleMessage(const QMessage& i_qm);
    };
  };
};

#endif

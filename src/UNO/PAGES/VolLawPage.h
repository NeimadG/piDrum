

#ifndef SRC_UNO_PAGES_VOLLAWPAGESTATE_H_
#define SRC_UNO_PAGES_VOLLAWPAGESTATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace VOLLAW
  {
    class VolLawPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_ITEM_NAME,
          P_HIT_INFO
        };


      protected:
        VolumeLaw _volLaw;
        VolumeLaw _initialVolLaw;
        Line      _line;
        Line      _cursor;
        Line      _hitCursor;
        bool      _hitInfoDisplayed;
        size_t    _pointIndex;
        NoteList  _noteList;

      public:
        VolLawPageState(StateMachine* i_parentState);
        virtual ~VolLawPageState();


      protected:
        virtual void handleData(const ParamValue& i_field);
        virtual void handleMessage(const QMessage& i_qm);

        virtual void onPageEntry();
        virtual void onPageExit();

        uint8_t vol2FrameCoordX(uint8_t i_x);
        uint8_t vol2FrameCoordY(float i_x);

    };
  };
};

#endif

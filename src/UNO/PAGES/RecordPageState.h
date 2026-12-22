

#ifndef SRC_UNO_PAGES_RECORDPAGESTATE_H_
#define SRC_UNO_PAGES_RECORDPAGESTATE_H_

#include "UnoBaseState.h"
#include "../../sndDefs.h"

#define RECORD_PAGE_FRAME_X 1
#define RECORD_PAGE_FRAME_Y 80
#define RECORD_PAGE_FRAME_WIDTH 158
#define RECORD_PAGE_FRAME_HEIGHT 47
#define HORIZONTAL_RESOLUTION (RECORD_PAGE_FRAME_WIDTH - 2)


#define REC_HIGHEST ((RECORD_PAGE_FRAME_HEIGHT/2) - 1)
#define REC_LOWEST  (-((RECORD_PAGE_FRAME_HEIGHT/2)))

#define WF_POINT_Y(x) (RECORD_PAGE_FRAME_Y + (RECORD_PAGE_FRAME_HEIGHT/2) - (x))

struct SWfDrawElem
{
    int32_t high;
    int32_t low;

    SWfDrawElem():
      high(0),
      low(0)
    {}
};

struct SWfElemInfo
{
    float low;
    float high;

    SWfElemInfo():
      low(0.0f),
      high(0.0f)
    {}
};

typedef std::vector<SWfElemInfo> ElemInfoVector;
typedef std::vector<SWfDrawElem> DrawElemInfoVector;

struct DWfViewInfo
{
    //premiere trame visible
    uint32_t firstFrameIndex;
    //nombre de trames a visualiser
    uint32_t nFramesInView;


    //debut/fin de la boucle de lecture
    uint32_t startFrame;
    uint32_t endFrame;

    //position du curseur de lecture
    uint32_t playPosition;

    ElemInfoVector waveform;

    DWfViewInfo():
      firstFrameIndex(0),
      nFramesInView(0),
      startFrame(0),
      endFrame(0),
      playPosition(0)
    {
      waveform.assign(HORIZONTAL_RESOLUTION, SWfElemInfo());
    }

    void reset();
    void update();
};

uint32_t nFramesClose(uint32_t i_n, bool i_rndUp = false);

namespace ISM
{
  namespace RECORD
  {
    class RecordPageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_START_STOP,
          P_PLAY_PAUSE,
          P_PAGE_LEFT,
          P_VOLUME,
          P_START_DATE_MINUTES,
          P_START_DATE_SECONDS,
          P_START_DATE_DECISECONDS,
          P_START_DATE_MILISECONDS,
          P_STOP_DATE_MINUTES,
          P_STOP_DATE_SECONDS,
          P_STOP_DATE_DECISECONDS,
          P_STOP_DATE_MILISECONDS,

          P_WAVEFORM_FRAME,
        };

      private:
        int                _volume;
        DWfViewInfo        _viewInfo;
        DrawElemInfoVector _drawWfInfo;
        VectorInt          _focusedItem;
        std::map<int32_t, VectorInt > _timerValues;
        int32_t            _itemSelector;

      public:
        RecordPageState(StateMachine* i_parentState);
        virtual ~RecordPageState();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit();
        virtual void onEndCom();
        virtual void handleMessage(const QMessage& i_qm);

      private:
        void RefreshCtrl();
        void updateWaveformView();
        void clearWaveform();
        void redraw();
        void resetSelectionList();
        void setSelectorColor(bool i_clear = false);
        void framesToMSMS(uint32_t i_nFrames, VectorInt& o_msms);
        void drawTimer(int32_t i_baseId);
        void clearMarkerLine(uint32_t i_pos, bool i_fullClear = false);
        void clearMarkers(bool i_fullClear = false);
        void drawMarker(uint32_t i_pos);
        void drawMarkers();
        void validateMarker();
    };
  };
};

#endif

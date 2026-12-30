/*
 * RecordPageState.cpp
 *
 *  Created on: 16 d�c. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "RecordPageState.h"
#include "../../Context.h"
#include "../../utils.h"
#include <iomanip>
#include <algorithm>
#include <sstream>

#define REC_TIMER_SELECTION_INC 69
#define REC_SEL_TIMER_COLOR 255, 128, 64


#define REC_CLEAR_COLOR_ON_MARKER  255, 128, 64
#define REC_STROKE_COLOR_ON_MARKER 0, 255, 100

#define REC_CLEAR_COLOR  0, 0, 0
#define REC_STROKE_COLOR 0, 0, 255


//il faut un multipe de HORIZONTAL_RESOLUTION trame par pixel (~3.53ms)
uint32_t nFramesClose(uint32_t i_n, bool i_rndUp)
{
  uint32_t result;
  if(i_n < HORIZONTAL_RESOLUTION)
  {
    result = HORIZONTAL_RESOLUTION;
  }
  else
  {
    if(i_n % HORIZONTAL_RESOLUTION == 0)
    {
      result = i_n;
    }
    else
    {
      if(i_rndUp)
      {
        if(i_n % HORIZONTAL_RESOLUTION == 0)
        {
          result = i_n;
        }
        else
        {
          result = (1 + (i_n / HORIZONTAL_RESOLUTION)) * HORIZONTAL_RESOLUTION;
        }
      }
      else
      {
        result = (i_n / HORIZONTAL_RESOLUTION) * HORIZONTAL_RESOLUTION;
      }
    }
  }

  return result;
}

void DWfViewInfo::reset()
{
  firstFrameIndex = 0;
  nFramesInView   = 0;
  startFrame      = 0;
  endFrame        = 0;
  playPosition    = 0;

  waveform.clear();
  waveform.assign(HORIZONTAL_RESOLUTION, SWfElemInfo());
}


void DWfViewInfo::update()
{
  RecChunks& audioData = Context::getInstance()._recordChunks;

  //si dessin vide, dessiner 3 secondez (3*44100 trames) depuis le debut
  if(nFramesInView == 0)
  {
    nFramesInView = nFramesClose(3*RATE);
    firstFrameIndex = 0;
  }

  uint32_t frameResolution = std::max(1U, nFramesInView / HORIZONTAL_RESOLUTION);
  VectorFloat tempFrames;
  tempFrames.assign(frameResolution * CHANNELS, 0.0f);

  //recalculer les infos pour le dessin (min/max par pixel)
  for(uint32_t i = 0 ; i < HORIZONTAL_RESOLUTION ; i++)
  {
    audioData.getFrames(&tempFrames[0], frameResolution, firstFrameIndex + i * frameResolution);

    //calculer min/max
    waveform[i].high = tempFrames[0];
    waveform[i].low  = tempFrames[0];
    for(uint32_t j = 1 ; j < frameResolution * CHANNELS ; j++)
    {
      waveform[i].high = std::max(waveform[i].high, tempFrames[j]);
      waveform[i].low  = std::min(waveform[i].low,  tempFrames[j]);
    }
    waveform[i].high = std::min( 1.0f, waveform[i].high);
    waveform[i].low  = std::max(-1.0f, waveform[i].low);
  }
}

namespace ISM
{
  namespace RECORD
  {
    RecordPageState::RecordPageState(StateMachine* i_parentState):
          UnoBaseState("RecordPageState", i_parentState),
          _volume(100),
          _itemSelector(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,          new Text( 15,   2,  60, 16, false,  "enregistrer", 2, 0, 0, 0));
      addItem(P_START_STOP,     new Text( 10,  25,  15, 14,  true,   "o", 2, 0, 0, 0));
      addItem(P_PLAY_PAUSE,     new Text( 30,  25,  15, 14,  true,   ">", 2, 0, 0, 0));
      addItem(P_VOLUME,         new Text( 50,  25,  35, 14,  true, "100", 2, 0, 0, 0));
      addItem(P_PAGE_LEFT,      new Text(  2,   4,   7, 13,  true,    "", 1, 0, 0, 0));


      addItem(P_START_DATE_MINUTES,     new Text(  2,  45,  22 + REC_TIMER_SELECTION_INC, 14,  true,  "00", 2, 0, 0, 0));
      addItem(P_START_DATE_SECONDS,     new Text( 30,  45,  22, 14,  true,  "00", 2, 0, 0, 0));
      addItem(P_START_DATE_DECISECONDS, new Text( 58,  45,  10, 14,  true,  "0", 2, 0, 0, 0));
      addItem(P_START_DATE_MILISECONDS, new Text( 70,  45,  22, 14,  true,  "00", 2, 0, 0, 0));
      _specItems.push_back( new Text(22, 45, 0, 0, false, ":", 2, 100, 100, 100));
      _specItems.push_back( new Text(52, 51, 0, 0, false, ".", 1, 100, 100, 100));

#define STOP_DELTA 17
      addItem(P_STOP_DATE_MINUTES,     new Text(  2,  45 + STOP_DELTA,  22 + REC_TIMER_SELECTION_INC, 14,  true,  "00", 2, 0, 0, 0));
      addItem(P_STOP_DATE_SECONDS,     new Text( 30,  45 + STOP_DELTA,  22, 14,  true,  "00", 2, 0, 0, 0));
      addItem(P_STOP_DATE_DECISECONDS, new Text( 58,  45 + STOP_DELTA,  10, 14,  true,  "0", 2, 0, 0, 0));
      addItem(P_STOP_DATE_MILISECONDS, new Text( 70,  45 + STOP_DELTA,  22, 14,  true,  "00", 2, 0, 0, 0));
      _specItems.push_back( new Text(22, 45 + STOP_DELTA, 0, 0, false, ":", 2, 100, 100, 100));
      _specItems.push_back( new Text(52, 51 + STOP_DELTA, 0, 0, false, ".", 1, 100, 100, 100));

      addItem(P_WAVEFORM_FRAME, new Text(RECORD_PAGE_FRAME_X + 1, RECORD_PAGE_FRAME_Y + 1, RECORD_PAGE_FRAME_WIDTH - 2, RECORD_PAGE_FRAME_HEIGHT - 2,  true,  "", 1, 0, 0, 0));


      _timerValues[P_START_DATE_MINUTES].assign(4, 0);
      _timerValues[P_STOP_DATE_MINUTES ].assign(4, 0);


      //creation de la liste de selection
      resetSelectionList();

      //preparer le buffer
      _drawWfInfo.assign(HORIZONTAL_RESOLUTION, SWfDrawElem());

      _selectedItemID = P_START_STOP;
    }

    RecordPageState::~RecordPageState()
    {
    }


    void RecordPageState::resetSelectionList()
    {
      _selectionList.clear();
      _selectionList.push_back(P_PAGE_LEFT);
      _selectionList.push_back(P_START_STOP);
      _selectionList.push_back(P_PLAY_PAUSE);
      _selectionList.push_back(P_VOLUME);

      _selectionList.push_back(P_START_DATE_MINUTES);

      _selectionList.push_back(P_STOP_DATE_MINUTES);

      _selectionList.push_back(P_WAVEFORM_FRAME);
    }


    void RecordPageState::setSelectorColor(bool i_clear)
    {
      for(int i = 0 ; i < 4 ; i++) //minutes, secondes, decisecondes et milisecondes
      {
        Text& t = *((Text*)_allItemsMap[_itemSelector + i]);

        if(i_clear)
        {
          t.setColor(0, 0, 0);
        }
        else
        {
          t.setColor(REC_SEL_TIMER_COLOR);
        }

        drawText(t, false);
      }
    }


    void RecordPageState::drawMarkers()
    {
      uint32_t posTab[2];
      posTab[0] = _viewInfo.startFrame;
      posTab[1] = _viewInfo.endFrame;

      for(int i = 0 ; i < 2 ; i++)
      {
        //le marqueur est-it dans la vue courante
        if(posTab[i] >= _viewInfo.firstFrameIndex && posTab[i] < (_viewInfo.firstFrameIndex + _viewInfo.nFramesInView))
        {
          drawMarker((HORIZONTAL_RESOLUTION * (posTab[i] - _viewInfo.firstFrameIndex)) / _viewInfo.nFramesInView);
        }
      }
    }

    void RecordPageState::drawMarker(uint32_t i_pos)
    {
      setStrokeColor(REC_CLEAR_COLOR_ON_MARKER);
      if(_drawWfInfo[i_pos].high != REC_HIGHEST)
      {
        drawLine(i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i_pos].high), i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(REC_HIGHEST));
      }
      if(REC_LOWEST != _drawWfInfo[i_pos].low)
      {
        drawLine(i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(REC_LOWEST), i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i_pos].low));
      }

      setStrokeColor(REC_STROKE_COLOR_ON_MARKER);
      drawLine(i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i_pos].low), i_pos + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i_pos].high));
    }


    void RecordPageState::clearMarkers(bool i_fullClear)
    {
      uint32_t posTab[2];
      posTab[0] = _viewInfo.startFrame;
      posTab[1] = _viewInfo.endFrame;

      for(int i = 0 ; i < 2 ; i++)
      {
        //le marqueur est-it dans la vue courante
        if(posTab[i] >= _viewInfo.firstFrameIndex && posTab[i] < (_viewInfo.firstFrameIndex + _viewInfo.nFramesInView))
        {
          clearMarkerLine((HORIZONTAL_RESOLUTION * (posTab[i] - _viewInfo.firstFrameIndex)) / _viewInfo.nFramesInView, i_fullClear);
        }
      }
    }

    void RecordPageState::clearMarkerLine(uint32_t i_pos, bool i_fullClear)
    {
      uint32_t index = i_pos;
      if(index < HORIZONTAL_RESOLUTION)
      {
        clearStrokeColor();
        if(REC_LOWEST != _drawWfInfo[index].low)
        {
          drawLine(index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(REC_LOWEST), index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[index].low));
        }

        if(REC_HIGHEST != _drawWfInfo[index].high)
        {
          drawLine(index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[index].high), index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(REC_HIGHEST));
        }

        if(i_fullClear == false)
        {
          setStrokeColor(REC_STROKE_COLOR);
          drawLine(index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[index].low), index + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[index].high));
        }
      }
    }

    void RecordPageState::validateMarker()
    {
      if(_itemSelector == P_START_DATE_MINUTES)
      {
        if(_viewInfo.startFrame > _viewInfo.endFrame)
        {
          if(_viewInfo.startFrame >= Context::getInstance()._recordChunks.getTotalFrames())
          {
            if (Context::getInstance()._recordChunks.getTotalFrames() != 0)
            {
              _viewInfo.startFrame = Context::getInstance()._recordChunks.getTotalFrames() - 1;
            }
            else
            {
              _viewInfo.startFrame = 0;
            }
          }
          _viewInfo.endFrame   = _viewInfo.startFrame;
        }
      }
      else
      {
        if(_viewInfo.endFrame < _viewInfo.startFrame)
        {
          _viewInfo.startFrame   = _viewInfo.endFrame;
        }
      }

      //transmettre l'info a l'enregistreur
      QMessage msg;
      msg.id    = MID_RECORD_SET_RANGE;
      msg.u.ui  = _viewInfo.startFrame;
      msg.u2.ui = _viewInfo.endFrame;
      qsend(Context::getInstance()._recQueueFd, msg);

    }

    void RecordPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(_focusedItem.size() != 0 && _focusedItem[0] == P_WAVEFORM_FRAME)
        {
          resetSelectionList();

          if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
          {
            _focusedItem.clear();
            selectItem(P_WAVEFORM_FRAME);

            setSelectorColor(true);
          }
          else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
          {
            setSelectorColor(true);

            switch(_itemSelector)
            {
              case P_START_DATE_MINUTES:
                _itemSelector = P_STOP_DATE_MINUTES;
                break;
              case P_STOP_DATE_MINUTES:
                _itemSelector = P_START_DATE_MINUTES;
                break;
            }
            setSelectorColor();
          }
          else if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
          {
            uint32_t newNFrames    = 0;
            uint32_t newFirstFrame = 0;

            //zoom dans la waveform

            uint32_t currentMarkerPos = _itemSelector == P_START_DATE_MINUTES ? _viewInfo.startFrame : _viewInfo.endFrame;

            if(i_field.index == BTN_PLUS)
            {
              newNFrames = std::max(uint32_t(HORIZONTAL_RESOLUTION), nFramesClose(_viewInfo.nFramesInView / 2));
            }
            else
            {
              newNFrames = std::min(Context::getInstance()._recordChunks.getTotalFrames(), _viewInfo.nFramesInView * 2);
            }

            uint32_t halfNFrames = newNFrames / 2;
            if(currentMarkerPos < halfNFrames)
            {
              newFirstFrame = 0;
            }
            else if(currentMarkerPos + (newNFrames - halfNFrames) >= Context::getInstance()._recordChunks.getTotalFrames())
            {
              if (Context::getInstance()._recordChunks.getTotalFrames() > newNFrames)
              {
                newFirstFrame = Context::getInstance()._recordChunks.getTotalFrames() - newNFrames;
              }
            }
            else
            {
              if (currentMarkerPos > halfNFrames)
              {
                newFirstFrame = currentMarkerPos - halfNFrames;
              }
            }

            //s'il y a des choses a mettre a jour
            if(newNFrames != _viewInfo.nFramesInView || newFirstFrame != _viewInfo.firstFrameIndex)
            {
              clearMarkers();

              _viewInfo.nFramesInView   = newNFrames;
              _viewInfo.firstFrameIndex = newFirstFrame;

              updateWaveformView();
            }
          }
          else if((i_field.index == BTN_LEFT || i_field.index == BTN_RIGHT) && (i_field.u8 == BTN_PRESSED || i_field.u8 == BTN_LOW_REPEAT || i_field.u8 == BTN_MID_REPEAT || i_field.u8 == BTN_LONG_REPEAT))
          {
            //deplacer le marqueur selectionne

            uint32_t& markerPos = _itemSelector == P_START_DATE_MINUTES ? _viewInfo.startFrame : _viewInfo.endFrame;
            uint32_t& markerPosOther = _itemSelector == P_STOP_DATE_MINUTES ? _viewInfo.startFrame : _viewInfo.endFrame;
            uint32_t  markerOtherPrev = markerPosOther;
            int32_t   itemSelectorOther = _itemSelector == P_STOP_DATE_MINUTES ? P_START_DATE_MINUTES : P_STOP_DATE_MINUTES;

            uint32_t alignPos   = (HORIZONTAL_RESOLUTION * (markerPos - _viewInfo.firstFrameIndex)) / _viewInfo.nFramesInView;

            //effacer les marqueurs
            clearMarkers();

            uint32_t modifier = 1;
            switch(i_field.u8)
            {
              case BTN_PRESSED:
                modifier = 1;
                break;
              case BTN_LOW_REPEAT:
                modifier = 2;
                break;
              case BTN_MID_REPEAT:
                modifier = 5;
                break;
              case BTN_LONG_REPEAT:
                modifier = 10;
                break;
            }

            if(i_field.index == BTN_LEFT)
            {
              if(modifier > alignPos)
              {
                uint32_t shift = ((modifier - alignPos) * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION;

                if(shift >= _viewInfo.firstFrameIndex)
                {
                  _viewInfo.firstFrameIndex = 0;
                  markerPos                 = 0;
                }
                else
                {
                  _viewInfo.firstFrameIndex -= shift;
                  markerPos                  = _viewInfo.firstFrameIndex;
                }

                validateMarker();
                updateWaveformView();
              }
              else
              {
                alignPos -= modifier;
                markerPos = ((alignPos * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION) +  _viewInfo.firstFrameIndex;

                validateMarker();
                drawMarkers();
              }
            }
            else
            {
              alignPos += modifier;

              if(alignPos >= HORIZONTAL_RESOLUTION)
              {
                uint32_t alignShift = 1 + alignPos - HORIZONTAL_RESOLUTION;
                uint32_t shift      = (alignShift * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION;

                alignPos -= alignShift;

                _viewInfo.firstFrameIndex += shift;

                if(_viewInfo.firstFrameIndex + _viewInfo.nFramesInView > Context::getInstance()._recordChunks.getTotalFrames())
                {
                  _viewInfo.firstFrameIndex = Context::getInstance()._recordChunks.getTotalFrames() - _viewInfo.nFramesInView;
                  markerPos = Context::getInstance()._recordChunks.getTotalFrames() - 1;
                }
                else
                {
                  markerPos = ((alignPos * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION) +  _viewInfo.firstFrameIndex;
                }

                validateMarker();
                updateWaveformView();
              }
              else
              {
                markerPos = ((alignPos * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION) +  _viewInfo.firstFrameIndex;
                validateMarker();
                drawMarkers();
              }
            }

            framesToMSMS(markerPos, _timerValues[_itemSelector]);
            drawTimer(_itemSelector);

            // si l'autre date a changé, mettre à jour
            if (markerOtherPrev != markerPosOther)
            {
              framesToMSMS(markerPosOther, _timerValues[itemSelectorOther]);
              drawTimer(itemSelectorOther);
            }
          }

          launchComm();
        }
        else if(manageSelection(i_field) == false)
        {
          if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
          {
            //si on est dans un element sous-selectionne
            if(_focusedItem.size() == 1)
            {
              clearSelection();
              switch(_focusedItem[0])
              {
                case P_START_DATE_MINUTES:
                case P_STOP_DATE_MINUTES:
                  {
                    ItemBase& t = *(_allItemsMap[_focusedItem[0]]);
                    t.setSelectionArea(t.getSelX(), t.getSelY(), t.getSelWidth() + REC_TIMER_SELECTION_INC, t.getSelHeight());

                    resetSelectionList();

                    selectItem(_focusedItem[0]);
                  }
                  break;

                case P_WAVEFORM_FRAME:
                  //ne selectionner que s'il y a une capture disponible
                  if(Context::getInstance()._recordChunks.getTotalFrames() != 0)
                  {

                  }
                  break;
              }

              _focusedItem.clear();
            }
            else
            {
              //changer de page
              setParentState(IhmStateMachine::ISM_AUDIO);
            }
          }
          else
          {
            switch(_selectedItemID)
            {
              case P_PAGE_LEFT:
                if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                {
                  setParentState(IhmStateMachine::ISM_AUDIO);
                }
                break;

              case P_START_STOP:
                if((i_field.index == BTN_ENTER) && i_field.u8 == BTN_PRESSED)
                {
                  QMessage msg;
                  msg.id = MID_NONE;
                  if(Context::getInstance()._recordState == Context::E_STATE_RECORDING)
                  {
                    Context::getInstance()._recordState = Context::E_STATE_STOP;

                    msg.id = MID_RECORD_STOP;
                  }
                  else if(Context::getInstance()._recordState == Context::E_STATE_STOP)
                  {
                    Context::getInstance()._recordState = Context::E_STATE_RECORDING;

                    msg.id = MID_RECORD_START;

                    Context::getInstance()._recordChunks.clear();
                    _viewInfo.reset();
                    updateWaveformView();
                  }

                  if(msg.id != MID_NONE)
                  {
                    qsend(Context::getInstance()._recQueueFd, msg);
                  }

                  RefreshCtrl();
                  launchComm();
                }
                break;

              case P_VOLUME:
                if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
                {
                  QMessage msg;

                  int maxValue = 999;
                  int minValue = 0;
                  int32_t* pIntValue = &_volume;
                  switch(_selectedItemID)
                  {
                    case P_VOLUME:
                      msg.id = MID_RECORD_SET_VOLUME;
                      break;
                  }

                  int modifier = 0;
                  if(i_field.u8 == BTN_PUSH)
                  {
                    modifier = 1;
                  }
                  else if(i_field.u8 == BTN_MID_REPEAT)
                  {
                    modifier = 5;
                  }
                  else if(i_field.u8 == BTN_LONG_REPEAT)
                  {
                    modifier = 20;
                  }

                  if(i_field.index == BTN_MINUS)
                  {
                    modifier *= -1;
                  }


                  *pIntValue += modifier;
                  if(*pIntValue > maxValue)
                  {
                    *pIntValue = maxValue;
                  }
                  else if(*pIntValue < minValue)
                  {
                    *pIntValue = minValue;
                  }

                  std::ostringstream ostr;

                  pugi::xml_attribute xmlattr;
                  switch(_selectedItemID)
                  {
                    case P_VOLUME:
                      ostr.width(3);
                      msg.u.f = (float)_volume / 100.0f;

                      Context::getInstance()._recordNode.attribute("vol").set_value(_volume * 0.01f);
                      break;
                  }
                  ostr << *pIntValue;
                  updateText(_selectedItemID, ostr.str());

                  qsend(Context::getInstance()._recQueueFd, msg);

                  launchComm();
                }
                break;

              case P_PLAY_PAUSE:
                QMessage msg;
                msg.id = MID_NONE;
                if((i_field.index == BTN_ENTER) && i_field.u8 == BTN_PRESSED)
                {
                  if(Context::getInstance()._recordState == Context::E_STATE_PLAYING)
                  {
                    Context::getInstance()._recordState = Context::E_STATE_STOP;
                    msg.id = MID_RECORD_STOP;
                  }
                  else if(Context::getInstance()._recordState == Context::E_STATE_STOP)
                  {
                    Context::getInstance()._recordState = Context::E_STATE_PLAYING;
                    msg.id = MID_RECORD_START_READING;
                  }

                  if(msg.id != MID_NONE)
                  {
                    qsend(Context::getInstance()._recQueueFd, msg);
                  }

                  RefreshCtrl();
                  launchComm();
                }
                break;


              case P_START_DATE_MINUTES:
              case P_STOP_DATE_MINUTES:
              case P_WAVEFORM_FRAME:
                if((i_field.index == BTN_ENTER) && i_field.u8 == BTN_PRESSED)
                {
                  switch(_selectedItemID)
                  {
                    case P_START_DATE_MINUTES:
                    case P_STOP_DATE_MINUTES:
                      {
                        if (_focusedItem.size() == 0)
                        {
                          _focusedItem.push_back(_selectedItemID);
                          ItemBase& t = *(_allItemsMap[_selectedItemID]);
                          clearSelection();
                          t.setSelectionArea(t.getSelX(), t.getSelY(), t.getSelWidth() - REC_TIMER_SELECTION_INC, t.getSelHeight());
                          _selectionList.clear();

                          _selectionList.push_back(_selectedItemID);
                          _selectionList.push_back(_selectedItemID + 1); //secondes
                          _selectionList.push_back(_selectedItemID + 2); //decisecondes
                          _selectionList.push_back(_selectedItemID + 3); //milisecondes

                          selectItem(_selectedItemID);
                        }
                      }
                      break;

                    case P_WAVEFORM_FRAME:
                      //ne selectionner que s'il y a une capture disponible
                      if(Context::getInstance()._recordChunks.getTotalFrames() != 0)
                      {
                        _focusedItem.push_back(_selectedItemID);
                        _selectionList.clear();
                        _itemSelector = P_START_DATE_MINUTES;

                        setSelectorColor();

                        launchComm();
                      }
                      break;
                  }
                }
                break;
            }
          }
        }
      }
    }

    void RecordPageState::RefreshCtrl()
    {
      switch(Context::getInstance()._recordState)
      {
        case Context::E_STATE_STOP:
          setTextColor(P_PLAY_PAUSE, 0, 0, 0);
          updateText(P_PLAY_PAUSE, ">");
          setTextColor(P_START_STOP, 255, 0, 0);
          updateText(P_START_STOP, "o");
          break;

        case Context::E_STATE_PLAYING:
          updateText(P_PLAY_PAUSE, "\"");
          setTextColor(P_START_STOP, 120, 120, 120);
          updateText(P_START_STOP, "o");
          break;

        case Context::E_STATE_RECORDING:
          setTextColor(P_PLAY_PAUSE, 120, 120, 120);
          updateText(P_PLAY_PAUSE, ">");
          setTextColor(P_START_STOP, 0, 0, 0);
          updateText(P_START_STOP, "x");
          break;
      }
    }

    void RecordPageState::onPageEntry()
    {
      RefreshCtrl();

      switch(Context::getInstance()._recordState)
      {
        case Context::E_STATE_PLAYING:
          selectItem(P_PLAY_PAUSE);
          break;

        case Context::E_STATE_STOP:
        case Context::E_STATE_RECORDING:
          selectItem(P_START_STOP);
          break;
      }

      //positionner le volume

      QMessage msg;
      msg.id  = MID_RECORD_SET_VOLUME;
      msg.u.f = Context::getInstance()._recordNode.attribute("vol").as_float();
      qsend(Context::getInstance()._recQueueFd, msg);

      _volume = Context::getInstance()._recordNode.attribute("vol").as_float() * 100.0f;

      std::ostringstream ostr;
      ostr.width(3);
      ostr << _volume;
      updateText(P_VOLUME, ostr.str());

      //dessin du cadre
      setNoFill();
      setStrokeColor(0, 0, 0);
      drawRect(RECORD_PAGE_FRAME_X, RECORD_PAGE_FRAME_Y, RECORD_PAGE_FRAME_WIDTH, RECORD_PAGE_FRAME_HEIGHT);

      //reset des infos de dessin
      _drawWfInfo.clear();
      _drawWfInfo.assign(HORIZONTAL_RESOLUTION, SWfDrawElem());

      updateWaveformView();

      launchComm();
    }

    void RecordPageState::onPageExit()
    {
      clearWaveform();
      clearMarkers(true);
      setNoFill();
      clearStrokeColor();
      drawRect(RECORD_PAGE_FRAME_X, RECORD_PAGE_FRAME_Y, RECORD_PAGE_FRAME_WIDTH, RECORD_PAGE_FRAME_HEIGHT);
      clearAllItems();
    }

    void RecordPageState::handleMessage(const QMessage& i_qm)
    {
      switch(i_qm.id)
      {
//        case MID_RECORD_STOPPED:
//          _viewInfo.setLastEndFrame(Context::getInstance()._recordChunks._totalFrames);
//          updateWaveformView();
//          break;

        case MID_RECORD_STOP:
          //une fois l'enregistrement termnine, normaliser pour un meilleur affichage
          Context::getInstance()._recordChunks.normalize();

          //zoom 1:1
          _viewInfo.firstFrameIndex = 0;
          _viewInfo.nFramesInView   = nFramesClose(Context::getInstance()._recordChunks.getTotalFrames(), true);

          //mettre a jour les timers et marqueurs
          _viewInfo.startFrame      = 0;
          _viewInfo.endFrame        = _viewInfo.nFramesInView - 1;

          _timerValues[P_START_DATE_MINUTES].assign(4, 0);
          framesToMSMS(_viewInfo.endFrame, _timerValues[P_STOP_DATE_MINUTES ]);
          drawTimer(P_START_DATE_MINUTES);
          drawTimer(P_STOP_DATE_MINUTES);

          updateWaveformView();
          break;

        case MID_RECORD_DATA_CHUNK:
          updateWaveformView();
          break;
      }
    }


    void RecordPageState::onEndCom()
    {
    }

    void RecordPageState::clearWaveform()
    {
      clearStrokeColor();
      for(int i = 0 ; i < HORIZONTAL_RESOLUTION ; i++)
      {
        if(_drawWfInfo[i].low != _drawWfInfo[i].high)
        {
          drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].low), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].high));
        }
      }
      launchComm();
    }

    void RecordPageState::redraw()
    {
      bool onMarker;
      uint32_t markerPos[2];
      uint32_t nMarkers = 0;

      for(int i = 0 ; i < HORIZONTAL_RESOLUTION ; i++)
      {
        onMarker = false;
        int min = _viewInfo.waveform[i].low  * ((RECORD_PAGE_FRAME_HEIGHT/2) - 2); //-2 pour prendre de la marge par rapport au bord du cadre
        int max = _viewInfo.waveform[i].high * ((RECORD_PAGE_FRAME_HEIGHT/2) - 2);

        //il faut au moins que le trait fasse 1 pixel de haut
        if(min == max)
        {
          max++;
        }

        uint32_t firstFrame = ((i       * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION) + _viewInfo.firstFrameIndex;
        uint32_t endFrame   = (((i + 1) * _viewInfo.nFramesInView) / HORIZONTAL_RESOLUTION) + _viewInfo.firstFrameIndex;

        //trait courant sur un marqueur ?
        onMarker |= ((_viewInfo.startFrame >= firstFrame) && (_viewInfo.startFrame < endFrame) );
        onMarker |= ((_viewInfo.endFrame   >= firstFrame) && (_viewInfo.endFrame   < endFrame) );

        if(!onMarker)
        {
          //s'il faut faire quelque chose
          if(min != _drawWfInfo[i].low || max != _drawWfInfo[i].high)
          {
            // l'ancien trait et le nouveau sont disjoints, effacer l'ancien trait et dessiner le nouveau
            if(min > _drawWfInfo[i].high || max < _drawWfInfo[i].low)
            {
              clearStrokeColor();
              drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].low), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].high));

              //dessiner le nouveau trait
              onMarker ? setStrokeColor(REC_STROKE_COLOR_ON_MARKER) : setStrokeColor(REC_STROKE_COLOR);
              drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(min), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(max));

              _drawWfInfo[i].high = max;
              _drawWfInfo[i].low  = min;
            }
            else
            {
              //s'il faut effacer le haut du trait
              if(max < _drawWfInfo[i].high)
              {
                clearStrokeColor();
                drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(max), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].high));
              }
              else if(max > _drawWfInfo[i].high)
              {
                //il faut ajouter des pixels en haut du trait
                onMarker ? setStrokeColor(REC_STROKE_COLOR_ON_MARKER) : setStrokeColor(REC_STROKE_COLOR);
                drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].high), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(max));
              }

              //s'il faut effacer le bas du trait
              if(_drawWfInfo[i].low < min)
              {
                clearStrokeColor();
                drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].low), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(min));
              }
              else if(min < _drawWfInfo[i].low)
              {
                //il faut ajouter des pixels en bas du trait
                onMarker ? setStrokeColor(REC_STROKE_COLOR_ON_MARKER) : setStrokeColor(REC_STROKE_COLOR);
                drawLine(i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(min), i + 1 + RECORD_PAGE_FRAME_X, WF_POINT_Y(_drawWfInfo[i].low));
              }
              _drawWfInfo[i].high = max;
              _drawWfInfo[i].low  = min;
            }
          }
        }
        else
        {
          if(nMarkers < 2)
          {
            markerPos[nMarkers] = i;
            nMarkers++;
          }

          _drawWfInfo[i].high = max;
          _drawWfInfo[i].low  = min;
        }
      }


      for(uint32_t i = 0 ; i < nMarkers ; i++)
      {
        drawMarker(markerPos[i]);
      }

      launchComm();
    }

    void RecordPageState::updateWaveformView()
    {
      //mettre a jour les infos
      _viewInfo.update();

      //mettre a jour le dessin
      redraw();
    }

    void RecordPageState::framesToMSMS(uint32_t i_nFrames, VectorInt& o_msms)
    {
      int64_t us = (i_nFrames * 1000000LL) / RATE;
      o_msms[0] = us / (60LL * 1000000LL); //minutes
      o_msms[1] = (us % (60LL * 1000000LL)) / 1000000; //secondes
      o_msms[2] = (us % (1000000LL)) / 100000; //dsecondes
      o_msms[3] = (us % ( 100000LL)) / 1000; //ms
    }

    void RecordPageState::drawTimer(int32_t i_baseId)
    {
      if(i_baseId == P_START_DATE_MINUTES || i_baseId == P_STOP_DATE_MINUTES)
      {
        //minutes
        {
          std::ostringstream ostr;
          ostr << std::setw(2) << std::setfill('0') << _timerValues[i_baseId][0];
          updateText(i_baseId, ostr.str().c_str());
        }
        //secondes
        {
          std::ostringstream ostr;
          ostr << std::setw(2) << std::setfill('0') << _timerValues[i_baseId][1];
          updateText(i_baseId + 1, ostr.str().c_str());
        }
        //dsecondes
        {
          std::ostringstream ostr;
          ostr << _timerValues[i_baseId][2];
          updateText(i_baseId + 2, ostr.str().c_str());
        }
        //ms
        {
          std::ostringstream ostr;
          ostr << std::setw(2) << std::setfill('0') << _timerValues[i_baseId][3];
          updateText(i_baseId + 3, ostr.str().c_str());
        }
      }
    }
  };

} /* namespace ISM */

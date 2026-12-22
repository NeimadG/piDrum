/*
 * VolLawPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "VolLawPage.h"
#include "../../Context.h"
#include <algorithm>


#define BASE_FRAME_X 5
#define BASE_FRAME_Y 43
#define FRAME_WIDTH 150
#define FRAME_HEIGHT 80
#define FRAME_INNER_HEIGHT (FRAME_HEIGHT - 2)
#define FRAME_INNER_WIDTH  (FRAME_WIDTH - 2)

#define VELOCITY_TO_X(x) (x * float(FRAME_INNER_WIDTH)/128)
#define VOLUME_TO_Y(y) (y * float(FRAME_INNER_HEIGHT))
namespace ISM
{
  namespace VOLLAW
  {
    VolLawPageState::VolLawPageState(StateMachine* i_parentState):
          UnoBaseState("VolLawPageState", i_parentState),
          _hitInfoDisplayed(false),
          _pointIndex(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,      new Text(22,  1,  60, 16, false, "Loi Volume", 1, 0, 0, 0));
      addItem(P_HIT_INFO,   new Text(15, 11,  60, 16, false,           "", 1, 0, 0, 0));

      addItem(P_ITEM_NAME,  new Text( 5, 25, 130, 16, false,        ".", 2, 0, 0, 0));
      //creation de la liste de selection
      _selectionList.clear();

      _line.setBlue(180);

      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);

      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
    }

    VolLawPageState::~VolLawPageState()
    {
    }

    void VolLawPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
        {
          float modifier = 0.0f;
          if(i_field.u8 == BTN_PUSH)
          {
            modifier = 0.01f;
          }
          else if(i_field.u8 == BTN_LONG_REPEAT)
          {
            modifier = 0.05f;
          }

          if(i_field.index == BTN_MINUS)
          {
            modifier *= -1.0f;
          }

          if(modifier != 0.0f)
          {
            VolumeLaw::VolumeLawMap::iterator it = _volLaw.law.begin();
            std::advance(it, _pointIndex);
            it->second = std::max(0.0f, std::min(it->second + modifier, 1.0f));

            if(_volLaw.law.size() >= 2 && _pointIndex < _volLaw.law.size() - 1)
            {
              VolumeLaw::VolumeLawMap::iterator nextit = _volLaw.law.begin();
              std::advance(nextit, _pointIndex + 1);
              it->second = std::min(it->second, nextit->second - 0.01f);
            }
            if(_pointIndex > 0)
            {
              VolumeLaw::VolumeLawMap::iterator nextit = _volLaw.law.begin();
              std::advance(nextit, _pointIndex - 1);
              it->second = std::max(it->second, nextit->second + 0.01f);
            }

            if(it->second < 0.0f)
            {
              it->second = 0.0f;
            }
            else if(it->second > 1.0f)
            {
              it->second = 1.0f;
            }

            _volLaw.min =  _volLaw.law.begin()->first;
            _volLaw.max =  _volLaw.law.rbegin()->first;

            //mettre a jour la loi pour le generateur de sons
            VolumeLaw* pLaw = new VolumeLaw;
            *pLaw = _volLaw;

            if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_INSTRUMENT_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex))
            {
              delete pLaw;
            }

            updateLinePoint(_line, _pointIndex, vol2FrameCoordX(it->first), vol2FrameCoordY(it->second));
            launchComm();
          }
        }
        else if(i_field.index == BTN_LEFT || i_field.index == BTN_RIGHT)
        {
          if(i_field.u8 == BTN_PRESSED)
          {
            if(i_field.index == BTN_LEFT)
            {
              if(_pointIndex == 0)
              {
                _pointIndex = _volLaw.law.size() - 1;
              }
              else
              {
                --_pointIndex;
              }
            }
            else
            {
              if(_pointIndex == _volLaw.law.size() - 1)
              {
                _pointIndex = 0;
              }
              else
              {
                _pointIndex++;
              }
            }

            drawItem(_cursor, true);
            VolumeLaw::VolumeLawMap::iterator it = _volLaw.law.begin();
            std::advance(it, _pointIndex);
            uint8_t xBase = vol2FrameCoordX(it->first);
            _cursor[0].x = xBase;
            _cursor[1].x = xBase + 3;
            _cursor[2].x = xBase - 3;
            _cursor[3].x = xBase;


            drawItem(_cursor);

            if(_hitInfoDisplayed)
            {
              drawItem(_hitCursor);
            }

            launchComm();
          }
        }
        else if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          VolumeLaw* pLaw = new VolumeLaw;
          *pLaw = _initialVolLaw;
          if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_INSTRUMENT_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex))
          {
            delete pLaw;
          }
          setParentState(Context::getInstance()._sourcePageIndex);
        }
        else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
        {
          //modifier le xml
          Context::getInstance()._itemEditNode.remove_child("volume_law");
          Context::getInstance().buildXmlVolumeLaw(_volLaw, Context::getInstance()._itemEditNode);
          setParentState(Context::getInstance()._sourcePageIndex);
        }

        launchComm();
      }
    }

    uint8_t VolLawPageState::vol2FrameCoordX(uint8_t i_x)
    {
      return std::max(float(BASE_FRAME_X + 1) , std::min(VELOCITY_TO_X(i_x) + BASE_FRAME_X, float(BASE_FRAME_X + FRAME_WIDTH)));
    }

    uint8_t VolLawPageState::vol2FrameCoordY(float i_y)
    {
      return std::max(float(BASE_FRAME_Y + 1), std::min(float(BASE_FRAME_Y + FRAME_HEIGHT - 2 - VOLUME_TO_Y(i_y)), float(BASE_FRAME_Y + FRAME_HEIGHT - 2)));
    }


    void VolLawPageState::onPageEntry()
    {
      _pointIndex = 0;
      Context::loadVolumeLaw( Context::getInstance()._itemEditNode.child("volume_law"), _volLaw);  //si la loi de volume est trop courte, on en met une par defaut
      if(_volLaw.law.size() < 2)
      {
        Context::setDefaultVolumeLaw(_volLaw);
      }

      _initialVolLaw = _volLaw;

      _hitInfoDisplayed = false;

      _line.clear();
      _line.reserve(_volLaw.law.size());
      for(VolumeLaw::VolumeLawMap::iterator it = _volLaw.law.begin() ; it != _volLaw.law.end() ; ++it)
      {
        _line.addPoint(vol2FrameCoordX(it->first), vol2FrameCoordY(it->second));
      }
      VolumeLaw::VolumeLawMap::iterator it = _volLaw.law.begin();
      uint8_t xBase = vol2FrameCoordX(it->first);
      _cursor[0].x = xBase;
      _cursor[0].y = BASE_FRAME_Y + FRAME_HEIGHT;
      _cursor[1].x = xBase + 3;
      _cursor[1].y = BASE_FRAME_Y + FRAME_HEIGHT + 4;
      _cursor[2].x = xBase - 3;
      _cursor[2].y = BASE_FRAME_Y + FRAME_HEIGHT + 4;
      _cursor[3].x = xBase;
      _cursor[3].y = BASE_FRAME_Y + FRAME_HEIGHT;
      drawItem(_cursor);


      _hitCursor[0].x = xBase;
      _hitCursor[0].y = BASE_FRAME_Y + FRAME_HEIGHT;
      _hitCursor[1].x = xBase + 3;
      _hitCursor[1].y = BASE_FRAME_Y + FRAME_HEIGHT + 4;
      _hitCursor[2].x = xBase - 3;
      _hitCursor[2].y = BASE_FRAME_Y + FRAME_HEIGHT + 4;
      _hitCursor[3].x = xBase;
      _hitCursor[3].y = BASE_FRAME_Y + FRAME_HEIGHT;

      //mise a jour des differents elements

      //chaine de caracteres
      updateText(P_ITEM_NAME, Context::getInstance()._itemEditNode.attribute("name").as_string());

      //dessin du cadre
      setNoFill();
      setStrokeColor(0, 0, 0);
      drawRect(BASE_FRAME_X, BASE_FRAME_Y, FRAME_WIDTH, FRAME_HEIGHT);

      //dessin de la ligne
      drawItem(_line);

      //recherche des notes valides
      _noteList.clear();
      if(Context::getInstance()._itemEditNode)
      {
        pugi::xml_node instNode = Context::getInstance()._itemEditNode;
        if(std::string(instNode.name()) == "hihat_instrument")
        {
          if(instNode.child("cymbals") && instNode.child("cymbals").attribute("hitnoteid"))
          {
            Context::getInstance().findNote(instNode.child("cymbals").attribute("hitnoteid").as_string(), _noteList);
          }
        }
        else if(std::string(instNode.name()) == "simple_instrument")
        {
          if(instNode.attribute("noteid"))
          {
            Context::getInstance().findNote(instNode.attribute("noteid").as_string(), _noteList);
          }
        }
      }

      launchComm();
    }


    void VolLawPageState::handleMessage(const QMessage& i_qm)
    {
      if(i_qm.id == MID_MIDI_CMD)
      {
        if(_hitInfoDisplayed)
        {
          drawItem(_hitCursor, true);
          _hitInfoDisplayed = false;
        }

        char* pCmd = (char*)i_qm.u.pData;
        if(((pCmd[1] & 0xF0) == 0x90) || ((pCmd[1] & 0xF0) == 0xB0))
        {
          if(std::find(_noteList.begin(), _noteList.end(), pCmd[2]) != _noteList.end())
          {
            std::ostringstream ostr;

            //velocity
            ostr.width(2);
            ostr.fill('0');
            ostr << "v=";
            ostr << std::hex << std::uppercase << (int)pCmd[3];

            ostr.width(0);
            ostr << " m=";
            ostr.width(1);
            ostr.fill(' ');
            ostr.precision(3);
            ostr << std::fixed << _volLaw.getValue(pCmd[3]);

            drawItem(_cursor);

            uint8_t xBase = vol2FrameCoordX((int)pCmd[3]);
            _hitCursor[0].x = xBase;
            _hitCursor[1].x = xBase + 3;
            _hitCursor[2].x = xBase - 3;
            _hitCursor[3].x = xBase;
            drawItem(_hitCursor);
            _hitInfoDisplayed = true;

            updateText(P_HIT_INFO, ostr.str().c_str());
          }
          else
          {
            updateText(P_HIT_INFO, "");
          }

          launchComm();
        }
      }
    }

    void VolLawPageState::onPageExit()
    {
      drawItem(_cursor, true);
      drawItem(_line, true);
      setNoFill();
      clearStrokeColor();
      drawRect(BASE_FRAME_X, BASE_FRAME_Y, FRAME_WIDTH, FRAME_HEIGHT);
      updateText(P_HIT_INFO, "");
      clearAllItems();
    }
  };

} /* namespace ISM */

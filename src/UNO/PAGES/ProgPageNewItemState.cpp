/*
 * ProgPageNewItemState.cpp
 *
 *  Created on: 16 d�c. 2016
 *      Author: NEi-PC7
 */

#include <../IhmStateMachine.h>
#include "ProgPageNewItemState.h"
#include "../../Context.h"


namespace ISM
{
  namespace PROGNEW
  {

    ProgPageNewItemState::ProgPageNewItemState(StateMachine* i_parentState):
          UnoBaseState("ProgPageNewItemState", i_parentState)
    {
      _commonItemsSelection.push_back(CI_HEADER);


      addItem(P_TITLE,           new Text(43,  6,  78, 8, false,  "programmation", 1, 0, 0, 0));

      addItem(P_NEW_ITEM_LABEL,  new Text( 5,  23,  60, 16, false,     "Nouveau", 2, 0, 0, 0));
      addItem(P_NEW_SIMPLE_ITEM, new Text(44,  48,  70, 16, false,      "Simple", 2, 0, 0, 0));
      addItem(P_NEW_GROUP_ITEM,  new Text(44,  68,  70, 16, false,      "Groupe", 2, 0, 0, 0));
      addItem(P_NEW_HIHAT_ITEM,  new Text(20,  88, 119, 16, false,  "Charleston", 2, 0, 0, 0));
      addItem(P_NEW_PEDAL_ITEM,  new Text(14, 108, 130, 16, false, "Ped. charl.", 2, 0, 0, 0));


      uint8_t colFrame[3] = {0, 0, 0};
#define FRAME_X 8
#define FRAME_Y 43
#define FRAME_WIDTH 140
#define FRAME_HEIGHT 83
      Line* pFrame = new Line(FRAME_X, FRAME_Y, FRAME_X + FRAME_WIDTH, FRAME_Y, colFrame, 5);
      pFrame->addPoint(FRAME_X + FRAME_WIDTH, FRAME_Y + FRAME_HEIGHT);
      pFrame->addPoint(FRAME_X, FRAME_Y + FRAME_HEIGHT);
      pFrame->addPoint(FRAME_X, FRAME_Y);
      addItem(P_NEW_ITEM_FRAME, pFrame);

      _selectionList.clear();
      _selectionList.push_back(P_NEW_SIMPLE_ITEM);
      _selectionList.push_back(P_NEW_GROUP_ITEM);
      _selectionList.push_back(P_NEW_HIHAT_ITEM);
      _selectionList.push_back(P_NEW_PEDAL_ITEM);
    }

    ProgPageNewItemState::~ProgPageNewItemState()
    {
    }

    void ProgPageNewItemState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          clearAllItems();
          setParentState(IhmStateMachine::ISM_KIT_PAGE);
        }
        else
        {
          if(manageSelection(i_field) == false)
          {
            switch(_selectedItemID)
            {
              case P_NEW_SIMPLE_ITEM:
              case P_NEW_HIHAT_ITEM:
              case P_NEW_GROUP_ITEM:
              case P_NEW_PEDAL_ITEM:
                if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                {
                  pugi::xml_node instrumentsNode = Context::getInstance()._currentKitNode;

                  pugi::xml_node newnode;
                  float newvol = 1.0f, newpan = 0.5f;
                  if(_selectedItemID == P_NEW_SIMPLE_ITEM)
                  {
                    newnode = instrumentsNode.append_child("simple_instrument");
                    newnode.append_attribute("name").set_value(Context::getInstance().findNewName(instrumentsNode, "simple").c_str());
                    newnode.append_attribute("noteid").set_value("note name");
                    newnode.append_attribute("pan").set_value(newpan);
                    newnode.append_attribute("volume").set_value(newvol);
                    newnode.append_attribute("fade_duration").set_value(0.0f);

                    newnode.append_child("sounds");

                    std::string* pStr = new std::string;
                    *pStr = newnode.attribute("name").as_string();
                    if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_EMPTY_SIMPLE_INSTRUMENT, (void*)pStr, 0))
                    {
                      delete pStr;
                    }

                    Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_INSTRUMENT_FADE_DURATION, 0.0f, Context::getInstance()._itemEditIndex);
                  }
                  else if(_selectedItemID == P_NEW_HIHAT_ITEM)
                  {
                    newnode = instrumentsNode.append_child("hihat_instrument");
                    newnode.append_attribute("name").set_value(Context::getInstance().findNewName(instrumentsNode, "hihat").c_str());
                    newnode.append_attribute("pan").set_value(newpan);
                    newnode.append_attribute("volume").set_value(newvol);

                    pugi::xml_node cymNode = newnode.append_child("cymbals");
                    cymNode.append_attribute("hitnoteid").set_value("0");
                    cymNode.append_attribute("levelnoteid").set_value("0");


                    std::string* pStr = new std::string;
                    *pStr = newnode.attribute("name").as_string();
                    if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_EMPTY_HIHAT_INSTRUMENT, (void*)pStr, 0))
                    {
                      delete pStr;
                    }
                  }
                  else if(_selectedItemID == P_NEW_GROUP_ITEM)
                  {
                    newnode = instrumentsNode.append_child("group_instrument");
                    newnode.append_attribute("name").set_value(Context::getInstance().findNewName(instrumentsNode, "groupe").c_str());
                    newnode.append_attribute("noteid").set_value("note name");
                    newnode.append_attribute("pan").set_value(newpan);
                    newnode.append_attribute("volume").set_value(newvol);
                    newnode.append_attribute("fade_duration").set_value(0.0f);

                    std::string* pStr = new std::string;
                    *pStr = newnode.attribute("name").as_string();
                    printf("Creation nouveau groupe %d\n", Context::getInstance()._itemEditIndex);
                    if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_EMPTY_GROUP_INSTRUMENT, (void*)pStr, 0))
                    {
                      delete pStr;
                    }

                    Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_INSTRUMENT_FADE_DURATION, 0.0f, Context::getInstance()._itemEditIndex);
                  }
                  else if(_selectedItemID == P_NEW_PEDAL_ITEM)
                  {
                    newnode = instrumentsNode.append_child("pedal_instrument");
                    newnode.append_attribute("name").set_value(Context::getInstance().findNewName(instrumentsNode, "pedale").c_str());
                    newnode.append_attribute("noteid").set_value("note name");
                    newnode.append_attribute("pan").set_value(newpan);
                    newnode.append_attribute("volume").set_value(newvol);

                    std::string* pStr = new std::string;
                    *pStr = newnode.attribute("name").as_string();
                    printf("Creation nouveau pedale %d\n", Context::getInstance()._itemEditIndex);
                    if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_EMPTY_PEDAL_INSTRUMENT, (void*)pStr, 0))
                    {
                      delete pStr;
                    }

                    Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_INSTRUMENT_FADE_DURATION, 0.0f, Context::getInstance()._itemEditIndex);
                  }

                  VolumeLaw* pVolumeLaw = new VolumeLaw;

                  pugi::xml_node vollaw;

                  if (_selectedItemID != P_NEW_PEDAL_ITEM)
                  {
                    Context::getInstance().setDefaultVolumeLaw(*pVolumeLaw);
                    vollaw = newnode.append_child("volume_law");
                  }
                  else
                  {
                    pVolumeLaw->law.clear();
                    pVolumeLaw->law.insert(VolumeLaw::VolumeLawItemPair( 0, 0.0f));
                    pVolumeLaw->law.insert(VolumeLaw::VolumeLawItemPair( 1, 1.0f));
                    vollaw = newnode.append_child("pedalMap");
                    vollaw.append_attribute("open").set_value(0);
                    vollaw.append_attribute("close").set_value(0);
                  }


                  for(VolumeLaw::VolumeLawMap::iterator it = pVolumeLaw->law.begin() ; it != pVolumeLaw->law.end() ; ++it)
                  {
                    pugi::xml_node p = vollaw.append_child("p");
                    p.append_attribute("velocity").set_value(it->first);
                    p.append_attribute("volume").set_value(it->second);
                  }

                  Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_INSTRUMENT_PAN,    newpan, Context::getInstance()._itemEditIndex);
                  Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_INSTRUMENT_VOLUME, newvol, Context::getInstance()._itemEditIndex);

                  //preparer pour l'effet
                  Context::getInstance().checkCurrentEffect();

                  if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_INSTRUMENT_VOLUME_LAW, (void*)pVolumeLaw, Context::getInstance()._itemEditIndex))
                  {
                    delete pVolumeLaw;
                  }

                  Context::getInstance()._itemEditNode = newnode;

                  Context::pushSelection(0);

                  clearAllItems();

                  if(_selectedItemID == P_NEW_SIMPLE_ITEM)
                  {
                    setParentState(IhmStateMachine::ISM_PROG_PAGE);
                  }
                  else if(_selectedItemID == P_NEW_HIHAT_ITEM)
                  {
                    setParentState(IhmStateMachine::ISM_HIHAT_PROG_PAGE);
                  }
                  else if(_selectedItemID == P_NEW_GROUP_ITEM)
                  {
                    setParentState(IhmStateMachine::ISM_PROG_GROUP);
                  }
                  else if(_selectedItemID == P_NEW_PEDAL_ITEM)
                  {
                    setParentState(IhmStateMachine::ISM_HHPEDAL_PAGE);
                  }
                }
                break;

              default:
                break;
            }
          }
        }
      }
    }

    void ProgPageNewItemState::onPageEntry()
    {
      selectItem(P_NEW_SIMPLE_ITEM);
      launchComm();
    }
  };

} /* namespace ISM */

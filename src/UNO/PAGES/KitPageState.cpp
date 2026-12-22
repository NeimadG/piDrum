/*
 * ProgPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "KitPageState.h"

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE 3
#define GROUP_START_Y 47
#define GROUP_SPACING 13
#define GROUP_MAX_COUNT 6

namespace ISM
{
  namespace KITPROG
  {

    KitPageState::KitPageState(StateMachine* i_parentState):
          PageWithList("KitPageState", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _selectionType(ST_ELEM_SELECTION)
    {
      _soundNodeNames.push_back("simple_instrument");
      _soundNodeNames.push_back("hihat_instrument");
      _soundNodeNames.push_back("group_instrument");
      _soundNodeNames.push_back("pedal_instrument");

      _commonItemsSelection.push_back(CI_HEADER);


      addItem(P_TITLE,    new Text(60,  2,  34, 16, false, "kit", 2, 0,   0, 0));
      addItem(P_KITNAME,  new Text(20, 25, 130, 16,  true,    "", 2, 0,   0, 0));
      addItem(P_ADD_ITEM, new Text( 5, 25,  10, 14,  true,   "+", 2, 0, 128, 0));

      _specItems.push_back( new Text(140, 45, 0, 0, false, "Vol",    1, 200, 200, 200));
      addBargraphItem(P_VOLUME, new Bargraph(145, 57, 10, 68, true, 0, 0, 0, 190, 0, 0), "vol");

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _groupSelectionList.push_back(II_NAME);

      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_ADD_ITEM);
      _selectionList.push_back(P_KITNAME);
      _selectionList.push_back(P_VOLUME);
    }

    KitPageState::~KitPageState()
    {
    }

    void KitPageState::onPageEntry()
    {
      //on met a jour le nom du kit parce qu'il peut avoir change
      Context::getInstance()._currentKitName = Context::getInstance()._currentKitNode.attribute("name").as_string();

      //mise a jour des differents elements
      updateText(P_KITNAME, Context::getInstance()._currentKitName);
      updateBarGraph(P_VOLUME, Context::getInstance()._alsaMixer.getGroupValue("vol"));

      _groupSelectionList.clear();
      _groupSelectionList.push_back(II_NAME);
      _selectionType = ST_ELEM_SELECTION;

      Context::getInstance()._itemSelStack.clear();

      if(Context::getInstance()._currentKitNode)
      {
        Context::getInstance()._itemEditSubNode  = Context::getInstance()._currentKitNode;
        Context::getInstance()._itemEditSubIndex = 0;

        PageWithList::onPageEntry();

        rebuildSelectionList();

        if(_selectedItem != -1 && (uint32_t)_selectedItem < _logicalGroups.size())
        {
          int32_t selGrp = -1;
          if(_selectedItem < GROUP_MAX_COUNT)
          {
            _firstLogicalGroup = 0;
            if((uint32_t)_selectedItem < _groups.size())
            {
              selGrp = _selectedItem;
            }
          }
          else
          {
            _firstLogicalGroup = std::min(_highestFirstLogicalGroup, _selectedItem);
            selGrp             =  _selectedItem - _firstLogicalGroup;
          }

          applyPagePosition();

          if(selGrp == -1)
          {
            selectItem(P_KITNAME);
          }
          else
          {
            //+1 car le premier item de chaque est le nom, non selectionnable
            selectItem((selGrp * GROUP_SIZE) + P_FIRST_GROUP_ITEM);
          }

          Context::updateTopSelection(_selectedItem);
        }
        else
        {
          //selectionner le titre
          selectItem(P_KITNAME);
          Context::getInstance()._itemSelStack.push_back(0);
        }

        launchComm();
      }

      _selectedItem = -1;

      Context::updateTopSelection(_selectedItem);
    }

    void KitPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          if(_selectionType == ST_ELEM_SELECTION)
          {
            //il faut effacer les elements
            clearAllItems();

            //changer de page
            setParentState(IhmStateMachine::ISM_AUDIO);
          }
          else
          {
            _selectionType = ST_ELEM_SELECTION;

            _groupSelectionList.clear();
            _groupSelectionList.push_back(II_NAME);

            int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

            rebuildSelectionList();

            if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
            {
              SGroup& grp = _groups[groupId];
              selectItem(grp.itemIndexMap[grp.items[   II_NAME]]);
            }
          }
        }
        else if(    ((_selectionType == ST_ELEM_SELECTION && handleListScroll(i_field, P_KITNAME, P_VOLUME) == SR_NONE) || _selectionType == ST_PARAM_SELECTION) && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_VOLUME || _selectedItemID == P_KITNAME))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_VOLUME:
              {
                SBargraphCtx& ctx = _bargraphCtxMap[_selectedItemID];
                if(ctx.pBg != NULL)
                {
                  if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
                  {
                    float sign = 1.0f;
                    if(i_field.index == BTN_MINUS)
                    {
                      sign = -1.0f;
                    }

                    if(i_field.u8 == BTN_MID_REPEAT)
                    {
                      sign *= 2.0f;
                    }
                    else if(i_field.u8 == BTN_LONG_REPEAT)
                    {
                      sign *= 4.0f;
                    }

                    float newValue = ctx.pBg->getValue() * 100.0f + sign;
                    if(newValue > 100.0f)
                    {
                      newValue = 100.0f;
                    }
                    else if(newValue < 0.0f)
                    {
                      newValue = 0.0f;
                    }

                    updateBarGraph(*ctx.pBg, newValue);
                    launchComm();

                    Context::getInstance()._alsaMixer.setGroupValue(ctx.groupName, newValue);
                  }
                }
              }
              break;

            case P_KITNAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _selectedItem                            = P_KITNAME;
                Context::getInstance()._sourcePageIndex  = IhmStateMachine::ISM_KIT_PAGE;
                Context::getInstance()._renameString     = Context::getInstance()._currentKitName;
                Context::getInstance()._renamedAttribute = Context::getInstance()._currentKitNode.attribute("name");
                clearAllItems();
                setParentState(IhmStateMachine::ISM_RENAME_PAGE);
              }
              break;

            case P_ADD_ITEM:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //si dans la page ISM_PROG_NEWITEM on valide la creation d'un item
                //il faudra que son index soit positionne dans le contexte
                //et ce sera le dernier item
                Context::getInstance()._itemEditIndex = _logicalGroups.size();

                Context::updateTopSelection(_logicalGroups.size());

                clearAllItems();
                setParentState(IhmStateMachine::ISM_PROG_NEWITEM);
              }
              break;

            default:
              if(_selectedItemID >= P_FIRST_GROUP_ITEM)
              {
                int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

                if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
                {
                  SGroup& grp = _groups[groupId];
                  SLogicalGroup& logicalGroup = *grp.pLogicalGroup;
                  if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
                  {
                    Text* pText;
                    int32_t* pNewVal = NULL;
                    int32_t maxValue = 100;
                    std::string attributeName;
                    QMessage msg;
                    msg.id = MID_NONE;
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_PAN]])
                    {
                      pText         = static_cast<Text*>(grp.items[II_PAN]);
                      pNewVal       = &logicalGroup.i32Values[IV_PAN];
                      attributeName = "pan";
                      msg.id = MID_UPDATE_INSTRUMENT_PAN;
                    }
                    else if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      pText         = static_cast<Text*>(grp.items[II_VOLUME]);
                      pNewVal       = &logicalGroup.i32Values[IV_VOLUME];
                      attributeName = "volume";
                      msg.id        = MID_UPDATE_INSTRUMENT_VOLUME;
                      maxValue      = 999;
                    }
                    if(pText != NULL && pNewVal != NULL)
                    {
                      int modifier = 0;
                      if(i_field.u8 == BTN_PUSH)
                      {
                        modifier = 1;
                      }
                      else if(i_field.u8 == BTN_MID_REPEAT)
                      {
                        modifier = 2;
                      }
                      else if(i_field.u8 == BTN_LONG_REPEAT)
                      {
                        modifier = 5;
                      }

                      if(i_field.index == BTN_MINUS)
                      {
                        modifier *= -1;
                      }

                      *pNewVal += modifier;
                      if(*pNewVal > maxValue)
                      {
                        *pNewVal = maxValue;
                      }
                      else if(*pNewVal < 0)
                      {
                        *pNewVal = 0;
                      }

                      std::ostringstream ostr;
                      ostr.width(3);
                      ostr << *pNewVal;
                      updateText(*pText, ostr.str());

                      //mise a jour de l'attribut XML
                      float fValue = std::min(*pNewVal * 0.01f, 9.99f);
                      if(logicalGroup.xmlNode)
                      {
                        logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(fValue);
                        SUpdateMsg* pUpdtMsg = new SUpdateMsg;

                        pUpdtMsg->indexList[INDEX_ITEM] = groupId + _firstLogicalGroup;
                        pUpdtMsg->u1.f = fValue;
                        msg.u.pData = (void*)pUpdtMsg;

                        if(! qsend(Context::getInstance()._configManagerQueue, msg))
                        {
                          delete pUpdtMsg;
                        }
                      }
                      else
                      {
                        printf("Noeud XML invalide\n");
                      }
                    }

                    launchComm();
                  }
                  else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    if(_selectionType == ST_ELEM_SELECTION)
                    {
                      _selectionType = ST_PARAM_SELECTION;

                      _groupSelectionList.clear();
                      _groupSelectionList.push_back(II_VOLUME);
                      _groupSelectionList.push_back(II_PAN);

                      _selectionList.clear();
                      _selectionList.push_back(grp.itemIndexMap[grp.items[II_VOLUME]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[   II_PAN]]);

                      selectItem(grp.itemIndexMap[grp.items[   II_VOLUME]]);
                    }
                    else
                    {
                      _selectedItem = groupId + _firstLogicalGroup;

                      Context::updateTopSelection(_selectedItem);

                      Context::getInstance()._itemEditNode  = logicalGroup.xmlNode;
                      Context::getInstance()._itemEditIndex = groupId + _firstLogicalGroup;

                      IhmStateMachine::EIhmStateMachineState nextState = IhmStateMachine::ISM_PROG_PAGE;
                      if(strcmp(logicalGroup.xmlNode.name(), "hihat_instrument") == 0)
                      {
                        nextState = IhmStateMachine::ISM_HIHAT_PROG_PAGE;
                      }
                      else if(strcmp(logicalGroup.xmlNode.name(), "group_instrument") == 0)
                      {
                        nextState = IhmStateMachine::ISM_PROG_GROUP;
                      }
                      else if(strcmp(logicalGroup.xmlNode.name(), "pedal_instrument") == 0)
                      {
                        nextState = IhmStateMachine::ISM_HHPEDAL_PAGE;
                      }

                      Context::pushSelection(0);

                      clearAllItems();
                      setParentState(nextState);
                    }
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    QMessage msg;
                    msg.id = MID_DELETE_INSTRUMENT;
                    msg.u.i = groupId + _firstLogicalGroup;

                    qsend(Context::getInstance()._configManagerQueue, msg);

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.remove_child(logicalGroup.xmlNode);

                    deleteSelectedGroup();

                    rebuildSelectionList();
                  }
                }
              }
              break;
          }
        }
      }
    }

    void KitPageState::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 11, y, 123,  8, true,  "", 1, 0, 0, 0)); //nom
      sGroup.items.push_back(new Text( 90, y,  20,  8, true,  "", 1, 0, 0, 0)); //volume
      sGroup.items.push_back(new Text(115, y,  19,  8, true,  "", 1, 0, 0, 0)); //pan
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;

      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_NAME],   index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_VOLUME], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_PAN],    index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_NAME]],   grp.items[II_NAME]);
      addItem(grp.itemIndexMap[grp.items[II_VOLUME]], grp.items[II_VOLUME]);
      addItem(grp.itemIndexMap[grp.items[II_PAN]],    grp.items[II_PAN]);

      //et on dessine le tout
      drawItem(*grp.items[II_NAME],   false);
      drawItem(*grp.items[II_VOLUME], false);
      drawItem(*grp.items[II_PAN],    false);
    }

    void KitPageState::appendNewGroup(pugi::xml_node i_node)
    {
      SLogicalGroup logicalGroup(i_node);

      std::string name = "noname";
      if(i_node.attribute("name"))
      {
        name = i_node.attribute("name").as_string();
      }
      logicalGroup.strings.push_back(name);

      float vol = 1.0f;
      if(i_node.attribute("volume"))
      {
        vol = i_node.attribute("volume").as_float();
      }
      logicalGroup.i32Values.push_back((int32_t)((vol * 100.0f) + 0.5f));


      float pan = 0.5f;
      if(i_node.attribute("pan"))
      {
        pan = i_node.attribute("pan").as_float();
      }
      logicalGroup.i32Values.push_back((int32_t)((pan * 100.0f) + 0.5f));

      EgrpType type = GT_UNKNOWN;
      if((strcmp(i_node.name(), "simple_instrument") == 0))
      {
        type = GT_SIMPLE;
      }
      else if((strcmp(i_node.name(), "hihat_instrument") == 0))
      {
        type = GT_HIHAT;
      }
      else if((strcmp(i_node.name(), "group_instrument") == 0))
      {
        type = GT_GROUP;
      }
      else if((strcmp(i_node.name(), "pedal_instrument") == 0))
      {
        type = GT_PEDAL;
      }
      logicalGroup.i32Values.push_back(type);

      _logicalGroups.push_back(logicalGroup);
    }

    void KitPageState::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_ADD_ITEM);
      _selectionList.push_back(P_KITNAME);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        //_selectionList.push_back(it->itemIndexMap[it->items[II_VOLUME]]);
        //_selectionList.push_back(it->itemIndexMap[it->items[II_PAN]]);
        _selectionList.push_back(it->itemIndexMap[it->items[II_NAME]]);
      }

      _selectionList.push_back(P_VOLUME);

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void KitPageState::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      updateText(io_grp.itemIndexMap[io_grp.items[II_NAME]], io_logicalGrp.strings[IS_NAME]);

      std::ostringstream ostr;
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::right << io_logicalGrp.i32Values[IV_VOLUME];
      updateText(io_grp.itemIndexMap[io_grp.items[II_VOLUME]], ostr.str());

      ostr.str("");
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::dec << std::right << io_logicalGrp.i32Values[IV_PAN];
      updateText(io_grp.itemIndexMap[io_grp.items[II_PAN]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }
  };

} /* namespace ISM */

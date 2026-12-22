/*
 * ProgPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "AttEffectPage.h"

#include <ostream>
#include <sstream>
#include <iomanip>
#include <../IhmStateMachine.h>
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE      4
#define GROUP_START_Y  47
#define GROUP_SPACING  13
#define GROUP_MAX_COUNT 6

namespace ISM
{
  namespace ATTACK_EFFECT
  {

    AttEffectPage::AttEffectPage(StateMachine* i_parentState):
          PageWithList("AttEffectPage", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _selectionType(ST_ELEM_SELECTION)
    {
      _soundNodeNames.push_back("hihat_instrument");
      _soundNodeNames.push_back("group_instrument");
      _soundNodeNames.push_back("simple_instrument");
      _soundNodeNames.push_back("pedal_instrument");

      _commonItemsSelection.push_back(CI_HEADER);


      addItem(P_TITLE,        new Text(13,  2,  34, 16, false, "Attaque:", 1, 0,   0, 0));
      addItem(P_EFFECT_NAME,  new Text(20, 10,  34, 16, false,      "nom", 1, 0,   0, 0));

      _specItems.push_back( new Text(5, 25, 0, 0, false, "Defaut:",    1, 100, 100, 100));

      addItem(P_GAIN_dB_DEFAULT,  new Text(50, 25,  23, 8,  true, "00.0", 1, 0,   0, 0));
      addItem(P_DURATION_DEFAULT, new Text(78, 25,  23, 8,  true, "0000", 1, 0,   0, 0));

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _groupSelectionList.push_back(II_NAME);

      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_GAIN_dB_DEFAULT);
      _selectionList.push_back(P_DURATION_DEFAULT);
    }

    AttEffectPage::~AttEffectPage()
    {
    }

    void AttEffectPage::onPageEntry()
    {
      //mise a jour des differents elements
      updateText(P_EFFECT_NAME, Context::getInstance()._currentEffectNode.attribute("name").as_string());



      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 1 ) << Context::getInstance()._currentEffectNode.attribute("attack_gain").as_float();
        updateText(P_GAIN_dB_DEFAULT, ostr.str());
      }

      {
        std::ostringstream ostr;
        ostr << std::setfill(' ') << std::setw(4) << Context::getInstance()._currentEffectNode.attribute("attack_duration").as_uint();
        updateText(P_DURATION_DEFAULT, ostr.str());
      }


      _groupSelectionList.clear();
      _groupSelectionList.push_back(II_NAME);
      _selectionType = ST_ELEM_SELECTION;

      Context::getInstance()._itemSelStack.clear();

      //construire la structure XML permettant de generer la liste des element graphiques
      pugi::xml_node& itemNode = Context::getInstance()._itemEditSubNode;
      itemNode = pugi::xml_document();

      uint32_t nodeCnt = 0;
      _nodeIdMap.clear();
      if(Context::getInstance()._currentKitNode)
      {
        for(pugi::xml_node node = Context::getInstance()._currentKitNode.first_child() ; node ; node = node.next_sibling())
        {
          if(    strcmp(node.name(), "hihat_instrument") == 0
              || strcmp(node.name(), "group_instrument") == 0
              || strcmp(node.name(), "pedal_instrument") == 0
              || strcmp(node.name(), "simple_instrument") == 0)
          {
            pugi::xml_node elemNode = itemNode.append_child(node.name());

            elemNode.append_attribute("name").set_value(node.attribute("name").as_string());
            elemNode.append_attribute("id").set_value(nodeCnt);

            _nodeIdMap[nodeCnt] = Context::findNodeByName(node.child("effects"), "effect", Context::getInstance()._currentEffectNode.attribute("name").as_string());
            nodeCnt++;
          }
        }
      }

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
          selectItem(P_GAIN_dB_DEFAULT);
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
        selectItem(P_GAIN_dB_DEFAULT);
        Context::getInstance()._itemSelStack.push_back(0);
      }

      launchComm();


      _selectedItem = -1;

      Context::updateTopSelection(_selectedItem);
    }

    void AttEffectPage::handleData(const ParamValue& i_field)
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
            setParentState(IhmStateMachine::ISM_EFFECT_PAGE);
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
        else if(    ((_selectionType == ST_ELEM_SELECTION && handleListScroll(i_field, P_DURATION_DEFAULT, P_GAIN_dB_DEFAULT) == SR_NONE) || _selectionType == ST_PARAM_SELECTION) && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_DURATION_DEFAULT || _selectedItemID == P_GAIN_dB_DEFAULT))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_GAIN_dB_DEFAULT:
            case P_DURATION_DEFAULT:
              {
                int32_t oldValue = 0;
                int32_t maxValue = 0;
                switch(_selectedItemID)
                {
                  case P_GAIN_dB_DEFAULT:
                    oldValue = roundf(Context::getInstance()._currentEffectNode.attribute("attack_gain").as_float() * 10.0f);
                    maxValue = 999;
                    break;
                  case P_DURATION_DEFAULT:
                    oldValue = Context::getInstance()._currentEffectNode.attribute("attack_duration").as_uint();
                    maxValue = 9999;
                    break;
                }
                if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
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

                  oldValue += modifier;
                  if(oldValue > maxValue)
                  {
                    oldValue = maxValue;
                  }
                  else if(oldValue < 0)
                  {
                    oldValue = 0;
                  }

                  std::ostringstream ostr;

                  switch(_selectedItemID)
                  {
                    case P_GAIN_dB_DEFAULT:
                      ostr << std::fixed << std::setw( 4 ) << std::setprecision( 1 ) << (float(oldValue) * 0.1f);
                      Context::getInstance()._currentEffectNode.attribute("attack_gain").set_value(float(oldValue) * 0.1f);
                      break;
                    case P_DURATION_DEFAULT:
                      ostr << std::setfill(' ') << std::setw(4) << oldValue;
                      oldValue = Context::getInstance()._currentEffectNode.attribute("attack_duration").set_value(oldValue);
                      break;
                  }

                  updateText(_selectedItemID, ostr.str());

                  //envoyer message de mise a jour au gestionnaire du son
                  Context::getInstance().setDefaultAttackFactors();

                  launchComm();
                }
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
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_USE]])
                    {
                      pText         = static_cast<Text*>(grp.items[II_USE]);
                      pNewVal       = &logicalGroup.i32Values[IV_USE];
                      attributeName = "use";
                      maxValue      = 1;
                    }
                    else if(_selectedItemID == grp.itemIndexMap[grp.items[II_GAIN]])
                    {
                      pText         = static_cast<Text*>(grp.items[II_GAIN]);
                      pNewVal       = &logicalGroup.i32Values[IV_GAIN_dB];
                      attributeName = "attack_gain";
                      maxValue      = 999;
                    }
                    else if(_selectedItemID == grp.itemIndexMap[grp.items[II_DURATION]])
                    {
                      pText         = static_cast<Text*>(grp.items[II_DURATION]);
                      pNewVal       = &logicalGroup.i32Values[IV_DURATION];
                      attributeName = "attack_duration";
                      maxValue      = 9999;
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

                      if(_selectedItemID == grp.itemIndexMap[grp.items[II_USE]])
                      {
                        if(logicalGroup.i32Values[IV_USE] == 0)
                        {
                          ostr << ".";
                        }
                        else
                        {
                          ostr << "x";
                        }
                      }
                      else if(_selectedItemID == grp.itemIndexMap[grp.items[II_GAIN]])
                      {
                        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 1 ) << (float(logicalGroup.i32Values[IV_GAIN_dB]) * 0.1f);
                      }
                      else if(_selectedItemID == grp.itemIndexMap[grp.items[II_DURATION]])
                      {
                        ostr << std::setfill(' ') << std::setw(4) << logicalGroup.i32Values[IV_DURATION];
                      }

                      updateText(*pText, ostr.str());

                      //mise a jour de l'attribut XML
                      if(logicalGroup.xmlNode)
                      {
                        if(_selectedItemID == grp.itemIndexMap[grp.items[II_GAIN]])
                        {
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(float(*pNewVal) * 0.1f);
                        }
                        else
                        {
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(*pNewVal);
                        }
                      }
                      else
                      {
                        printf("Noeud XML invalide\n");
                      }


                      //mise a jour de l'attaque instrument
                      int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;
                      Context::updateInstrumentAttackFactor(groupId + _firstLogicalGroup,
                                                            logicalGroup.xmlNode.attribute("use").as_bool(),
                                                            logicalGroup.xmlNode.attribute("attack_gain").as_float(),
                                                            logicalGroup.xmlNode.attribute("attack_duration").as_uint());
                    }

                    launchComm();
                  }
                  else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    if(_selectionType == ST_ELEM_SELECTION)
                    {
                      _selectionType = ST_PARAM_SELECTION;

                      _groupSelectionList.clear();
                      _groupSelectionList.push_back(II_USE);
                      _groupSelectionList.push_back(II_GAIN);
                      _groupSelectionList.push_back(II_DURATION);

                      _selectionList.clear();
                      _selectionList.push_back(grp.itemIndexMap[grp.items[     II_USE]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[    II_GAIN]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[II_DURATION]]);

                      selectItem(grp.itemIndexMap[grp.items[   II_USE]]);
                    }
                  }
                }
              }
              break;
          }
        }
      }
    }

    void AttEffectPage::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 11, y, 147,  8, true,  "", 1, 0, 0, 0)); //nom
      sGroup.items.push_back(new Text( 98, y,   6,  8, true,  "", 1, 0, 0, 0)); //utilisation
      sGroup.items.push_back(new Text(107, y,  23,  8, true,  "", 1, 0, 0, 0)); //gain
      sGroup.items.push_back(new Text(135, y,  23,  8, true,  "", 1, 0, 0, 0)); //duree
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;

      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_NAME    ], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_USE     ], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_GAIN    ], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_DURATION], index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_NAME]],     grp.items[II_NAME]);
      addItem(grp.itemIndexMap[grp.items[II_USE]],      grp.items[II_USE]);
      addItem(grp.itemIndexMap[grp.items[II_GAIN]],     grp.items[II_GAIN]);
      addItem(grp.itemIndexMap[grp.items[II_DURATION]], grp.items[II_DURATION]);

      //et on dessine le tout
      drawItem(*grp.items[II_NAME    ], false);
      drawItem(*grp.items[II_USE     ], false);
      drawItem(*grp.items[II_GAIN    ], false);
      drawItem(*grp.items[II_DURATION], false);
    }

    void AttEffectPage::appendNewGroup(pugi::xml_node i_node)
    {
      //remaper sur le bon noeud XML (celui de l'instrument dans le kit en cours)
      SLogicalGroup logicalGroup(_nodeIdMap[i_node.attribute("id").as_uint()]);


      std::string name = "noname";
      if(i_node.attribute("name"))
      {
        name = i_node.attribute("name").as_string();
      }
      logicalGroup.strings.push_back(name);

      uint32_t use = 0;
      if(logicalGroup.xmlNode.attribute("use"))
      {
        use = logicalGroup.xmlNode.attribute("use").as_uint() == 0 ? 0 : 1;
      }
      logicalGroup.i32Values.push_back(use);

      uint32_t gain = 0;
      if(logicalGroup.xmlNode.attribute("attack_gain"))
      {
        gain = uint32_t(logicalGroup.xmlNode.attribute("attack_gain").as_float() * 10.0f);
      }
      logicalGroup.i32Values.push_back(gain);

      uint32_t duration = 0;
      if(logicalGroup.xmlNode.attribute("attack_duration"))
      {
        duration = logicalGroup.xmlNode.attribute("attack_duration").as_uint();
      }
      logicalGroup.i32Values.push_back(duration);


//      EgrpType type = GT_UNKNOWN;
//      if((strcmp(i_node.name(), "simple_instrument") == 0))
//      {
//        type = GT_SIMPLE;
//      }
//      else if((strcmp(i_node.name(), "hihat_instrument") == 0))
//      {
//        type = GT_HIHAT;
//      }
//      else if((strcmp(i_node.name(), "group_instrument") == 0))
//      {
//        type = GT_GROUP;
//      }
//      logicalGroup.i32Values.push_back(type);

      _logicalGroups.push_back(logicalGroup);
    }

    void AttEffectPage::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_GAIN_dB_DEFAULT);
      _selectionList.push_back(P_DURATION_DEFAULT);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_NAME]]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void AttEffectPage::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      updateText(io_grp.itemIndexMap[io_grp.items[II_NAME]], io_logicalGrp.strings[IS_NAME]);

      updateText(io_grp.itemIndexMap[io_grp.items[II_USE]], (io_logicalGrp.i32Values[IV_USE] == 0 ? "." : "x"));

      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 1 ) << (float(io_logicalGrp.i32Values[IV_GAIN_dB]) * 0.1f);
        updateText(io_grp.itemIndexMap[io_grp.items[II_GAIN]], ostr.str());
      }

      {
        std::ostringstream ostr;
        ostr.width(4);
        ostr.fill(' ');
        ostr << std::right << io_logicalGrp.i32Values[IV_DURATION];
        updateText(io_grp.itemIndexMap[io_grp.items[II_DURATION]], ostr.str());
      }

      io_grp.pLogicalGroup = &io_logicalGrp;
    }
  };

} /* namespace ISM */

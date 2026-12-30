/*
 * ProgPageDefGroupState.cpp
 *
 *  Created on: 16 d�c. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "ProgPageDefGroupState.h"
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE 2
#define GROUP_START_Y 44
#define GROUP_SPACING 13
#define GROUP_MAX_COUNT 3
#define GROUP_FILE_MAX_LEN 22

namespace ISM
{
  namespace DEFGROUP
  {

    ProgPageDefGroupState::ProgPageDefGroupState(StateMachine* i_parentState):
          PageWithList("ProgPageDefGroupState", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _creatingNewSound(false),
          _strategy(e_strategy_tous)
    {
      _soundNodeNames.push_back("sound");

      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE, new Text(30,  2,  78, 8, false,  "Groupe", 1,  0,  0,  0));
      addItem(P_STRATEGY, new Text(110, 2, 23, 8, true, "tous", 1, 100, 100, 100));
      addItem( P_HELP, new Text(27, 12,  78, 8, false,  "Volume: -> attaque", 1, 120,  120, 120));


      addItem(P_ITEM_NAME,     new Text(20, 23, 135, 16, false, "", 2, 0, 0, 0));
      addItem(P_NEW_SOUND,     new Text( 7, 24, 10, 14, false, "+", 2, 0, 150, 0));

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _groupSelectionList.push_back(II_VOLUME);
      _groupSelectionList.push_back(  II_FILE);

      _selectionList.clear();
      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_STRATEGY);
      _selectionList.push_back(P_ITEM_NAME);
    }

    ProgPageDefGroupState::~ProgPageDefGroupState()
    {
    }

    void ProgPageDefGroupState::onPageEntry()
    {
      Context::printSelection("Entree dans ProgPageDefGroupState avec la selection ");

      if(Context::getInstance()._itemEditSubNode)
      {
        bool newSoundValid = false;
        //cas de l'ajout d'un nouveau son
        pugi::xml_node xmlSounds = Context::getInstance()._itemEditSubNode.child("sounds");
        if(!xmlSounds)
        {
          xmlSounds = Context::getInstance()._itemEditSubNode.append_child("sounds");
        }

        if(_creatingNewSound && !Context::getInstance()._selectedFile.empty())
        {
          printf("Ajouter le son %s\n", Context::getInstance()._selectedFile.c_str());

          //creer le nouveau son
          SoundItem* pSndItem = new SoundItem;
          if(pSndItem->load(Context::getInstance()._selectedFile.c_str()))
          {
            int32_t nodeId = std::distance(Context::getInstance()._itemEditSubNode.child("sounds").children("sound").begin(),
                                           Context::getInstance()._itemEditSubNode.child("sounds").children("sound").end());

            std::ostringstream ostr;
            ostr << Context::getInstance()._itemEditSubNode.attribute("name").as_string() << "_" << nodeId;
            printf("Ajout d'un son avec le nom %s a %d %d\n", ostr.str().c_str(),  Context::getInstance()._itemEditIndex,
                Context::getInstance()._itemEditSubIndex);
            SoundItemAutoPtr sndItemAPtr(pSndItem);
            SimpleSoundPlayer* pPlayer = new SimpleSoundPlayer(ostr.str(), sndItemAPtr, T_NORMAL, Context::getInstance()._itemEditFadeDuration);
            pPlayer->_minVelocity = 0;
            pPlayer->_maxVelocity = 128;

            if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_SOUND_GROUP_INSTRUMENT, (void*)pPlayer,
                                Context::getInstance()._itemEditIndex,
                                Context::getInstance()._itemEditSubIndex))
            {
              delete pPlayer;
              //delete pSndItem; //inutile a cause des echanges d'autopointeurs
            }
            else
            {
              pugi::xml_node xmlNewSound = xmlSounds.append_child("sound");
              xmlNewSound.append_attribute("file").set_value(Context::getInstance()._selectedFile.c_str());
              xmlNewSound.append_attribute("volume").set_value(1.0f);
              newSoundValid = true;
            }
          }
          else
          {
            delete pSndItem;
          }

          Context::getInstance()._selectedFile.clear();
        }

        updateHeader();

        //bricoler pour quand meme recupere les donnees
        pugi::xml_node tmpNode = Context::getInstance()._itemEditSubNode;
        Context::getInstance()._itemEditSubNode = Context::getInstance()._itemEditSubNode.child("sounds");

        PageWithList::onPageEntry();

        //fin du brciolage:
        Context::getInstance()._itemEditSubNode = tmpNode;

        rebuildSelectionList();

        //si on a ajoute un son, le selectionner
        if(newSoundValid)
        {
          _selectedItem = _logicalGroups.size() - 1;
        }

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
            selectItem(P_STRATEGY);
          }
          else if(!Context::getInstance()._selectedFile.empty())
          {
            SLogicalGroup& loGrp   = *_groups[selGrp].pLogicalGroup;
            std::string oldFile    = loGrp.strings[IS_FILE];
            loGrp.strings[IS_FILE] = Context::getInstance()._selectedFile;

            setNewSound(_selectedItem, *_groups[selGrp].pLogicalGroup);

            updateItem(_groups[selGrp], loGrp);
            selectItem(_groups[selGrp].itemIndexMap[_groups[selGrp].items[II_FILE]]);
          }
          else
          {
            selectItem((selGrp * GROUP_SIZE) + P_FIRST_GROUP_ITEM);
          }

          Context::updateTopSelection(_selectedItem);
        }
        else
        {
          //selectionner le titre
          selectItem(P_STRATEGY);

          Context::updateTopSelection(0);
        }

        launchComm();
      }

      _selectedItem     = -1;
      _creatingNewSound = false;
      Context::getInstance()._selectedFile.clear();
    }

    void ProgPageDefGroupState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if( i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          clearAllItems();
          Context::popSelection();
          setParentState(IhmStateMachine::ISM_PROG_GROUP);
        }
        else if(handleListScroll(i_field, P_ITEM_NAME, P_NEW_SOUND ) == SR_NONE && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_NEW_SOUND || _selectedItemID == P_STRATEGY || _selectedItemID == P_ITEM_NAME))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_STRATEGY:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS || i_field.index == BTN_ENTER) &&
                 i_field.u8 == BTN_PRESSED)
              {
                toggleStrategy();
              }
              break;
            case P_ITEM_NAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _selectedItem                            = _selectedItemID;
                Context::getInstance()._sourcePageIndex  = IhmStateMachine::ISM_PROG_DEFROUP;
                Context::getInstance()._renamedAttribute = Context::getInstance()._itemEditSubNode.attribute("name");
                Context::getInstance()._renameString     = Context::getInstance()._renamedAttribute.as_string();

                clearAllItems();
                setParentState(IhmStateMachine::ISM_RENAME_PAGE);
              }
              break;
            case P_NEW_SOUND:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _creatingNewSound = true;
                Context::getInstance()._selectedFile.clear();
                Context::getInstance()._browsePath = SOUNDS_BASE_DIR;
                Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_PROG_DEFROUP;
                clearAllItems();
                setParentState(IhmStateMachine::ISM_FILE_BROWSER);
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
                    std::string attributeName;
                    std::ostringstream ostr;
                    int32_t maxValue = 999;
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      ostr.width(3);
                      pText         = static_cast<Text*>(grp.items[II_VOLUME]);
                      pNewVal       = &logicalGroup.i32Values[IV_VOLUME];
                      attributeName = "volume";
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

                      ostr << *pNewVal;
                      updateText(*pText, ostr.str());

                      //mise a jour de l'attribut XML
                      if(logicalGroup.xmlNode)
                      {
                        float fValue = std::min(*pNewVal * 0.01f, 9.99f);
                        logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(fValue);

                        printf("Volume son groupe %d %d %d %f \n", Context::getInstance()._itemEditIndex, Context::getInstance()._itemEditSubIndex, groupId + _firstLogicalGroup, fValue);
                        Context::getInstance().sendUpdtMsgFloat(MID_UPDATE_GROUP_SOUND_VOL, fValue, Context::getInstance()._itemEditIndex, Context::getInstance()._itemEditSubIndex, groupId + _firstLogicalGroup);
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
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_FILE]])
                    {
                      std::string::size_type pos = grp.pLogicalGroup->strings[IS_FILE].rfind("/");

                      if(pos != std::string::npos)
                      {
                        _selectedItem = groupId + _firstLogicalGroup;
                        Context::updateTopSelection(_selectedItem);
                        Context::getInstance()._browsePath      = grp.pLogicalGroup->strings[IS_FILE].substr(0, pos);
                        Context::getInstance()._selectedFile    = grp.pLogicalGroup->strings[IS_FILE].substr(pos + 1);
                        //cette page source
                        Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_PROG_DEFROUP;
                        clearAllItems();
                        setParentState(IhmStateMachine::ISM_FILE_BROWSER);
                        launchComm();
                      }
                    }
                    else if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      _selectedItem = groupId + _firstLogicalGroup;
                      Context::updateTopSelection(_selectedItem);
                      Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_PROG_DEFROUP;
                      Context::getInstance()._xmlNodeStack.push(grp.pLogicalGroup->xmlNode);
                      Context::getInstance()._itemEditSubIndex = _selectedItem;
                      Context::getInstance()._itemEditSubIndex2 = 0;

                      LOG("Aller en page attaque avec %d, %d, %d\n", (int)Context::getInstance()._itemEditIndex, (int)Context::getInstance()._itemEditSubIndex, (int)Context::getInstance()._itemEditSubIndex2);

                      clearAllItems();
                      setParentState(IhmStateMachine::ISM_ATTACK_PROG_PAGE);
                      launchComm();
                    }
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    int32_t selSound = groupId + _firstLogicalGroup;

                    Context::getInstance().sendUpdtMsgInt(MID_DELETE_SOUND_GROUP_INSTRUMENT, 0, Context::getInstance()._itemEditIndex, Context::getInstance()._itemEditSubIndex, selSound);

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.child("sounds").remove_child(logicalGroup.xmlNode);

                    deleteSelectedGroup();

                    rebuildSelectionList();

                    selectItem(NO_SELECTION);


                    if(groupId == 0)
                    {
                      if(_logicalGroups.size() != 0)
                      {
                        selectItem(_groups[0].itemIndexMap[_groups[0].items[II_FILE]]);
                      }
                    }
                    else if(_groups.size() != 0)
                    {
                      printf("Sel %d\n", groupId - 1);
                      selectItem(_groups[groupId - 1].itemIndexMap[_groups[groupId - 1].items[II_FILE]]);
                    }
                    launchComm();
                  }
                }
              }
              break;
          }
        }
      }
    }

    void ProgPageDefGroupState::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 7, y,  17,  7, false, "", 1, 0, 0, 230)); //volume
      sGroup.items.push_back(new Text(27, y, 131,  8, false, "", 1, 0, 0, 0)); //chemin
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;


      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_VOLUME], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[  II_FILE], index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_VOLUME]], grp.items[II_VOLUME]);
      addItem(grp.itemIndexMap[grp.items[II_FILE]],   grp.items[II_FILE]);

      //et on dessine le tout
      drawItem(*grp.items[II_VOLUME], false);
      drawItem(*grp.items[II_FILE],   false);
    }

    void ProgPageDefGroupState::appendNewGroup(pugi::xml_node i_node)
    {
      std::string file = "nofile";
      if(i_node.attribute("file"))
      {
        file = i_node.attribute("file").as_string();
      }

      float vol = 1.0f;
      if(i_node.attribute("volume"))
      {
        vol = i_node.attribute("volume").as_float();
      }

      SLogicalGroup logicalGroup(i_node);
      logicalGroup.i32Values.push_back((int)((vol * 100.0f) + 0.5f));

      logicalGroup.strings.push_back(file);

      _logicalGroups.push_back(logicalGroup);
    }

    void ProgPageDefGroupState::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_STRATEGY);
      _selectionList.push_back(P_ITEM_NAME);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_VOLUME]]);
        _selectionList.push_back(it->itemIndexMap[it->items[  II_FILE]]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void ProgPageDefGroupState::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      std::string dispPath = io_logicalGrp.strings[IS_FILE];
      if(dispPath.find(SOUNDS_BASE_DIR) == 0)
      {
        dispPath = dispPath.substr(strlen(SOUNDS_BASE_DIR));
      }
      updateText(io_grp.itemIndexMap[io_grp.items[II_FILE]], limitPathSize(dispPath, GROUP_FILE_MAX_LEN));

      std::ostringstream ostr;
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::dec << std::right << io_logicalGrp.i32Values[IV_VOLUME];
      updateText(io_grp.itemIndexMap[io_grp.items[II_VOLUME]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }

    void ProgPageDefGroupState::updateHeader()
    {
      if(Context::getInstance()._itemEditSubNode)
      {
        updateStrategy();
        std::ostringstream ostrNoteCode;
        ostrNoteCode.width(2);
        ostrNoteCode.fill('0');

        std::ostringstream ostrFade;
        ostrFade.width(3);

        updateText(P_ITEM_NAME, Context::getInstance()._itemEditSubNode.attribute("name").as_string());
      }
    }

    void ProgPageDefGroupState::updateStrategy()
    {
      _strategy = e_strategy_tous;
      pugi::xml_node groupNode = Context::getInstance()._itemEditSubNode;
      pugi::xml_node soundsNode = groupNode.child("sounds");
      if(soundsNode && soundsNode.attribute("strategy") &&
         std::string(soundsNode.attribute("strategy").as_string()) == "alea")
      {
        _strategy = e_strategy_alea;
      }
      updateText(P_STRATEGY, _strategy == e_strategy_tous ? "tous" : "alea");
    }

    void ProgPageDefGroupState::toggleStrategy()
    {
      _strategy = (_strategy == e_strategy_tous) ? e_strategy_alea : e_strategy_tous;
      const char* strategy = (_strategy == e_strategy_tous) ? "tous" : "alea";
      updateText(P_STRATEGY, strategy);

      pugi::xml_node groupNode = Context::getInstance()._itemEditSubNode;
      if(groupNode)
      {
        pugi::xml_node soundsNode = groupNode.child("sounds");
        if(!soundsNode)
        {
          soundsNode = groupNode.append_child("sounds");
        }

        pugi::xml_attribute strategyAttribute = soundsNode.attribute("strategy");
        if(!strategyAttribute)
        {
          strategyAttribute = soundsNode.append_attribute("strategy");
        }
        strategyAttribute.set_value(strategy);

        Context::getInstance().sendUpdtMsgInt(MID_GROUP_SOUND_STRATEGY, _strategy,
                                              Context::getInstance()._itemEditIndex,
                                              Context::getInstance()._itemEditSubIndex);
      }
      launchComm();
    }

    bool ProgPageDefGroupState::setNewSound(uint32_t i_nodeId, SLogicalGroup& i_loGrp)
    {
      bool success = true;
      //commencer par le noeud XML
      std::string oldFile = i_loGrp.xmlNode.attribute("file").as_string();
      i_loGrp.xmlNode.attribute("file").set_value(i_loGrp.strings[IS_FILE].c_str());

      //creer le nouveau son
      SoundItem* pSndItem = new SoundItem;
      if(pSndItem->load(i_loGrp.strings[IS_FILE].c_str()))
      {
        std::ostringstream ostr;
        ostr << Context::getInstance()._itemEditSubNode.attribute("name").as_string() << "_" << i_nodeId;
        SoundItemAutoPtr sndItemAPtr(pSndItem);
        SimpleSoundPlayer* pPlayer = new SimpleSoundPlayer(ostr.str(), sndItemAPtr, T_NORMAL, Context::getInstance()._itemEditFadeDuration);
        pPlayer->_minVelocity =   0;
        pPlayer->_maxVelocity = 128;

        QMessage msg;
        msg.id               = MID_UPDATE_SOUND_GROUP_INSTRUMENT;
        SUpdateMsg* pUpdtMsg = new SUpdateMsg;
        pUpdtMsg->indexList[INDEX_ITEM]     = Context::getInstance()._itemEditIndex;
        pUpdtMsg->indexList[INDEX_SUB_ITEM] = Context::getInstance()._itemEditSubIndex;
        pUpdtMsg->indexList[INDEX_SOUND]    = i_nodeId;
        pUpdtMsg->u1.pData   = (void*)pPlayer;
        msg.u.pData = (void*)pUpdtMsg;

        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
          delete pPlayer;
        }
      }
      else
      {
        delete pSndItem;
        i_loGrp.xmlNode.attribute("file").set_value(oldFile.c_str());
        success = false;
      }

      return success;
    }
  };

} /* namespace ISM */

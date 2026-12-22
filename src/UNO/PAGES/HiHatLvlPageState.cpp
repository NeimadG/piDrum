/*
 * ProgPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "HiHatLvlPageState.h"
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE 2
#define GROUP_START_Y 25
#define GROUP_SPACING 20
#define GROUP_MAX_COUNT 5
#define MAX_LABEL_LEN 25

namespace ISM
{
  namespace HHPROGLVL
  {
    HiHatLvlPageState::HiHatLvlPageState(StateMachine* i_parentState):
          PageWithList("HiHatLvlPageState", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _newSound(NST_NONE)
    {
      _soundNodeNames.push_back("sound");
      _selectedItem       = -1;

      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE, new Text(63,  6, 35, 8, false, "Niveau", 1, 0, 0, 0));

#define NOTE_INFO_Y 3
      addItem(P_NEW_SOUND, new Text(15, NOTE_INFO_Y,  10, 14, false, "+", 2, 0, 150, 0));
      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _groupSelectionList.push_back(II_SOUND);
      _groupSelectionList.push_back(II_VOLUME);

      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_TITLE);
    }

    HiHatLvlPageState::~HiHatLvlPageState()
    {
    }

    void HiHatLvlPageState::onPageEntry()
    {
      if(Context::getInstance()._itemEditSubNode)
      {
        bool newSoundValid = false;

        if(_newSound != NST_NONE && !Context::getInstance()._selectedFile.empty())
        {
          printf("Ajouter/MAJ le son %s (%d)\n", Context::getInstance()._selectedFile.c_str(), _newSound);

          //creer le nouveau son
          SoundItem* pSndItem = new SoundItem;
          if(pSndItem->load(Context::getInstance()._selectedFile.c_str(), SoundItem::E_CP_DEC_POWER, POWER_RESOLUTION_SAMPLE_COUNT))
          {
            int32_t nodeId = std::distance(Context::getInstance()._itemEditSubNode.children("sound").begin(),
                                           Context::getInstance()._itemEditSubNode.children("sound").end());

            std::ostringstream ostr;
            ostr << Context::getInstance()._selectedFile << "_" << nodeId;
            printf("Ajout d'un son avec le nom %s\n", ostr.str().c_str());
            SoundItemAutoPtr sndItemAPtr(pSndItem);
            SoundPlayer* pPlayer = new SoundPlayer(ostr.str(), sndItemAPtr, T_NORMAL, 0.0f);
            pPlayer->_volume = 1.0f;
            float pan = 0.5f;
            if(Context::getInstance()._itemEditNode.attribute("pan"))
            {
              pan = Context::getInstance()._itemEditNode.attribute("pan").as_float();
            }
            pPlayer->updatePan(pan);

            QMessage msg;
            SUpdateMsg* pUpdtMsg = new SUpdateMsg;

            pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
            if(Context::getInstance()._itemEditSubNode && Context::getInstance()._itemEditSubNode.attribute("maxlvl"))
            {
              pUpdtMsg->indexList[INDEX_SOUND] = Context::getInstance()._itemEditSubNode.attribute("maxlvl").as_int();
            }
            else
            {
              pUpdtMsg->indexList[INDEX_SOUND] = HIHAT_DEFAULT_PDL_LEVEL;
            }
            pUpdtMsg->indexList[INDEX_SUB_ITEM] = _selectedItem;
            pUpdtMsg->u1.pData   = (void*)pPlayer;

            if(_newSound == NST_NEW)
            {
              msg.id      = MID_ADD_SOUND_HIHAT_INSTRUMENT;
            }
            else //NST_UPDATE
            {
              msg.id      = MID_UPDATE_SOUND_HIHAT_INSTRUMENT;
            }
            msg.u.pData = pUpdtMsg;
            if(!qsend(Context::getInstance()._configManagerQueue, msg))
            {
              delete pPlayer;
              //delete pSndItem; //inutile a cause des echanges d'autopointeurs
              delete pUpdtMsg;
            }
            else
            {
              if(_newSound == NST_NEW)
              {
                //creer le noeud
                pugi::xml_node newNode = Context::getInstance()._itemEditSubNode.append_child("sound");
                newNode.append_attribute("file").set_value(Context::getInstance()._selectedFile.c_str());
                newNode.append_attribute("volume").set_value(1.0f);
                newSoundValid = true;
              }
              else //NST_UPDATE
              {
                pugi::xml_node sndNode = Context::getInstance()._itemEditSubNode.child("sound");
                uint32_t nodeCount = 0;
                while(nodeCount < (uint32_t)_selectedItem && sndNode)
                {
                  sndNode = sndNode.next_sibling("sound");
                  nodeCount++;
                }
                if(sndNode)
                {
                  sndNode.attribute("file").set_value(Context::getInstance()._selectedFile.c_str());
                }
              }
            }
          }
          else
          {
            LOG("Echec du chargement du son %s\n", Context::getInstance()._selectedFile.c_str());
            delete pSndItem;
          }

          Context::getInstance()._selectedFile.clear();
        }

        PageWithList::onPageEntry();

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
            selectItem(P_TITLE);
          }
          else
          {
            selectItem((selGrp * GROUP_SIZE) + P_FIRST_GROUP_ITEM);
          }
        }
        else
        {
          //selectionner le titre
          selectItem(P_TITLE);
        }

        launchComm();
      }

      Context::getInstance()._selectedFile.clear();
      _newSound     = NST_NONE;
      _selectedItem = -1;
    }

    void HiHatLvlPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if( i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          clearAllItems();
          setParentState(IhmStateMachine::ISM_HIHAT_PROG_PAGE);
        }
        else if(handleListScroll(i_field, P_TITLE, P_NEW_SOUND) == SR_NONE && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_NEW_SOUND || _selectedItemID == P_TITLE))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_TITLE:
              if(i_field.index == BTN_MINUS && i_field.u8 == BTN_PRESSED)
              {
                //il faut effacer les elements
                clearAllItems();

                setParentState(IhmStateMachine::ISM_HIHAT_PROG_PAGE);
              }
              break;

            case P_NEW_SOUND:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _newSound = NST_NEW;
                Context::getInstance()._selectedFile.clear();
                Context::getInstance()._browsePath      = SOUNDS_BASE_DIR;
                Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_HIHAT_LEVEL_PROG_PAGE;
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

                  if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    std::string::size_type pos = grp.pLogicalGroup->strings[IS_FILE].rfind("/");

                    if(pos != std::string::npos)
                    {
                      _newSound     = NST_UPDATE;
                      _selectedItem = groupId + _firstLogicalGroup;
                      Context::getInstance()._browsePath      = grp.pLogicalGroup->strings[IS_FILE].substr(0, pos);
                      Context::getInstance()._selectedFile    = grp.pLogicalGroup->strings[IS_FILE].substr(pos + 1);
                      //cette page source
                      Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_HIHAT_LEVEL_PROG_PAGE;
                      clearAllItems();
                      setParentState(IhmStateMachine::ISM_FILE_BROWSER);
                      launchComm();
                    }
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    QMessage msg;
                    SUpdateMsg* pUpdtMsg = new SUpdateMsg;
                    msg.id = MID_DELETE_HHIHAT_LEVEL_SOUND;
                    msg.u.pData = pUpdtMsg;
                    pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
                    if(Context::getInstance()._itemEditSubNode && Context::getInstance()._itemEditSubNode.attribute("maxlvl"))
                    {
                      pUpdtMsg->indexList[INDEX_SOUND] = Context::getInstance()._itemEditSubNode.attribute("maxlvl").as_int();
                    }
                    else
                    {
                      pUpdtMsg->indexList[INDEX_SOUND] = HIHAT_DEFAULT_PDL_LEVEL;
                    }
                    pUpdtMsg->indexList[INDEX_SUB_ITEM] = groupId + _firstLogicalGroup;
                    if(! qsend(Context::getInstance()._configManagerQueue, msg))
                    {
                      delete pUpdtMsg;
                    }

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.remove_child(logicalGroup.xmlNode);

                    deleteSelectedGroup();

                    rebuildSelectionList();
                  }
                  else
                  {
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]] && (i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && (i_field.u8 == BTN_PUSH || i_field.u8 == BTN_MID_REPEAT || i_field.u8 == BTN_LONG_REPEAT))
                    {
                      Text* pText;
                      int32_t* pNewVal = NULL;
                      std::ostringstream ostr;
                      QMessage msg;
                      ostr.width(3);
                      pText   = static_cast<Text*>(grp.items[II_VOLUME]);
                      pNewVal = &logicalGroup.i32Values[IV_VOLUME];
                      msg.id  = MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT;

                      if(pText != NULL && pNewVal != NULL)
                      {
                        int32_t modifier = 0;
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
                        if(*pNewVal > 999)
                        {
                          *pNewVal = 999;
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
                          SUpdateMsg* pUpdtMsg = new SUpdateMsg;

                          float fValue = std::min(*pNewVal * 0.01f, 1.0f);
                          pUpdtMsg->u1.f = fValue;
                          logicalGroup.xmlNode.attribute("volume").set_value(fValue);

                          pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
                          if(Context::getInstance()._itemEditSubNode && Context::getInstance()._itemEditSubNode.attribute("maxlvl"))
                          {
                            pUpdtMsg->indexList[INDEX_SOUND] = Context::getInstance()._itemEditSubNode.attribute("maxlvl").as_int();
                          }
                          else
                          {
                            pUpdtMsg->indexList[INDEX_SOUND] = HIHAT_DEFAULT_PDL_LEVEL;
                          }
                          pUpdtMsg->indexList[INDEX_SUB_ITEM] = groupId + _firstLogicalGroup;
                          msg.u.pData = (void*)pUpdtMsg;

                          if(! qsend(Context::getInstance()._configManagerQueue, msg))
                          {
                            delete pUpdtMsg;
                          }
                        }
                      }

                      launchComm();
                    }
                  }
                }
              }
              break;
          }
        }
      }
    }

    void HiHatLvlPageState::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text(7,      y, 150,  7, false, "", 1, 0, 0, 0)); //fichier
      sGroup.items.push_back(new Text(7, y + 10,  18,  7, false, "", 1, 0, 0, 0)); //volume
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;


      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_SOUND] , index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_VOLUME], index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_SOUND]] , grp.items[II_SOUND]);
      addItem(grp.itemIndexMap[grp.items[II_VOLUME]], grp.items[II_VOLUME]);

      //et on dessine le tout
      drawItem(*grp.items[II_SOUND] , false);
      drawItem(*grp.items[II_VOLUME], false);
    }

    void HiHatLvlPageState::appendNewGroup(pugi::xml_node i_node)
    {
      std::string filePath;
      if(i_node.attribute("file"))
      {
        filePath = i_node.attribute("file").as_string();
      }

      float vol = 1.0f;
      if(i_node.attribute("volume"))
      {
        vol = i_node.attribute("volume").as_float();
      }

      SLogicalGroup logicalGroup(i_node);
      logicalGroup.i32Values.push_back((int32_t)((vol * 100.0f) + 0.5f));
      logicalGroup.strings.push_back(filePath);

      _logicalGroups.push_back(logicalGroup);
    }

    void HiHatLvlPageState::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_TITLE);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_SOUND]]);
        _selectionList.push_back(it->itemIndexMap[it->items[II_VOLUME]]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void HiHatLvlPageState::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      updateText(io_grp.itemIndexMap[io_grp.items[II_SOUND]], limitPathSize(io_logicalGrp.strings[IS_FILE], MAX_LABEL_LEN));

      std::ostringstream ostr;
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::dec << std::right << io_logicalGrp.i32Values[IV_VOLUME];
      updateText(io_grp.itemIndexMap[io_grp.items[II_VOLUME]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }
  };

} /* namespace ISM */

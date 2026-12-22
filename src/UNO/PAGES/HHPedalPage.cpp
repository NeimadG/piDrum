/*
 * ProgPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "HHPedalPage.h"

#include <ostream>
#include <sstream>
#include <iomanip>
#include <../IhmStateMachine.h>
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE 2
#define GROUP_START_Y 55
#define GROUP_SPACING 21
#define GROUP_MAX_COUNT 3
#define GROUP_FILE_MAX_LEN 25

namespace ISM
{
  namespace HHPDL
  {

    HHPedalPage::HHPedalPage(StateMachine* i_parentState):
          PageWithList("HHPedalPage", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _creatingNewSound(false)
    {
      _soundNodeNames.push_back("sound");


      _minLevel       = 0;
      _maxLevel       = 0;
      _volumeMinLevel = 0;
      _volumeMaxLevel = 0;
      _closeLevel     = 0;
      _openLevel      = 0;

      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE, new Text(43,  1,  78, 8, false,  "pedale", 1,  0,  0,  0));
      addItem(P_CLOSE_VELOCITY, new Text(15, 11,  12, 8, false,   "..", 1, 50, 50, 255));
      addItem(P_HIT_VELOCITY,   new Text(55, 11,  12, 8, false,   "v=..", 1, 50, 50, 255));

#define NOTE_INFO_Y 42
      addItem(P_ITEM_NAME,     new Text( 7, 23, 105, 16, false, Context::getInstance()._itemEditNode.attribute("name").as_string(), 2, 0, 0, 0));
      addItem(P_NEW_SOUND,     new Text( 7, NOTE_INFO_Y - 3, 10, 14, false, "+", 2, 0, 150, 0));
      addItem(P_NOTE_ID,       new Text(22, NOTE_INFO_Y,  12, 8, false, "", 1, 0, 0, 80));
      addItem(P_NOTE_NAME,     new Text(38, NOTE_INFO_Y,  75, 8, false, Context::getInstance()._itemEditNoteStrId, 1, 0, 0, 80));

      addItem(P_LABEL_MIN,     new Text( 83,  2,  78, 8, false,  "min", 1,  200, 100, 100));
      addItem(P_MIN_VELOCITY,  new Text(105,  2,  17, 7, false,  "1.2", 1,  0,  0,  0));
      addItem(P_VOL_MIN_VEL,   new Text(128,  2,  17, 7, false,  "1.2", 1,  0,  0,  0));
      addItem(P_LABEL_MIN,     new Text( 83, 11,  78, 8, false,  "max", 1,  200, 100, 100));
      addItem(P_MAX_VELOCITY,  new Text(105, 11,  17, 7, false,  "1.2", 1,  0,  0,  0));
      addItem(P_VOL_MAX_VEL,   new Text(128, 11,  17, 7, false,  "1.2", 1,  0,  0,  0));


      addItem(P_LABEL_OPEN,     new Text(118, 23,  78, 8, false, "ouv", 1,  200, 100, 100));
      addItem(P_NIV_OPEN,       new Text(123, 35,  11, 8, false,  "00", 1,  0, 0, 0));
      addItem(P_LABEL_CLOSE,    new Text(140, 23,  78, 8, false, "fer", 1,  200, 100, 100));
      addItem(P_NIV_CLOSE,      new Text(145, 35,  11, 8, false,  "00", 1,  0, 0, 0));



      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _groupSelectionList.push_back(II_FILE);
      _groupSelectionList.push_back(II_VOLUME);

      _selectionList.clear();
      _selectionList.push_back(P_ITEM_NAME);
      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_MIN_VELOCITY);
      _selectionList.push_back(P_VOL_MIN_VEL);
      _selectionList.push_back(P_MAX_VELOCITY);
      _selectionList.push_back(P_VOL_MAX_VEL);
      _selectionList.push_back(P_NIV_OPEN);
      _selectionList.push_back(P_NIV_CLOSE);

    }

    HHPedalPage::~HHPedalPage()
    {
    }

    void HHPedalPage::onPageEntry()
    {
      if(Context::getInstance()._itemEditNode)
      {
        bool newSoundValid = false;
        //cas de l'ajout d'un nouveau son
        pugi::xml_node xmlSounds = Context::getInstance()._itemEditNode.child("sounds");
        if(!xmlSounds)
        {
          xmlSounds = Context::getInstance()._itemEditNode.append_child("sounds");
        }

        if(_creatingNewSound && !Context::getInstance()._selectedFile.empty())
        {
          printf("Ajouter le son %s\n", Context::getInstance()._selectedFile.c_str());

          //creer le nouveau son
          SoundItem* pSndItem = new SoundItem;
          if(pSndItem->load(Context::getInstance()._selectedFile.c_str()))
          {
            int32_t nodeId = std::distance(Context::getInstance()._itemEditNode.child("sounds").children("sound").begin(),
                                           Context::getInstance()._itemEditNode.child("sounds").children("sound").end());
            std::ostringstream ostr;
            ostr << Context::getInstance()._itemEditNode.attribute("name").as_string() << "_" << nodeId;
            printf("Ajout d'un son avec le nom %s\n", ostr.str().c_str());
            SoundItemAutoPtr sndItemAPtr(pSndItem);
            SimpleSoundPlayer* pPlayer = new SimpleSoundPlayer(ostr.str(), sndItemAPtr, T_NORMAL, Context::getInstance()._itemEditFadeDuration);
            pPlayer->_minVelocity = 0;
            pPlayer->_maxVelocity = 255;

            if(!Context::getInstance().sendUpdtMsgPtr(MID_ADD_SOUND_HHPDL_INSTRUMENT, (void*)pPlayer,
                               Context::getInstance()._itemEditIndex))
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

        Context::getInstance()._itemEditSubNode  = Context::getInstance()._itemEditNode.child("sounds");
        Context::getInstance()._itemEditSubIndex = 0;


        updateHeader();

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
          selectItem(P_TITLE);

          Context::updateTopSelection(0);
        }


        //charger la loi de volume
        _minLevel = 0;
        _maxLevel = 0;
        _volumeMinLevel = 0;
        _volumeMaxLevel = 0;
        _closeLevel = 0;
        _openLevel  = 0;
        pugi::xml_node xmlPedalMap = Context::getInstance()._itemEditNode.child("pedalMap");
        pugi::xml_attribute xmlOpenClose = xmlPedalMap.attribute("open");

        if (xmlOpenClose)
        {
          _openLevel = xmlOpenClose.as_uint();
        }

        xmlOpenClose = xmlPedalMap.attribute("close");
        if (xmlOpenClose)
        {
          _closeLevel = xmlOpenClose.as_uint();
        }


        {
          std::ostringstream ostr("");
          ostr.width(2);
          ostr.fill(' ');
          ostr << std::hex << std::uppercase << (int32_t)_openLevel;
          updateText(P_NIV_OPEN, ostr.str());
        }
        {
          std::ostringstream ostr("");
          ostr.width(2);
          ostr.fill(' ');
          ostr << std::hex << std::uppercase << (int32_t)_closeLevel;
          updateText(P_NIV_CLOSE, ostr.str());
        }



        pugi::xml_node xmlp1 = xmlPedalMap.child("p");
        pugi::xml_node xmlp2 = xmlp1.next_sibling("p");
        if(xmlp1 && xmlp2)
        {
          _minLevel       = xmlp1.attribute("velocity").as_float();
          _volumeMinLevel = xmlp1.attribute("volume").as_float();
          _maxLevel       = xmlp2.attribute("velocity").as_float();
          _volumeMaxLevel = xmlp2.attribute("volume").as_float();

          {
            std::ostringstream ostr("");
            ostr << std::fixed << std::setprecision(1) << _minLevel;
            updateText(P_MIN_VELOCITY, ostr.str());
          }
          {
            std::ostringstream ostr("");
            ostr << std::fixed << std::setprecision(1) << _volumeMinLevel;
            updateText(P_VOL_MIN_VEL, ostr.str());
          }
          {
            std::ostringstream ostr("");
            ostr << std::fixed << std::setprecision(1) << _maxLevel;
            updateText(P_MAX_VELOCITY, ostr.str());
          }
          {
            std::ostringstream ostr("");
            ostr << std::fixed << std::setprecision(1) << _volumeMaxLevel;
            updateText(P_VOL_MAX_VEL, ostr.str());
          }
        }

        launchComm();
      }

      _selectedItem     = -1;
      _creatingNewSound = false;
      Context::getInstance()._selectedFile.clear();
    }

    void HHPedalPage::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if( i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          clearAllItems();
          Context::popSelection();
          setParentState(IhmStateMachine::ISM_KIT_PAGE);
        }
        else if(handleListScroll(i_field, P_NIV_CLOSE, P_MIN_VELOCITY) == SR_NONE && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_NOTE_NAME || _selectedItemID == P_ITEM_NAME))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_ITEM_NAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _selectedItem                            = _selectedItemID;
                Context::getInstance()._sourcePageIndex  = IhmStateMachine::ISM_HHPEDAL_PAGE;
                Context::getInstance()._renamedAttribute = Context::getInstance()._itemEditNode.attribute("name");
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
                Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_HHPEDAL_PAGE;
                clearAllItems();
                setParentState(IhmStateMachine::ISM_FILE_BROWSER);
              }
              break;

            case P_NOTE_ID:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && (i_field.u8 == BTN_PUSH || i_field.u8 == BTN_LONG_REPEAT || i_field.u8 == BTN_MID_REPEAT ))
              {
                uint8_t oldNoteId = Context::getInstance()._itemEditNoteId;
                if(i_field.index == BTN_PLUS)
                {
                  Context::getInstance()._itemEditNoteId++;
                }
                else
                {
                  Context::getInstance()._itemEditNoteId--;
                }

                std::string newNote = Context::getInstance().findNote(Context::getInstance()._itemEditNoteId);

                //noeud de la note courante
                pugi::xml_node curNoteNode = Context::getInstance().findNoteNode(Context::getInstance()._itemEditNoteStrId);

                std::string strId;
                updateNote(curNoteNode, oldNoteId, newNote, Context::getInstance()._itemEditNoteId, Context::getInstance()._itemEditIndex, strId);
                Context::getInstance()._itemEditNoteStrId = newNote;

                //MAJ noeud XML
                if(Context::getInstance()._itemEditNode && Context::getInstance()._itemEditNode.attribute("noteid"))
                {
                  Context::getInstance()._itemEditNode.attribute("noteid").set_value(Context::getInstance()._itemEditNoteStrId.c_str());
                }

                updateText(P_NOTE_NAME, newNote);
                updateText(P_NOTE_ID, strId);
                launchComm();
              }
              break;

            case P_NOTE_NAME:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
              {
                pugi::xml_node curNoteNode = Context::getInstance().findNoteNode(Context::getInstance()._itemEditNoteStrId);
                pugi::xml_node oldNode     = curNoteNode;
                uint8_t oldNoteId          = Context::getInstance()._itemEditNoteId;

                if(curNoteNode)
                {
                  printf("Noeud note trouve %s (%s)\n", curNoteNode.attribute("id").as_string(), Context::getInstance()._itemEditNoteStrId.c_str());

                  if(i_field.index == BTN_PLUS)
                  {
                    curNoteNode = curNoteNode.next_sibling("note");
                  }
                  else
                  {
                    curNoteNode = curNoteNode.previous_sibling("note");
                    if(!curNoteNode)
                    {
                      curNoteNode = *(--(Context::getInstance()._notesNode.children("note").end()));
                    }
                  }
                }
                else
                {
                  printf("Noeud note non trouve : %s\n", Context::getInstance()._itemEditNoteStrId.c_str());
                }

                if(!curNoteNode)
                {
                  curNoteNode = Context::getInstance()._notesNode.child("note");
                }
                printf("Noeud note cible %s\n", curNoteNode.attribute("id").as_string());

                if(curNoteNode && curNoteNode.attribute("id"))
                {
                  Context::getInstance()._itemEditNoteStrId = curNoteNode.attribute("id").as_string();
                  NoteList notes;
                  Context::getInstance().findNote(Context::getInstance()._itemEditNoteStrId, notes);
                  if(notes.size() != 0)
                  {
                    Context::getInstance()._itemEditNoteId = notes.front();
                  }
                  else
                  {
                    Context::getInstance()._itemEditNoteId = 0xFF;
                  }

                  std::ostringstream ostr;
                  ostr.width(2);
                  ostr.fill('0');
                  ostr << std::hex << std::uppercase << (int)Context::getInstance()._itemEditNoteId;
                  printf("Note name %02X '%s'\n", Context::getInstance()._itemEditNoteId, ostr.str().c_str());

                  std::string strId;
                  //updateNote(oldNode, oldNoteId, Context::getInstance()._itemEditNoteStrId, Context::getInstance()._itemEditNoteId, strId);
                  updateNote(oldNode, oldNoteId, Context::getInstance()._itemEditNoteStrId, Context::getInstance()._itemEditNoteId, Context::getInstance()._itemEditIndex, strId);

                  //MAJ noeud XML
                  if(Context::getInstance()._itemEditNode && Context::getInstance()._itemEditNode.attribute("noteid"))
                  {
                    Context::getInstance()._itemEditNode.attribute("noteid").set_value(Context::getInstance()._itemEditNoteStrId.c_str());
                  }

                  updateText(P_NOTE_NAME, Context::getInstance()._itemEditNoteStrId);
                  updateText(P_NOTE_ID, ostr.str());
                  launchComm();
                }
              }
              break;


            case P_NIV_OPEN:
            case P_NIV_CLOSE:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
              {
                int32_t* pNewVal = &_closeLevel;
                std::string attributeName;
                std::ostringstream ostr;
                ostr.width(2);
                ostr.fill(' ');
                int32_t maxValue = 0x7F;

                if (_selectedItemID == P_NIV_OPEN)
                {
                  pNewVal = &_openLevel;
                }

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

                ostr << std::hex << std::uppercase << *pNewVal;
                updateText(_selectedItemID, ostr.str());


                pugi::xml_node xmlPedalMap = Context::getInstance()._itemEditNode.child("pedalMap");
                pugi::xml_attribute xmlOpenClose;
                if (_selectedItemID == P_NIV_OPEN)
                {
                  xmlOpenClose = xmlPedalMap.attribute("open");
                }
                else
                {
                  xmlOpenClose = xmlPedalMap.attribute("close");
                }

                xmlPedalMap.print(std::cout);

                xmlOpenClose.set_value(*pNewVal);

                launchComm();
                updateData();
              }
              break;


              case P_MIN_VELOCITY:
              case P_VOL_MIN_VEL:
              case P_MAX_VELOCITY:
              case P_VOL_MAX_VEL:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
              {
                float* pNewVal = &_minLevel;
                std::string attributeName;
                std::ostringstream ostr;
                ostr.width(3);
                ostr.fill(' ');
                float maxValue = 9.9f;

                pugi::xml_node xmlPedalMap = Context::getInstance()._itemEditNode.child("pedalMap");

                pugi::xml_node xmlNodeMap = xmlPedalMap.child("p");

                pugi::xml_attribute xlmAttrVal;

                switch(_selectedItemID)
                {
                  case P_MIN_VELOCITY:
                    pNewVal = &_minLevel;
                    xlmAttrVal = xmlNodeMap.attribute("velocity");
                    break;
                  case P_VOL_MIN_VEL:
                    pNewVal = &_volumeMinLevel;
                    xlmAttrVal = xmlNodeMap.attribute("volume");
                    break;
                  case P_MAX_VELOCITY:
                    pNewVal = &_maxLevel;
                    xmlNodeMap = xmlNodeMap.next_sibling("p");
                    xlmAttrVal = xmlNodeMap.attribute("velocity");
                    break;
                  case P_VOL_MAX_VEL:
                    pNewVal = &_volumeMaxLevel;
                    xmlNodeMap = xmlNodeMap.next_sibling("p");
                    xlmAttrVal = xmlNodeMap.attribute("volume");
                    break;
                }

                float modifier = 0.02;
                if(i_field.u8 == BTN_PUSH)
                {
                  modifier = 0.02;
                }
                else if(i_field.u8 == BTN_MID_REPEAT)
                {
                  modifier = 0.1;
                }
                else if(i_field.u8 == BTN_LONG_REPEAT)
                {
                  modifier = 0.2;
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

                ostr << std::fixed << std::setprecision(1) << *pNewVal;
                updateText(_selectedItemID, ostr.str());

                xlmAttrVal.set_value(*pNewVal);
                xmlPedalMap.print(std::cout);

                launchComm();

                updateData();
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
                    int32_t maxValue = 0x7F;
                    QMessage msg;
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      maxValue = 999;
                      ostr.width(3);
                      pText         = static_cast<Text*>(grp.items[II_VOLUME]);
                      pNewVal       = &logicalGroup.i32Values[IV_VOLUME];
                      attributeName = "volume";
                      msg.id = MID_UPDATE_INSTRUMENT_SOUND_VOL;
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
                        SUpdateMsg* pUpdtMsg = new SUpdateMsg;

                        if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                        {
                          float fValue = std::min(*pNewVal * 0.01f, 9.99f);
                          pUpdtMsg->u1.f = fValue;
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(fValue);
                        }

                        pUpdtMsg->indexList[INDEX_ITEM]     = Context::getInstance()._itemEditIndex;
                        pUpdtMsg->indexList[INDEX_SUB_ITEM] = groupId + _firstLogicalGroup;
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
                        Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_HHPEDAL_PAGE;
                        clearAllItems();
                        setParentState(IhmStateMachine::ISM_FILE_BROWSER);
                        launchComm();
                      }
                    }
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    int32_t selSound = groupId + _firstLogicalGroup;
                    printf("suppression du son %d\n", selSound);

                    Context::getInstance().sendUpdtMsgFloat(MID_DELETE_SOUND_SIMPLE_INSTRUMENT, 0.0f, Context::getInstance()._itemEditIndex, 0, selSound);

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.remove_child(logicalGroup.xmlNode);

                    deleteSelectedGroup();

                    rebuildSelectionList();

                    selectItem(NO_SELECTION);


                    if(groupId == 0)
                    {
                      if(_logicalGroups.size() != 0)
                      {
                        printf("Sel 0\n");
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

    void HHPedalPage::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 7,      y, 150,  8, false, "", 1, 0, 0, 0)); //chemin
      sGroup.items.push_back(new Text(7, y + 11,  20,  7, false, "", 1, 0, 0, 0)); //volume
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;


      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_FILE],   index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_VOLUME], index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_FILE]],   grp.items[II_FILE]);
      addItem(grp.itemIndexMap[grp.items[II_VOLUME]], grp.items[II_VOLUME]);

      //et on dessine le tout
      drawItem(*grp.items[II_FILE],   false);
      drawItem(*grp.items[II_VOLUME], false);
    }

    void HHPedalPage::appendNewGroup(pugi::xml_node i_node)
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

    void HHPedalPage::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_ITEM_NAME);
      _selectionList.push_back(P_NEW_SOUND);
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_NIV_OPEN);
      _selectionList.push_back(P_NIV_CLOSE);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_FILE]]);
        _selectionList.push_back(it->itemIndexMap[it->items[II_VOLUME]]);
      }

      _selectionList.push_back(P_MIN_VELOCITY);
      _selectionList.push_back(P_VOL_MIN_VEL);
      _selectionList.push_back(P_MAX_VELOCITY);
      _selectionList.push_back(P_VOL_MAX_VEL);

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void HHPedalPage::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      std::string dispPath = io_logicalGrp.strings[IS_FILE];
      if(dispPath.find(SOUNDS_BASE_DIR) == 0)
      {
        dispPath = dispPath.substr(strlen(SOUNDS_BASE_DIR));
      }
      updateText(io_grp.itemIndexMap[io_grp.items[II_FILE]], limitPathSize(dispPath, GROUP_FILE_MAX_LEN));

      std::ostringstream ostr;
      ostr.width(2);
      ostr.fill('0');

      ostr.str("");
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::dec << std::right << io_logicalGrp.i32Values[IV_VOLUME];
      updateText(io_grp.itemIndexMap[io_grp.items[II_VOLUME]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }

    void HHPedalPage::updateHeader()
    {
      if(Context::getInstance()._itemEditNode)
      {
        Context::getInstance()._itemEditNoteStrId = Context::getInstance()._itemEditNode.attribute("noteid").as_string();
        NoteList notes;
        Context::getInstance().findNote(Context::getInstance()._itemEditNoteStrId, notes);
        if(notes.size() != 0)
        {
          Context::getInstance()._itemEditNoteId = notes.front();
        }
        else
        {
          Context::getInstance()._itemEditNoteId = 0xFF;
        }

        if(Context::getInstance()._itemEditNode && Context::getInstance()._itemEditNode.attribute("fade_duration"))
        {
          Context::getInstance()._itemEditFadeDuration = Context::getInstance()._itemEditNode.attribute("fade_duration").as_float();
        }
        else
        {
          Context::getInstance()._itemEditFadeDuration = 0.0f;
        }

        std::ostringstream ostrNoteCode;
        ostrNoteCode.width(2);
        ostrNoteCode.fill('0');

        updateText(P_ITEM_NAME, Context::getInstance()._itemEditNode.attribute("name").as_string());

        ostrNoteCode << std::hex << std::uppercase << (int)Context::getInstance()._itemEditNoteId;
        updateText(P_NOTE_ID, ostrNoteCode.str());

        updateText(P_NOTE_NAME, Context::getInstance()._itemEditNoteStrId);
        updateText(P_CLOSE_VELOCITY, "..");
        updateText(P_HIT_VELOCITY, "v=..");
      }
    }

    bool HHPedalPage::setNewSound(uint32_t i_nodeId, SLogicalGroup& i_loGrp)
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
        ostr << Context::getInstance()._itemEditNode.attribute("name").as_string() << "_" << i_nodeId;
        SoundItemAutoPtr sndItemAPtr(pSndItem);
        SimpleSoundPlayer* pPlayer = new SimpleSoundPlayer(ostr.str(), sndItemAPtr, T_NORMAL, Context::getInstance()._itemEditFadeDuration);
        pPlayer->_minVelocity = 0;
        pPlayer->_maxVelocity = 255;

        if(!Context::getInstance().sendUpdtMsgPtr(MID_UPDATE_SOUND_SIMPLE_INSTRUMENT, (void*)pPlayer, Context::getInstance()._itemEditIndex, 0, i_nodeId))
        {
          delete pSndItem;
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

    void HHPedalPage::handleMessage(const QMessage& i_qm)
    {
      if(i_qm.id == MID_HHPDL_MOVE_SPEED)
      {
        std::ostringstream ostr;

        //velocity
        ostr.fill(' ');
        ostr << "";
        ostr << std::fixed << std::setw( 1 ) << std::setprecision( 2 ) << i_qm.u.f;

        updateText(P_CLOSE_VELOCITY, ostr.str().c_str());
      }
      else if(i_qm.id == MID_MIDI_CMD)
      {
        char* pCmd = (char*)i_qm.u.pData;

        if((((pCmd[1] & 0xF0) == 0x90) || ((pCmd[1] & 0xF0) == 0xB0)) && (Context::getInstance()._itemEditNoteId == (int)pCmd[2]))
        {
          std::ostringstream ostr;

          //velocity
          ostr.width(2);
          ostr.fill('0');
          ostr << "v=";
          ostr << std::hex << std::uppercase << (int)pCmd[3];
          updateText(P_HIT_VELOCITY, ostr.str().c_str());
        }
      }

      launchComm();
    }

    void HHPedalPage::updateData()
    {
      QMessage msg;
      SUpdateMsg* pUpdtMsg = new SUpdateMsg;

      msg.id = MID_UPDATE_HH_PEDAL_INTRUMENT;


      pUpdtMsg->indexList[INDEX_ITEM]     = Context::getInstance()._itemEditIndex;
      pUpdtMsg->floatVect.push_back(_closeLevel);
      pUpdtMsg->floatVect.push_back(_openLevel);
      pUpdtMsg->floatVect.push_back(_minLevel);
      pUpdtMsg->floatVect.push_back(_volumeMinLevel);
      pUpdtMsg->floatVect.push_back(_maxLevel);
      pUpdtMsg->floatVect.push_back(_volumeMaxLevel);

      msg.u.pData = (void*)pUpdtMsg;


      if(! qsend(Context::getInstance()._configManagerQueue, msg))
      {
        delete pUpdtMsg;
      }

    }
  }

} /* namespace ISM */

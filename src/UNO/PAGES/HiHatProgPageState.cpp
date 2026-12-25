/*
 * ProgPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "HiHatProgPageState.h"
#include "../../Context.h"
#include "../../utils.h"


#define GROUP_SIZE 2
#define GROUP_START_Y 66
#define GROUP_SPACING 10
#define GROUP_MAX_COUNT 6

namespace ISM
{
  namespace HHPROG
  {

    HiHatProgPageState::HiHatProgPageState(StateMachine* i_parentState):
          PageWithList("HiHatProgPageState", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _noteLevelId(0xFF),
          _newMaxLevel(0),
          _autoLevelIndex(-1),
          _autolevelThreshold(0),
          _autolevelEnabled(false)
    {
      _soundNodeNames.push_back("level");

      _commonItemsSelection.push_back(CI_HEADER);


      addItem(P_TITLE,           new Text( 15,  1,  63, 8, false,  "Charleston", 1,   0,   0,   0));
      addItem(P_AUTOLEVEL,       new Text( 95,  2,  30, 8, false,       "NA: 0", 1, 0, 0, 0));

      addItem(P_AUTOLEVEL_VALUE, new Text(127,  2,  17, 8, false,       "<--", 1, 130, 130, 130));


      //pour gagner de la place, reduire un peu les zones de selection de ces elements (en bas)
      _allItemsMap[P_AUTOLEVEL]->setSelectionArea(_allItemsMap[P_AUTOLEVEL]->getSelX(),
                                                  _allItemsMap[P_AUTOLEVEL]->getSelY(),
                                                  _allItemsMap[P_AUTOLEVEL]->getSelWidth(),
                                                  _allItemsMap[P_AUTOLEVEL]->getSelHeight() - 1);
      _allItemsMap[P_AUTOLEVEL_VALUE]->setSelectionArea(_allItemsMap[P_AUTOLEVEL_VALUE]->getSelX(),
                                                        _allItemsMap[P_AUTOLEVEL_VALUE]->getSelY(),
                                                        _allItemsMap[P_AUTOLEVEL_VALUE]->getSelWidth(),
                                                        _allItemsMap[P_AUTOLEVEL_VALUE]->getSelHeight() - 1);

      addItem(P_HIT_VELOCITY,    new Text( 15, 11,  12, 8, false,   "..", 1, 50, 50, 255));
      addItem(P_HIT_NOTE_ID,     new Text( 42, 11,  12, 8, false,   "..", 1, 50, 50, 255));
      addItem(P_HIT_NOTE_NAME,   new Text (71, 11,  12, 8, false,   "hit note", 1, 50, 50, 255));

#define NOTE_INFO_Y 42
      addItem(P_ITEM_NAME,        new Text(  3, 23, 153, 16, false, Context::getInstance()._itemEditNode.attribute("name").as_string(), 2, 0, 0, 0));
      addItem(P_NEW_SOUND,        new Text(  7, NOTE_INFO_Y -  3, 10, 14, false,  "+", 2, 0, 150, 0));
      addItem(P_NEW_SOUND_MAXLVL, new Text(  7, NOTE_INFO_Y + 12, 12,  8, false, "00", 1, 0, 150, 0));
      addItem(P_VOLUME_LAW,       new Text( 25, NOTE_INFO_Y,      12,  8, false, "LV", 1, 0, 150, 0));
      addItem(P_NOTE_ID,          new Text( 45, NOTE_INFO_Y,      12,  8, false,   "", 1, 0, 0, 0));
      addItem(P_NOTE_NAME,        new Text( 65, NOTE_INFO_Y,      95,  8, false,   "", 1, 0, 0, 0));
      addItem(P_NOTE_LEVEL_ID,    new Text( 45, NOTE_INFO_Y + 12, 12,  8, false,   "", 1, 0, 0, 0));
      addItem(P_NOTE_LEVEL_NAME,  new Text( 65, NOTE_INFO_Y + 12, 95,  8, false,   "", 1, 0, 0, 0));

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      _allItemsMap[P_NEW_SOUND_MAXLVL]->setSelectionArea(_allItemsMap[P_NEW_SOUND_MAXLVL]->getSelX(),
                                                         _allItemsMap[P_NEW_SOUND_MAXLVL]->getSelY() - 13,
                                                         _allItemsMap[P_NEW_SOUND_MAXLVL]->getSelWidth(),
                                                         _allItemsMap[P_NEW_SOUND_MAXLVL]->getSelHeight() + 13);


      _groupSelectionList.push_back(II_MAX_LEVEL);
      _groupSelectionList.push_back(II_VOLUME);


      _selectionList.push_back(P_AUTOLEVEL);
      _selectionList.push_back(P_AUTOLEVEL_VALUE);
      _selectionList.push_back(P_ITEM_NAME);
      _selectionList.push_back(P_VOLUME_LAW);
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_NOTE_LEVEL_ID);
      _selectionList.push_back(P_NOTE_LEVEL_NAME);
    }

    HiHatProgPageState::~HiHatProgPageState()
    {
    }

    void HiHatProgPageState::onPageEntry()
    {
      if(Context::getInstance()._itemEditNode)
      {
        Context::getInstance()._itemEditSubNode  = Context::getInstance()._itemEditNode.child("cymbals");
        Context::getInstance()._itemEditSubIndex = 0;

        updateHeader();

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
            selectItem(P_TITLE);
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

        launchComm();
      }

      _selectedItem = -1;
      Context::getInstance()._selectedFile.clear();
    }

    void HiHatProgPageState::updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, std::string& o_strId, bool i_reassignPdlId)
    {
      std::ostringstream ostr;
      ostr.width(2);
      ostr.fill('0');
      ostr << std::hex << std::uppercase << (int)i_newNoteId;
      o_strId = ostr.str();

      //si code de note non trouvé
      if(i_newNoteName.length() == 0)
      {
        //si code de note non trouvé
        i_newNoteName = "note_" + o_strId;

        QMessage msg;
        msg.id = MID_DELETE_ITEM_NOTE_MAPPING;
        SUpdateMsg* pUpdtMsg = new SUpdateMsg;
        pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
        msg.u.pData = pUpdtMsg;

        //si on quitte une note definie
        if(i_oldNoteNode)
        {
          Context::getInstance().findNote(i_oldNoteNode.attribute("id").as_string(), pUpdtMsg->noteList);
        }
        else
        {
          //si la note source etait une note automatique
          pUpdtMsg->noteList.push_back(i_oldNoteId);
        }
        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
        }

        //on va vers une note automatique

        msg.id = MID_ADD_ITEM_NOTE_MAPPING;
        pUpdtMsg = new SUpdateMsg;
        pUpdtMsg->noteList.push_back(i_newNoteId);
        pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
        msg.u.pData = pUpdtMsg;
        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
        }
        printf("ajouter mapping index %d sur %d note(s)\n", pUpdtMsg->indexList[INDEX_ITEM], uint32_t(pUpdtMsg->noteList.size()));

        if(!i_reassignPdlId)
        {
          msg.id = MID_REASSIGN_HIHAT_CYMBAL_NOTE_MAPPING;
          pUpdtMsg = new SUpdateMsg;
          pUpdtMsg->noteList.push_back(i_newNoteId);
          pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
          msg.u.pData = pUpdtMsg;
          if(! qsend(Context::getInstance()._configManagerQueue, msg))
          {
            delete pUpdtMsg;
          }
        }
      }
      else
      {
        QMessage msg;
        msg.id = MID_DELETE_ITEM_NOTE_MAPPING;
        SUpdateMsg* pUpdtMsg = new SUpdateMsg;
        pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
        msg.u.pData = pUpdtMsg;

        //si on quitte une note definie
        if(i_oldNoteNode)
        {
          Context::getInstance().findNote(i_oldNoteNode.attribute("id").as_string(), pUpdtMsg->noteList);
        }
        else
        {
          //si on quitte une note automatique
          pUpdtMsg->noteList.push_back(i_oldNoteId);
        }
        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
        }

        //on va vers une note definie

        msg.id = MID_ADD_ITEM_NOTE_MAPPING;
        pUpdtMsg = new SUpdateMsg;
        Context::getInstance().findNote(i_newNoteName, pUpdtMsg->noteList);
        pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
        msg.u.pData = pUpdtMsg;
        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
        }
        printf("ajouter mapping index %d sur %d note(s)\n", pUpdtMsg->indexList[INDEX_ITEM], uint32_t(pUpdtMsg->noteList.size()));

        if(!i_reassignPdlId)
        {
          msg.id = MID_REASSIGN_HIHAT_CYMBAL_NOTE_MAPPING;
          pUpdtMsg = new SUpdateMsg;
          Context::getInstance().findNote(i_newNoteName, pUpdtMsg->noteList);
          pUpdtMsg->indexList[INDEX_ITEM] = Context::getInstance()._itemEditIndex;
          msg.u.pData = pUpdtMsg;
          if(! qsend(Context::getInstance()._configManagerQueue, msg))
          {
            delete pUpdtMsg;
          }
        }
      }

      //il faut peut etre MAJ la pedale
      if(i_reassignPdlId)
      {
        printf("Nouvelle note pedale %02X\n", i_newNoteId);
        QMessage msg;
        msg.id = MID_REASSIGN_HIHAT_LEVEL_ID;
        SUpdateMsg* pUpdtMsg = new SUpdateMsg;
        pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
        pUpdtMsg->u1.ui32    = i_newNoteId;
        msg.u.pData          = pUpdtMsg;

        if(! qsend(Context::getInstance()._configManagerQueue, msg))
        {
          delete pUpdtMsg;
        }
      }

    }

    bool HiHatProgPageState::isLevelValueInUse(uint8_t i_newLevel)
    {
      bool found = false;
      for(LogicalGroups::iterator it = _logicalGroups.begin() ; it != _logicalGroups.end() ; ++it)
      {
        if(it->i32Values[IV_MAX_LEVEL] == i_newLevel)
        {
          found = true;
        }
      }
      return found;
    }

    void HiHatProgPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if( i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          clearAllItems();
          Context::popSelection();
          setParentState(IhmStateMachine::ISM_KIT_PAGE);
        }
        else if(handleListScroll(i_field, P_NOTE_LEVEL_NAME, P_AUTOLEVEL) == SR_NONE && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_NOTE_LEVEL_NAME || _selectedItemID == P_AUTOLEVEL))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_AUTOLEVEL:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
              {
                if(i_field.index == BTN_PLUS)
                {
                  if(_autoLevelIndex == (int32_t)_logicalGroups.size() - 1)
                  {
                    _autoLevelIndex = 0;
                  }
                  else
                  {
                    _autoLevelIndex++;
                  }
                }
                else
                {
                  if(_autoLevelIndex == 0)
                  {
                    _autoLevelIndex = (int32_t)_logicalGroups.size() - 1;
                  }
                  else
                  {
                    _autoLevelIndex--;
                  }
                }
                updateAutolevel();
              }
              break;

            case P_AUTOLEVEL_VALUE:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && (i_field.u8 == BTN_PUSH || i_field.u8 == BTN_MID_REPEAT || i_field.u8 == BTN_LONG_REPEAT))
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

                if(modifier < 0 && _autolevelThreshold < -modifier)
                {
                  _autolevelThreshold = 0x7F;
                }
                else if(modifier >= 0 && (0x7F - _autolevelThreshold) < modifier)
                {
                  _autolevelThreshold = 0x00;
                }
                else
                {
                  _autolevelThreshold += modifier;
                }

                _autolevelEnabled = true;

                updateAutolevel();
              }
              else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _autolevelEnabled = !_autolevelEnabled;

                updateAutolevel();
              }
              break;

            case P_ITEM_NAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _selectedItem = _selectedItemID;
                Context::getInstance()._sourcePageIndex  = IhmStateMachine::ISM_HIHAT_PROG_PAGE;
                Context::getInstance()._renamedAttribute = Context::getInstance()._itemEditNode.attribute("name");
                Context::getInstance()._renameString     = Context::getInstance()._renamedAttribute.as_string();

                clearAllItems();
                setParentState(IhmStateMachine::ISM_RENAME_PAGE);
              }
              break;

            case P_VOLUME_LAW:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_HIHAT_PROG_PAGE;
                clearAllItems();
                setParentState(IhmStateMachine::ISM_VOLLAW_PAGE);
              }
              break;

            case P_NOTE_ID:
            case P_NOTE_LEVEL_ID:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && (i_field.u8 == BTN_PUSH || i_field.u8 == BTN_LONG_REPEAT || i_field.u8 == BTN_MID_REPEAT ))
              {
                uint8_t* pNoteId    = &Context::getInstance()._itemEditNoteId;
                uint32_t nameItemId = P_NOTE_NAME;
                std::string attributeName = "hitnoteid";
                std::string* pNoteString = &Context::getInstance()._itemEditNoteStrId;
                if(_selectedItemID == P_NOTE_LEVEL_ID)
                {
                  pNoteId       = &_noteLevelId;
                  nameItemId    = P_NOTE_LEVEL_NAME;
                  pNoteString   = &_noteLevelName;
                  attributeName = "levelnoteid";
                }

                uint8_t oldNoteId = *pNoteId;

                if(i_field.index == BTN_PLUS)
                {
                  (*pNoteId)++;
                }
                else
                {
                  (*pNoteId)--;
                }

                std::string newNote = Context::getInstance().findNote(*pNoteId);

                //noeud de la note courante
                pugi::xml_node curNoteNode = Context::getInstance().findNoteNode(*pNoteString);

                std::ostringstream ostr;
                ostr.width(2);
                ostr.fill('0');
                ostr << std::hex << std::uppercase << (int)(*pNoteId);

                printf("Note id %02X '%s'\n", (*pNoteId), ostr.str().c_str());

                std::string strId;
                updateNote(curNoteNode, oldNoteId, newNote, *pNoteId, strId, _selectedItemID == P_NOTE_LEVEL_ID);
                *pNoteString = newNote;

                //MAJ noeud XML
                if(Context::getInstance()._itemEditNode
                    && Context::getInstance()._itemEditNode.child("cymbals")
                    && Context::getInstance()._itemEditNode.child("cymbals").attribute(attributeName.c_str()))
                {
                  Context::getInstance()._itemEditNode.child("cymbals").attribute(attributeName.c_str()).set_value(newNote.c_str());
                }

                updateText(nameItemId, newNote);
                updateText(_selectedItemID, ostr.str());
                launchComm();
              }
              break;

            case P_NOTE_NAME:
            case P_NOTE_LEVEL_NAME:
              if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
              {
                std::string* pNoteName;
                uint8_t* pNoteId;
                uint32_t noteIdItem;
                std::string attributeName;
                if(_selectedItemID == P_NOTE_NAME)
                {
                  pNoteName  = &Context::getInstance()._itemEditNoteStrId;
                  pNoteId    = &Context::getInstance()._itemEditNoteId;
                  noteIdItem = P_NOTE_ID;
                  attributeName = "hitnoteid";
                }
                else
                {
                  pNoteName = &_noteLevelName;
                  pNoteId   = &_noteLevelId;
                  noteIdItem = P_NOTE_LEVEL_ID;
                  attributeName = "levelnoteid";
                }
                pugi::xml_node curNoteNode = Context::getInstance().findNoteNode(*pNoteName);
                pugi::xml_node oldNode     = curNoteNode;
                uint8_t oldNoteId          = *pNoteId;

                if(curNoteNode)
                {
                  printf("Noeud note trouve %s (%s)\n", curNoteNode.attribute("id").as_string(), pNoteName->c_str());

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
                  printf("Noeud note non trouve : %s\n", pNoteName->c_str());
                }

                if(!curNoteNode)
                {
                  curNoteNode = Context::getInstance()._notesNode.child("note");
                }
                printf("Noeud note cible %s\n", curNoteNode.attribute("id").as_string());

                if(curNoteNode && curNoteNode.attribute("id"))
                {
                  *pNoteName = curNoteNode.attribute("id").as_string();
                  NoteList notes;
                  Context::getInstance().findNote(*pNoteName, notes);
                  if(notes.size() != 0)
                  {
                    *pNoteId = notes.front();
                  }
                  else
                  {
                    *pNoteId = 0xFF;
                  }

                  std::ostringstream ostr;
                  ostr.width(2);
                  ostr.fill('0');
                  ostr << std::hex << std::uppercase << (int)(*pNoteId);
                  printf("Note name %02X '%s'\n", *pNoteId, ostr.str().c_str());

                  std::string strId;
                  updateNote(oldNode, oldNoteId, *pNoteName, *pNoteId, strId, _selectedItemID == P_NOTE_LEVEL_NAME);

                  //MAJ noeud XML
                  if(Context::getInstance()._itemEditNode
                      && Context::getInstance()._itemEditNode.child("cymbals")
                      && Context::getInstance()._itemEditNode.child("cymbals").attribute(attributeName.c_str()))
                  {
                    Context::getInstance()._itemEditNode.child("cymbals").attribute(attributeName.c_str()).set_value(pNoteName->c_str());
                  }

                  updateText(_selectedItemID, *pNoteName);
                  updateText(noteIdItem, ostr.str());
                  launchComm();
                }
              }
              break;

            case P_NEW_SOUND_MAXLVL:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                if(isLevelValueInUse(_newMaxLevel) == false)
                {
                  pugi::xml_node n1 = Context::getInstance()._itemEditSubNode.child("level");
                  pugi::xml_node n2 = n1.next_sibling("level");
                  pugi::xml_node insertedNode;

                  uint8_t max1 = 255;
                  if(n1 && n1.attribute("maxlvl"))
                  {
                    max1 = n1.attribute("maxlvl").as_int();
                  }
                  uint8_t max2 = 255;
                  if(n2 && n2.attribute("maxlvl"))
                  {
                    max2 = n2.attribute("maxlvl").as_int();
                  }

                  if(!n1 && !n2)
                  {
                    insertedNode = Context::getInstance()._itemEditSubNode.append_child("level");
                  }
                  else
                  {
                    if(n1 && n2)
                    {
                      if(_newMaxLevel < max1)
                      {
                        insertedNode = Context::getInstance()._itemEditSubNode.insert_child_before("level", n1);
                      }
                      else
                      {
                        //boucler pour trouver la position
                        bool done = false;
                        while(!done && n1 && n2)
                        {
                          max1 = 255;
                          if(n1 && n1.attribute("maxlvl"))
                          {
                            max1 = n1.attribute("maxlvl").as_int();
                          }
                          max2 = 255;
                          if(n2 && n2.attribute("maxlvl"))
                          {
                            max2 = n2.attribute("maxlvl").as_int();
                          }

                          if(_newMaxLevel > max1 && _newMaxLevel < max2)
                          {
                            done = true;
                            insertedNode = Context::getInstance()._itemEditSubNode.insert_child_before("level", n2);
                          }

                          n1 = n2;
                          n2 = n2.next_sibling("level");
                        }

                        //il ne reste plus que n1 (le dernier) et on doit etre apres
                        if(!done)
                        {
                          insertedNode = Context::getInstance()._itemEditSubNode.append_child("level");
                        }
                      }
                    }
                    else if (n1)
                    {
                      //que n1
                      if(_newMaxLevel < max1)
                      {
                        insertedNode = Context::getInstance()._itemEditSubNode.insert_child_before("level", n1);
                      }
                      else
                      {
                        insertedNode = Context::getInstance()._itemEditSubNode.insert_child_after("level", n1);
                      }
                    }
                    else
                    {
                      //que n2
                      if(_newMaxLevel < max2)
                      {
                        insertedNode = Context::getInstance()._itemEditSubNode.insert_child_before("level", n2);
                      }
                      else
                      {
                        insertedNode = Context::getInstance()._itemEditSubNode.insert_child_after("level", n2);
                      }
                    }
                  }

                  if(insertedNode)
                  {
                    insertedNode.append_attribute("maxlvl").set_value(_newMaxLevel);
                    insertedNode.append_attribute("volume").set_value(1.0f);

                    QMessage msg;
                    msg.id = MID_ADD_HIHAT_EMPTY_LEVEL;
                    SUpdateMsg* pUpdtMsg = new SUpdateMsg;

                    pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
                    pUpdtMsg->indexList[INDEX_SOUND] = _newMaxLevel;

                    msg.u.pData = (void*)pUpdtMsg;

                    if(! qsend(Context::getInstance()._configManagerQueue, msg))
                    {
                      delete pUpdtMsg;
                    }

                    _selectedItem = -1;
                    Context::getInstance()._itemEditSubNode  = insertedNode;
                    Context::getInstance()._itemEditSubIndex = 0; //voir s'il faut en faire quelque chose
                    Context::pushSelection(0);
                    clearAllItems();
                    setParentState(IhmStateMachine::ISM_HIHAT_LEVEL_PROG_PAGE);
                    launchComm();
                  }
                }
              }
              else if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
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

                uint8_t newLevel = _newMaxLevel;
                if(modifier < 0 && newLevel < -modifier)
                {
                  newLevel = 255;
                }
                else if(modifier >= 0 && (255 - newLevel) < modifier)
                {
                  newLevel = 0;
                }
                else
                {
                  newLevel += modifier;
                }

                bool doUpdate = false;
                if(isLevelValueInUse(newLevel))
                {
                  uint8_t testVal  = newLevel;
                  if(i_field.index == BTN_MINUS)
                  {
                    if(testVal == 0)
                    {
                      testVal = 255;
                    }
                    else
                    {
                      testVal--;
                    }
                  }
                  else
                  {
                    if(testVal == 255)
                    {
                      testVal = 0;
                    }
                    else
                    {
                      testVal++;
                    }
                  }

                  bool done = false;
                  while(!done && testVal != newLevel)
                  {
                    if(isLevelValueInUse(testVal) == false)
                    {
                      done = true;
                    }
                    else
                    {
                      if(i_field.index == BTN_MINUS)
                      {
                        if(testVal == 0)
                        {
                          testVal = 255;
                        }
                        else
                        {
                          testVal--;
                        }
                      }
                      else
                      {
                        if(testVal == 255)
                        {
                          testVal = 0;
                        }
                        else
                        {
                          testVal++;
                        }
                      }
                    }
                  }

                  doUpdate     = done;
                  _newMaxLevel = testVal;
                }
                else
                {
                  doUpdate     = true;
                  _newMaxLevel = newLevel;
                }

                if(doUpdate == true)
                {
                  std::ostringstream ostr;
                  ostr.width(2);
                  ostr.fill('0');
                  ostr << std::hex << std::uppercase << (int)_newMaxLevel;
                  updateText(_selectedItemID, ostr.str());
                }
              }
              launchComm();

              break;

            default:
              if(_selectedItemID >= P_FIRST_GROUP_ITEM)
              {
                int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

                if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
                {
                  SGroup& grp = _groups[groupId];
                  SLogicalGroup& logicalGroup = *grp.pLogicalGroup;
                  if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && (i_field.u8 == BTN_PUSH || i_field.u8 == BTN_MID_REPEAT || i_field.u8 == BTN_LONG_REPEAT))
                  {
                    Text* pText;
                    int32_t* pNewVal = NULL;
                    int32_t  oldValue = logicalGroup.i32Values[IV_MAX_LEVEL];
                    std::string attributeName;
                    std::ostringstream ostr;
                    int32_t maxValue = 255;
                    int32_t minValue = 0;
                    QMessage msg;
                    msg.id = MID_NONE;
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_MAX_LEVEL]])
                    {
                      ostr.width(2);
                      ostr.fill('0');
                      ostr << std::hex << std::uppercase;
                      pText         = static_cast<Text*>(grp.items[II_MAX_LEVEL]);
                      pNewVal       = &logicalGroup.i32Values[IV_MAX_LEVEL];
                      attributeName = "maxlvl";
                      msg.id = MID_CHANGE_HIHAT_LEVEL_VALUE;
                    }
                    else if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      maxValue = 999;
                      ostr.width(3);
                      pText         = static_cast<Text*>(grp.items[II_VOLUME]);
                      pNewVal       = &logicalGroup.i32Values[IV_VOLUME];
                      attributeName = "volume";
                      msg.id = MID_UPDATE_HIHAT_LEVEL_VOLUME;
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

                      if(_selectedItemID == grp.itemIndexMap[grp.items[II_MAX_LEVEL]])
                      {
                        uint32_t logicalGroupIndex = (&logicalGroup - &_logicalGroups[0]);

                        if(i_field.index == BTN_MINUS)
                        {
                          if(logicalGroupIndex != 0)
                          {
                            minValue = _logicalGroups[logicalGroupIndex - 1].i32Values[IV_MAX_LEVEL] + 1;
                          }
                        }
                        else
                        {
                          if(logicalGroupIndex != _logicalGroups.size() - 1)
                          {
                            maxValue = _logicalGroups[logicalGroupIndex + 1].i32Values[IV_MAX_LEVEL] - 1;
                          }
                        }
                      }

                      *pNewVal += modifier;
                      if(*pNewVal > maxValue)
                      {
                        *pNewVal = maxValue;
                      }
                      else if(*pNewVal < minValue)
                      {
                        *pNewVal = minValue;
                      }

                      ostr << *pNewVal;
                      updateText(*pText, ostr.str());

                      //mise a jour de l'attribut XML
                      if(logicalGroup.xmlNode)
                      {
                        SUpdateMsg* pUpdtMsg = new SUpdateMsg;

                        if(_selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                        {
                          float fValue = *pNewVal * 0.01f;
                          pUpdtMsg->u1.f = fValue;
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(fValue);
                        }
                        else
                        {
                          ostr.str("");
                          ostr << "0x" << *pNewVal;
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(ostr.str().c_str());
                          pUpdtMsg->u1.i32 = *pNewVal;

                          //LOG("nouveau niveau %d %d = %d\n", Context::getInstance()._itemEditIndex, groupId + _firstLogicalGroup, *pNewVal);
                        }

                        pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
                        pUpdtMsg->indexList[INDEX_SOUND] = oldValue;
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
                    if(_selectedItemID == grp.itemIndexMap[grp.items[II_MAX_LEVEL]] || _selectedItemID == grp.itemIndexMap[grp.items[II_VOLUME]])
                    {
                      _selectedItem = _selectedItemID;
                      Context::updateTopSelection(_selectedItem);
                      Context::getInstance()._itemEditSubNode  = grp.pLogicalGroup->xmlNode;
                      Context::getInstance()._itemEditSubIndex = groupId + _firstLogicalGroup;
                      clearAllItems();
                      Context::pushSelection(0);
                      setParentState(IhmStateMachine::ISM_HIHAT_LEVEL_PROG_PAGE);
                      launchComm();
                    }
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    QMessage msg;
                    SUpdateMsg* pUpdtMsg = new SUpdateMsg;
                    msg.id = MID_DELETE_HHIHAT_LEVEL_GROUP;
                    msg.u.pData = pUpdtMsg;
                    pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;
                    pUpdtMsg->indexList[INDEX_SOUND] = logicalGroup.i32Values[IV_MAX_LEVEL];

                    if(! qsend(Context::getInstance()._configManagerQueue, msg))
                    {
                      delete pUpdtMsg;
                    }

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.remove_child(logicalGroup.xmlNode);

                    deleteSelectedGroup();

                    rebuildSelectionList();

                    updateAutolevel();
                  }
                }
              }
              break;
          }
        }
      }
    }

    void HiHatProgPageState::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 7, y,  12,  7, false, "", 1, 0, 0, 0)); //maxLvl
      sGroup.items.push_back(new Text(22, y,  20,  7, false, "", 1, 0, 0, 0)); //volume
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;


      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_MAX_LEVEL], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_VOLUME],    index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[II_MAX_LEVEL]], grp.items[II_MAX_LEVEL]);
      addItem(grp.itemIndexMap[grp.items[II_VOLUME]],    grp.items[II_VOLUME]);

      //et on dessine le tout
      drawItem(*grp.items[II_MAX_LEVEL], false);
      drawItem(*grp.items[II_VOLUME],    false);
    }

    void HiHatProgPageState::appendNewGroup(pugi::xml_node i_node)
    {
      uint32_t maxLvl = HIHAT_DEFAULT_PDL_LEVEL;
      if(i_node.attribute("maxlvl"))
      {
        maxLvl = i_node.attribute("maxlvl").as_uint();
      }

      float vol = 1.0f;
      if(i_node.attribute("volume"))
      {
        vol = i_node.attribute("volume").as_float();
      }

      SLogicalGroup logicalGroup(i_node);
      logicalGroup.i32Values.push_back(maxLvl);
      logicalGroup.i32Values.push_back((int32_t)((vol * 100.0f) + 0.5f));

      _logicalGroups.push_back(logicalGroup);
    }

    void HiHatProgPageState::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_AUTOLEVEL);
      _selectionList.push_back(P_AUTOLEVEL_VALUE);
      _selectionList.push_back(P_ITEM_NAME);
      _selectionList.push_back(P_NEW_SOUND_MAXLVL);
      _selectionList.push_back(P_VOLUME_LAW);
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_NOTE_LEVEL_ID);
      _selectionList.push_back(P_NOTE_LEVEL_NAME);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_MAX_LEVEL]]);
        _selectionList.push_back(it->itemIndexMap[it->items[II_VOLUME]]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void HiHatProgPageState::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      std::ostringstream ostr;
      ostr.width(2);
      ostr.fill('0');
      ostr << std::hex << std::uppercase << std::right << io_logicalGrp.i32Values[IV_MAX_LEVEL];
      updateText(io_grp.itemIndexMap[io_grp.items[II_MAX_LEVEL]],  ostr.str());

      ostr.str("");
      ostr.width(3);
      ostr.fill(' ');
      ostr << std::dec << std::right << io_logicalGrp.i32Values[IV_VOLUME];
      updateText(io_grp.itemIndexMap[io_grp.items[II_VOLUME]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }

    void HiHatProgPageState::updateAutolevel()
    {
      pugi::xml_node cymbals = Context::getInstance()._itemEditNode.child("cymbals");

      if(cymbals)
      {
        cymbals.attribute("autolevel").set_value(_autoLevelIndex);
        cymbals.attribute("autolevelthreshold").set_value(_autolevelThreshold);
        cymbals.attribute("autolevelenabled").set_value(_autolevelEnabled);

        {
          if(_autolevelEnabled == false)
          {
            static_cast<Text*>(_allItemsMap[P_AUTOLEVEL])->setColor(130, 130, 130);
          }
          else
          {
            static_cast<Text*>(_allItemsMap[P_AUTOLEVEL])->setColor(0, 0, 0);
          }

          std::ostringstream ostr;
          ostr.width(2);
          ostr.fill('0');
          ostr << "NA:" << std::hex << std::uppercase << _autoLevelIndex;
          updateText(P_AUTOLEVEL, ostr.str());
        }

        {
          //afficher le seuil
          std::ostringstream ostr;
          ostr << "<" ;
          if(_autolevelEnabled == false)
          {
            ostr << "--" ;
            static_cast<Text*>(_allItemsMap[P_AUTOLEVEL_VALUE])->setColor(130, 130, 130);
          }
          else
          {
            ostr.width(2);
            ostr.fill('0');
            ostr << std::hex << std::uppercase << (int32_t)_autolevelThreshold;
            static_cast<Text*>(_allItemsMap[P_AUTOLEVEL_VALUE])->setColor(0, 0, 0);
          }
          updateText(P_AUTOLEVEL_VALUE, ostr.str());
        }
      }
      else
      {
        _autoLevelIndex = 0;
        updateText(P_AUTOLEVEL, "NA: 0");

        static_cast<Text*>(_allItemsMap[P_AUTOLEVEL_VALUE])->setColor(130, 130, 130);
        updateText(P_AUTOLEVEL_VALUE, "<--");
      }

      Context::getInstance().sendUpdtMsgInt(MID_SET_AUTOLEVEL          , _autoLevelIndex          , Context::getInstance()._itemEditIndex);
      Context::getInstance().sendUpdtMsgInt(MID_SET_AUTOLEVEL_THRESHOLD, _autolevelThreshold      , Context::getInstance()._itemEditIndex);
      Context::getInstance().sendUpdtMsgInt(MID_ENABLE_AUTOLEVEL,        _autolevelEnabled ? 1 : 0, Context::getInstance()._itemEditIndex);


      launchComm();
    }

    void HiHatProgPageState::updateHeader()
    {
      if(Context::getInstance()._itemEditNode)
      {
        Context::getInstance()._itemEditNoteId = 0xFF;
        Context::getInstance()._itemEditNoteStrId.clear();

        _noteLevelId = 0xFF;
        _noteLevelName.clear();
        pugi::xml_node cymbals = Context::getInstance()._itemEditNode.child("cymbals");
        if(cymbals)
        {
          Context::getInstance()._itemEditNoteStrId = cymbals.attribute("hitnoteid").as_string();
          NoteList notes;
          Context::getInstance().findNote(Context::getInstance()._itemEditNoteStrId, notes);
          if(notes.size() != 0)
          {
            Context::getInstance()._itemEditNoteId = notes.front();
          }

          _noteLevelName = cymbals.attribute("levelnoteid").as_string();
          notes.clear();
          Context::getInstance().findNote(_noteLevelName, notes);
          if(notes.size() != 0)
          {
            _noteLevelId = notes.front();
          }

          _autoLevelIndex     = 0;
          _autolevelThreshold = 0;
          _autolevelEnabled   = false;
          if(cymbals.attribute("autolevel"))
          {
            _autoLevelIndex = cymbals.attribute("autolevel").as_int();
          }
          else
          {
            cymbals.append_attribute("autolevel").set_value(0);
          }

          if(cymbals.attribute("autolevelthreshold"))
          {
            _autolevelThreshold = cymbals.attribute("autolevelthreshold").as_uint();
          }
          else
          {
            cymbals.append_attribute("autolevelthreshold").set_value(0);
          }

          if(cymbals.attribute("autolevelenabled"))
          {
            _autolevelEnabled = cymbals.attribute("autolevelenabled").as_bool();
          }
          else
          {
            cymbals.append_attribute("autolevelenabled").set_value(false);
          }

          updateAutolevel();
        }

        updateText(P_ITEM_NAME, Context::getInstance()._itemEditNode.attribute("name").as_string());


        std::ostringstream ostrNoteCode;
        ostrNoteCode.width(2);
        ostrNoteCode.fill('0');

        ostrNoteCode << std::hex << std::uppercase << (int)Context::getInstance()._itemEditNoteId;
        updateText(P_NOTE_ID, ostrNoteCode.str());

        updateText(P_NOTE_NAME, Context::getInstance()._itemEditNoteStrId);

        ostrNoteCode.str("");
        ostrNoteCode.width(2);
        ostrNoteCode.fill('0');
        ostrNoteCode << std::hex << std::uppercase << (int)_noteLevelId;
        updateText(P_NOTE_LEVEL_ID, ostrNoteCode.str());
        updateText(P_NOTE_LEVEL_NAME, _noteLevelName.c_str());
      }
    }

    void HiHatProgPageState::handleMessage(const QMessage& i_qm)
    {
      if(i_qm.id == MID_MIDI_CMD)
      {
        char* pCmd = (char*)i_qm.u.pData;
        if(((pCmd[1] & 0xF0) == 0x90) || ((pCmd[1] & 0xF0) == 0xB0))
        {
          std::ostringstream ostr;

          //velocity
          ostr.width(2);
          ostr.fill('0');
          ostr << "v=";
          ostr << std::hex << std::uppercase << (int)pCmd[3];
          updateText(P_HIT_VELOCITY, ostr.str().c_str());

          //note ID
          ostr.str("");
          ostr << "n=";
          ostr << std::hex << std::uppercase << (int)pCmd[2];
          updateText(P_HIT_NOTE_ID, ostr.str().c_str());

          std::string noteName = Context::getInstance().findNote(pCmd[2]);
          if(noteName.empty())
          {
            std::ostringstream ostr;
            ostr << "note_" << (int)pCmd[1];
            noteName = ostr.str();
          }
          updateText(P_HIT_NOTE_NAME, noteName.c_str());

          launchComm();
        }
      }
    }
  };

} /* namespace ISM */

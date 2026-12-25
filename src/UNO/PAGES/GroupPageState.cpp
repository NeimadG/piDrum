/*
 * GroupPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "GroupPageState.h"

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "../../Context.h"
#include "../../utils.h"
#include <algorithm>



#define BASE_FRAME_X 5
#define BASE_FRAME_Y 43
#define FRAME_WIDTH 150
#define FRAME_HEIGHT 30
#define FRAME_INNER_HEIGHT (FRAME_HEIGHT - 2)
#define FRAME_INNER_WIDTH  (FRAME_WIDTH - 2)

#define GROUP_SIZE 4
#define GROUP_START_Y (BASE_FRAME_Y + FRAME_HEIGHT + 8)
#define GROUP_SPACING 12
#define GROUP_MAX_COUNT 4

#define VELOCITY_TO_X(x) (x * float(FRAME_INNER_WIDTH)/128)
#define VOLUME_TO_Y(y) (y * float(FRAME_INNER_HEIGHT))

#define UNSELECTED_LINE_COL 180

namespace ISM
{
  namespace GRPPROG
  {

    GroupPageState::GroupPageState(StateMachine* i_parentState):
          PageWithList("GroupPageState", i_parentState, GROUP_SIZE, GROUP_START_Y, GROUP_SPACING, GROUP_MAX_COUNT, P_FIRST_GROUP_ITEM),
          _selectionType(ST_ELEM_SELECTION),
          _cursorDisplayed(false),
          _hitInfoDisplayed(false),
          _lawSelectId(-1),
          _pointIndex(0),
          _doRemoveSavedLaws(true)
    {
      _soundNodeNames.push_back("group");

      _commonItemsSelection.push_back(CI_HEADER);


      addItem(P_TITLE,     new Text(22,  1,  34, 16, false, "Groupe", 1, 0,   0, 0));
      addItem(P_HIT_INFO,  new Text(15, 11,  60, 16, false,       "", 1, 0, 0, 0));
      addItem(P_GROUPNAME, new Text(20, 25, 130, 16,  true,       "", 2, 0,   0, 0));
      addItem(P_ADD_GROUP, new Text( 5, 25,  10, 14,  true,      "+", 2, 0, 128, 0));

#define NOTE_INFO_Y 1
      addItem(P_NOTE_ID,   new Text(65, NOTE_INFO_Y,  12, 8, true, "Xg", 1, 191, 32, 36));
      addItem(P_NOTE_NAME, new Text(80, NOTE_INFO_Y,  65, 8, true, "yy", 1, 191, 32, 36));

      _allItemsMap[P_NOTE_ID]->setSelectionArea(_allItemsMap[P_NOTE_ID]->getSelX(),
                                                _allItemsMap[P_NOTE_ID]->getSelY() + 1,
                                                _allItemsMap[P_NOTE_ID]->getSelWidth(),
                                                _allItemsMap[P_NOTE_ID]->getSelHeight() - 2);

      _allItemsMap[P_NOTE_NAME]->setSelectionArea(_allItemsMap[P_NOTE_NAME]->getSelX(),
                                                  _allItemsMap[P_NOTE_NAME]->getSelY() + 1,
                                                  _allItemsMap[P_NOTE_NAME]->getSelWidth(),
                                                  _allItemsMap[P_NOTE_NAME]->getSelHeight() - 2);


      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);


      _groupSelectionList.push_back(II_MIN);

      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_ADD_GROUP);
      _selectionList.push_back(P_GROUPNAME);

      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);
      _cursor.addPoint(0, 0);

      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
      _hitCursor.addPoint(0, 0);
      _hitCursor.setRed(0).setGreen(255).setBlue(0);
    }

    GroupPageState::~GroupPageState()
    {
    }


    uint8_t GroupPageState::vol2FrameCoordX(uint8_t i_x)
    {
      return std::max(float(BASE_FRAME_X + 1) , std::min(VELOCITY_TO_X(i_x) + BASE_FRAME_X, float(BASE_FRAME_X + FRAME_WIDTH)));
    }

    uint8_t GroupPageState::vol2FrameCoordY(float i_y)
    {
      return std::max(float(BASE_FRAME_Y + 1), std::min(float(BASE_FRAME_Y + FRAME_HEIGHT - 2 - VOLUME_TO_Y(i_y)), float(BASE_FRAME_Y + FRAME_HEIGHT - 2)));
    }

    void GroupPageState::onPageEntry()
    {
      Context::printSelection("Entree dans GroupPageState avec la selection ");
      //mise a jour des differents elements
      _groupSelectionList.clear();
      _groupSelectionList.push_back(II_MIN);
      _selectionType = ST_ELEM_SELECTION;

      _lawSelectId  = -1;

      _cursorDisplayed  = false;
      _hitInfoDisplayed = false;
      _doRemoveSavedLaws = true;

      if(Context::getInstance()._itemEditNode)
      {
        updateText(P_GROUPNAME, Context::getInstance()._itemEditNode.attribute("name").as_string());

        Context::getInstance()._itemEditSubNode  = Context::getInstance()._itemEditNode;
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
            selectItem(P_GROUPNAME);
          }
          else
          {
            selectItem((selGrp * GROUP_SIZE) + P_FIRST_GROUP_ITEM);

            //reselection de la loi concernee
            _lawSelectId = selGrp;
          }

          Context::updateTopSelection(_selectedItem);
        }
        else
        {
          //selectionner le titre
          selectItem(P_GROUPNAME);

          Context::updateTopSelection(0);
        }

        refreshNoteList();

        //pour la gestion de l'affectation de note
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

        std::ostringstream ostrNoteCode;
        ostrNoteCode.width(2);
        ostrNoteCode.fill('0');
        ostrNoteCode << std::hex << std::uppercase << (int)Context::getInstance()._itemEditNoteId;
        updateText(P_NOTE_ID, ostrNoteCode.str());
        updateText(P_NOTE_NAME, Context::getInstance()._itemEditNoteStrId);
      }

      launchComm();


      _cursor[0].x = 0;
      _cursor[0].y = BASE_FRAME_Y + FRAME_HEIGHT + 1;
      _cursor[1].x = 0 + 3;
      _cursor[1].y = BASE_FRAME_Y + FRAME_HEIGHT + 5;
      _cursor[2].x = 0 - 3;
      _cursor[2].y = BASE_FRAME_Y + FRAME_HEIGHT + 5;
      _cursor[3].x = 0;
      _cursor[3].y = BASE_FRAME_Y + FRAME_HEIGHT + 1;

      _hitCursor[0].x = 0;
      _hitCursor[0].y = BASE_FRAME_Y + FRAME_HEIGHT + 1;
      _hitCursor[1].x = 0 + 3;
      _hitCursor[1].y = BASE_FRAME_Y + FRAME_HEIGHT + 5;
      _hitCursor[2].x = 0 - 3;
      _hitCursor[2].y = BASE_FRAME_Y + FRAME_HEIGHT + 5;
      _hitCursor[3].x = 0;
      _hitCursor[3].y = BASE_FRAME_Y + FRAME_HEIGHT + 1;


      //dessin du cadre
      setNoFill();
      setStrokeColor(0, 0, 0);
      drawRect(BASE_FRAME_X, BASE_FRAME_Y, FRAME_WIDTH, FRAME_HEIGHT);

      _selectedItem = -1;

      Context::getInstance()._selectedFile.clear();
    }

    void GroupPageState::refreshNoteList()
    {
      //recherche des notes valides
      _noteList.clear();
      pugi::xml_node instNode = Context::getInstance()._itemEditNode;
      if(std::string(instNode.name()) == "group_instrument")
      {
        if(instNode.attribute("noteid"))
        {
          Context::getInstance().findNote(instNode.attribute("noteid").as_string(), _noteList);
        }
      }
    }

    void GroupPageState::refreshLaws()
    {
      //redessiner les lois de volume
      int32_t i = 0;
      for(LogicalGroups::iterator it = _logicalGroups.begin() ; it != _logicalGroups.end() ; ++it)
      {
        if(i != _lawSelectId)
        {
          drawItem(it->line);
        }

        ++i;
      }
      if(_lawSelectId >= 0 && _lawSelectId < (int32_t)_logicalGroups.size())
      {
        drawItem(_logicalGroups[_lawSelectId].line);
      }
    }

    void GroupPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && (i_field.u8 == BTN_PRESSED || i_field.u8 == BTN_LONG_PRESSED ))
        {
          if(_selectionType == ST_ELEM_SELECTION)
          {
            if(i_field.u8 == BTN_LONG_PRESSED)
            {
              //restaurer toutes les lois (XML et pour le generateur)

              int i = 0;
              for(LogicalGroups::iterator it = _logicalGroups.begin() ; it != _logicalGroups.end() ; ++it)
              {
                it->xmlNode.remove_child("volume_law");
                it->xmlNode.append_copy(it->xmlNode.child("vol_law_save").child("volume_law"));

                //mettre a jour la loi pour le generateur de sons
                VolumeLaw* pLaw = new VolumeLaw;
                Context::getInstance().loadVolumeLaw(it->xmlNode.child("volume_law"), *pLaw);
                if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_GROUP_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex, i))
                {
                  delete pLaw;
                }

                ++i;
              }
            }

            //il faut effacer les elements
            clearAllItems();

            //changer de page
            LOG("Aller en page ProgPageDefGroupState avec %d, %d, %d\n", (int)Context::getInstance()._itemEditIndex, (int)Context::getInstance()._itemEditSubIndex, (int)Context::getInstance()._itemEditSubIndex2);

            Context::popSelection();
            setParentState(IhmStateMachine::ISM_KIT_PAGE);
          }
          else if(_selectionType == ST_PARAM_SELECTION)
          {
            _selectionType = ST_ELEM_SELECTION;

            _groupSelectionList.clear();
            _groupSelectionList.push_back(II_MIN);

            int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

            rebuildSelectionList();

            if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
            {
              selectItem(NO_SELECTION);
              SGroup& grp = _groups[groupId];
              grp.items[II_MIN]->setSelectionArea(
                  grp.items[II_MIN]->getSelX(),
                  grp.items[II_MIN]->getSelY(),
                  150,
                  grp.items[II_MIN]->getSelHeight());
              selectItem(grp.itemIndexMap[grp.items[II_MIN]]);

              updateText(grp.itemIndexMap[grp.items[II_DELETE]], "");
            }
          }
          else if(_selectionType == ST_LAW_EDITOR)
          {
            _selectionType = ST_PARAM_SELECTION;

            //effacer le cadre de selection
            //dessin du cadre de selection
            setNoFill();
            clearStrokeColor();
            drawRect(BASE_FRAME_X - 1,
                     BASE_FRAME_Y - 1,
                     FRAME_WIDTH + 2,
                     FRAME_HEIGHT + 2);

            int32_t groupId = (_selectedItem - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

            drawItem(_cursor, true);
            _cursorDisplayed = false;

            SGroup& grp = _groups[groupId];

            _selectionList.clear();
            _selectionList.push_back(grp.itemIndexMap[grp.items[   II_MIN]]);
            _selectionList.push_back(grp.itemIndexMap[grp.items[   II_MAX]]);
            _selectionList.push_back(grp.itemIndexMap[grp.items[  II_NAME]]);
            _selectionList.push_back(grp.itemIndexMap[grp.items[II_DELETE]]);

            //redessiner les lois de volume
            refreshLaws();

            lawSelection(_lawSelectId);

            selectItem(_selectedItem);
          }
        }
        else if(_selectionType == ST_LAW_EDITOR)
        {
          int32_t groupId = (_selectedItem - P_FIRST_GROUP_ITEM) / GROUP_SIZE;

          if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
          {
            SGroup& grp = _groups[groupId];
            SLogicalGroup& logicalGroup = *grp.pLogicalGroup;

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
                VolumeLaw::VolumeLawMap::iterator it = logicalGroup.volumeLaw.law.begin();
                std::advance(it, _pointIndex);
                it->second = std::max(0.0f, std::min(it->second + modifier, 1.0f));

                if(logicalGroup.volumeLaw.law.size() >= 2 && _pointIndex < logicalGroup.volumeLaw.law.size() - 1)
                {
                  VolumeLaw::VolumeLawMap::iterator nextit = logicalGroup.volumeLaw.law.begin();
                  std::advance(nextit, _pointIndex + 1);
                  it->second = std::min(it->second, nextit->second - 0.01f);
                }
                if(_pointIndex > 0)
                {
                  VolumeLaw::VolumeLawMap::iterator nextit = logicalGroup.volumeLaw.law.begin();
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

                //mettre a jour la loi pour le generateur de sons
                VolumeLaw* pLaw = new VolumeLaw;
                *pLaw = logicalGroup.volumeLaw;
                if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_GROUP_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex, groupId + _firstLogicalGroup))
                {
                  delete pLaw;
                }

                //reconstruire la loi XML
                logicalGroup.xmlNode.remove_child("volume_law");
                Context::getInstance().buildXmlVolumeLaw(logicalGroup.volumeLaw, logicalGroup.xmlNode);

                updateLinePoint(logicalGroup.line, _pointIndex, vol2FrameCoordX(it->first), vol2FrameCoordY(it->second));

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
                    _pointIndex = logicalGroup.volumeLaw.law.size() - 1;
                  }
                  else
                  {
                    --_pointIndex;
                  }
                }
                else
                {
                  if(_pointIndex == logicalGroup.volumeLaw.law.size() - 1)
                  {
                    _pointIndex = 0;
                  }
                  else
                  {
                    _pointIndex++;
                  }
                }

                drawItem(_cursor, true);
                VolumeLaw::VolumeLawMap::iterator it = logicalGroup.volumeLaw.law.begin();
                std::advance(it, _pointIndex);
                uint8_t xBase = vol2FrameCoordX(it->first);
                _cursor[0].x = xBase;
                _cursor[1].x = xBase + 3;
                _cursor[2].x = xBase - 3;
                _cursor[3].x = xBase;


                drawItem(_cursor);
                _cursorDisplayed = true;
                refreshLaws();
                launchComm();
              }
            }
          }
        }
        else if(    ((_selectionType == ST_ELEM_SELECTION && handleListScroll(i_field, P_GROUPNAME, P_NOTE_ID) == SR_NONE) || _selectionType == ST_PARAM_SELECTION) && manageSelection(i_field) == false)
        {
          if(_firstLogicalGroup != 0 && (_selectedItemID == P_NOTE_ID || _selectedItemID == P_GROUPNAME))
          {
            resetGroupDisplay();
          }

          switch(_selectedItemID)
          {
            case P_GROUPNAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _selectedItem                            = P_GROUPNAME;
                Context::updateTopSelection(_selectedItem);
                Context::getInstance()._sourcePageIndex  = IhmStateMachine::ISM_PROG_GROUP;
                Context::getInstance()._renameString     = Context::getInstance()._itemEditNode.attribute("name").as_string();
                Context::getInstance()._renamedAttribute = Context::getInstance()._itemEditNode.attribute("name");
                clearAllItems();
                setParentState(IhmStateMachine::ISM_RENAME_PAGE);
              }
              break;

            case P_ADD_GROUP:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //creation du nouveau noeud
                pugi::xml_node newgrp = Context::getInstance()._itemEditNode.append_child("group");
                newgrp.append_attribute("name").set_value(Context::getInstance().findNewName(Context::getInstance()._itemEditNode, "group").c_str());
                newgrp.append_attribute("min").set_value(0);
                newgrp.append_attribute("max").set_value(0x7F);
                newgrp.append_attribute("volume").set_value(1.0f);

                Context::getInstance()._itemEditSubNode = newgrp;

                newgrp.append_child("sounds");
                //si dans la page ISM_PROG_DEFROUP on valide la creation d'un son
                //il faudra que son index soit positionne dans le contexte
                //et ce sera le dernier item
                Context::getInstance()._itemEditSubIndex = _logicalGroups.size();
                Context::updateTopSelection(_logicalGroups.size());

                VolumeLaw newVolLaw;
                Context::getInstance().setDefaultVolumeLaw(newVolLaw);
                Context::getInstance().buildXmlVolumeLaw(newVolLaw, newgrp);

                //ajouter un nouveau groupe
                Context::getInstance().sendUpdtMsgInt(MID_ADD_GROUP_INSTRUMENT_EMPTY_GROUP,  0, Context::getInstance()._itemEditIndex);

                //mettre une loi par defaut
                VolumeLaw* pLaw = new VolumeLaw;
                Context::getInstance().loadVolumeLaw(newgrp.child("volume_law"), *pLaw);
                if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_GROUP_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex, Context::getInstance()._itemEditSubIndex))
                {
                  delete pLaw;
                }


                clearAllItems();
                Context::pushSelection(0);
                setParentState(IhmStateMachine::ISM_PROG_DEFROUP);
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

                refreshNoteList();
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

                refreshNoteList();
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
                    if(_selectionType == ST_PARAM_SELECTION && (_selectedItemID == grp.itemIndexMap[grp.items[ II_MIN]] || _selectedItemID == grp.itemIndexMap[grp.items[ II_MAX]]))
                    {
                      Text* pText;
                      int32_t* pNewVal = NULL;
                      int32_t maxValue = 0x7F;
                      int32_t minValue = 0x00;
                      std::string attributeName;
                      if(_selectedItemID == grp.itemIndexMap[grp.items[II_MIN]])
                      {
                        pText         = static_cast<Text*>(grp.items[II_MIN]);
                        pNewVal       = &logicalGroup.i32Values[IV_MIN];
                        attributeName = "min";
                        maxValue      = std::min(0x7F - 2, logicalGroup.i32Values[IV_MAX] - 2);
                      }
                      else if(_selectedItemID == grp.itemIndexMap[grp.items[II_MAX]])
                      {
                        pText         = static_cast<Text*>(grp.items[II_MAX]);
                        pNewVal       = &logicalGroup.i32Values[IV_MAX];
                        attributeName = "max";
                        minValue      = std::max(2, logicalGroup.i32Values[IV_MIN] + 2);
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
                        else if(*pNewVal < minValue)
                        {
                          *pNewVal = minValue;
                        }

                        logicalGroup.volumeLaw.min = logicalGroup.i32Values[IV_MIN];
                        logicalGroup.volumeLaw.max = logicalGroup.i32Values[IV_MAX];

                        //effacer la loi concernee
                        drawItem(logicalGroup.line, true);
                        updateVolumeLaw(logicalGroup);

                        //redessiner tout
                        for(LogicalGroups::iterator it = _logicalGroups.begin() ; it != _logicalGroups.end() ; ++it)
                        {
                          if(&it->line != &logicalGroup.line)
                          {
                            drawItem(it->line);
                          }
                        }
                        drawItem(logicalGroup.line);

                        std::ostringstream ostr;
                        ostr.width(2);
                        ostr.fill('0');
                        ostr << std::uppercase << std::hex << *pNewVal;
                        updateText(*pText, ostr.str());

                        //mise a jour de l'attribut XML
                        if(logicalGroup.xmlNode)
                        {
                          logicalGroup.xmlNode.attribute(attributeName.c_str()).set_value(*pNewVal);

                          //mettre a jour la loi pour le generateur de sons
                          VolumeLaw* pLaw = new VolumeLaw;
                          *pLaw = logicalGroup.volumeLaw;
                          LOG("Envoyer nouvelle loi min/max %d %d\n", Context::getInstance()._itemEditIndex, groupId + _firstLogicalGroup);
                          if(!Context::getInstance().sendUpdtMsgPtr(MID_SET_GROUP_VOLUME_LAW, (void*)pLaw, Context::getInstance()._itemEditIndex, groupId + _firstLogicalGroup))
                          {
                            delete pLaw;
                          }
                        }
                        else
                        {
                          printf("Noeud XML invalide\n");
                        }
                      }
                      launchComm();
                    }
                  }
                  else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    if(_selectionType == ST_ELEM_SELECTION)
                    {
                      _selectionType = ST_PARAM_SELECTION;

                      _groupSelectionList.clear();
                      _groupSelectionList.push_back(   II_MIN);
                      _groupSelectionList.push_back(   II_MAX);
                      _groupSelectionList.push_back(  II_NAME);
                      _groupSelectionList.push_back(II_DELETE);

                      _selectionList.clear();
                      _selectionList.push_back(grp.itemIndexMap[grp.items[   II_MIN]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[   II_MAX]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[  II_NAME]]);
                      _selectionList.push_back(grp.itemIndexMap[grp.items[II_DELETE]]);

                      selectItem(NO_SELECTION);
                      grp.items[II_MIN]->setSelectionArea(
                          grp.items[II_MIN]->getSelX(),
                          grp.items[II_MIN]->getSelY(),
                          16,
                          grp.items[II_MIN]->getSelHeight());
                      selectItem(grp.itemIndexMap[grp.items[II_MIN]]);
                      updateText(grp.itemIndexMap[grp.items[II_DELETE]], "x");
                    }
                    else
                    {
                      if(_selectedItemID == grp.itemIndexMap[grp.items[ II_NAME]])
                      {
                        _selectedItem = groupId + _firstLogicalGroup;
                        Context::updateTopSelection(_selectedItem);
                        Context::getInstance()._itemEditSubNode  = logicalGroup.xmlNode;
                        Context::getInstance()._itemEditSubIndex = groupId + _firstLogicalGroup;
                        _doRemoveSavedLaws = false;

                        clearAllItems();
                        Context::pushSelection(0);
                        setParentState(IhmStateMachine::ISM_PROG_DEFROUP);
                      }
                      else if(_selectedItemID == grp.itemIndexMap[grp.items[ II_MIN]] || _selectedItemID == grp.itemIndexMap[grp.items[ II_MAX]] )
                      {
                        _selectedItem = _selectedItemID;
                        Context::updateTopSelection(_selectedItem);

                        selectItem(NO_SELECTION);

                        _selectionType = ST_LAW_EDITOR;

                        _pointIndex = 0;

                        _selectionList.clear();
                        //dessin du cadre de selection
                        setNoFill();
                        setStrokeColor(255, 0, 0);
                        drawRect(BASE_FRAME_X - 1,
                                 BASE_FRAME_Y - 1,
                                 FRAME_WIDTH + 2,
                                 FRAME_HEIGHT + 2);

                        VolumeLaw::VolumeLawMap::iterator it = _logicalGroups[_lawSelectId].volumeLaw.law.begin();
                        uint8_t xBase = vol2FrameCoordX(it->first);
                        _cursor[0].x = xBase;
                        _cursor[1].x = xBase + 3;
                        _cursor[2].x = xBase - 3;
                        _cursor[3].x = xBase;
                        drawItem(_cursor);
                        _cursorDisplayed = true;

                        launchComm();
                      }
                    }
                  }
                  else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_LONG_PRESSED && _selectedItemID == grp.itemIndexMap[grp.items[II_DELETE]])
                  {
                    QMessage msg;
                    msg.id   = MID_DELETE_GROUP;
                    msg.u.i  = Context::getInstance()._itemEditIndex;
                    msg.u2.i = groupId + _firstLogicalGroup;

                    qsend(Context::getInstance()._configManagerQueue, msg);

                    selectItem(NO_SELECTION);
                    Context::getInstance()._itemEditSubNode.remove_child(logicalGroup.xmlNode);

                    //redimensionner la zone de selection
                    grp.items[II_MIN]->setSelectionArea(
                        grp.items[II_MIN]->getSelX(),
                        grp.items[II_MIN]->getSelY(),
                        150,
                        grp.items[II_MIN]->getSelHeight());

                    //effacer la croix
                    updateText(grp.itemIndexMap[grp.items[II_DELETE]], "");

                    drawItem(logicalGroup.line, true);

                    int32_t newGroupId = groupId;

                    _selectionType = ST_ELEM_SELECTION;

                    lawSelection(-1, false);

                    deleteSelectedGroup();

                    clearSelection();

                    _groupSelectionList.clear();
                    _groupSelectionList.push_back(II_MIN);

                    rebuildSelectionList();

                    _lawSelectId = -1;

                    if(_groups.size() != 0)
                    {
                      if(size_t(newGroupId) >= _groups.size())
                      {
                        newGroupId = _groups.size() - 1;
                      }

                      if(_logicalGroups.size() <= _groupMaxCount)
                      {
                        _firstLogicalGroup = 0;
                      }
                      else if(_firstLogicalGroup >= (int32_t)_logicalGroups.size())
                      {
                        _firstLogicalGroup = _logicalGroups.size() - 1;
                      }

                      applyPagePosition();

                      lawSelection(newGroupId + _firstLogicalGroup, false);

                      selectItem(_groups[newGroupId].itemIndexMap[_groups[newGroupId].items[II_MIN]]);
                    }
                    else
                    {
                      selectItem(P_TITLE);
                    }

                    refreshLaws();
                    launchComm();
                  }
                }
              }
              break;
          }
        }
      }
    }

    void GroupPageState::updateVolumeLaw(SLogicalGroup& i_group)
    {
      VolumeLaw& law = i_group.volumeLaw;
      uint32_t nValues = law.law.size();

      VolumeLaw newLaw;
      if(nValues < 5 && (law.max - law.min) >= 5)
      {
        float step = (float)(law.max - law.min) / (5 - 1);
        for(int i = 0 ; i < 5 ; i++)
        {
          newLaw.law[(uint8_t)(i * step + law.min)] = law.getValue((uint8_t)(i * step + law.min));
        }
      }
      else
      {
        size_t nVal = (law.max - law.min);
        if(nVal <= 5)
        {
          float step = (float)(law.max - law.min) / (nVal - 1);
          for(size_t i = 0 ; i < nVal ; i++)
          {
            newLaw.law[(uint8_t)(i * step + law.min)] = law.getValue((uint8_t)(i * step + law.min));
          }
        }
        else
        {
          float step = (float)(law.max - law.min) / (nValues - 1);
          VolumeLaw::VolumeLawMap::iterator it = law.law.begin();
          printf("loi\n");
          for(size_t i = 0 ; i < nValues ; i++)
          {
            printf("%f %f (%f, %d)\n", i * step + law.min, it->second, step, law.min);
            newLaw.law[(uint8_t)(i * step + law.min)] = it->second;
            ++it;
          }
        }
      }
      newLaw.min = law.min;
      newLaw.max = law.max;
      law = newLaw;

      i_group.line.clear();
      i_group.line.reserve(i_group.volumeLaw.law.size());
      for(VolumeLaw::VolumeLawMap::iterator it = i_group.volumeLaw.law.begin() ; it != i_group.volumeLaw.law.end() ; ++it)
      {
        i_group.line.addPoint(vol2FrameCoordX(it->first), vol2FrameCoordY(it->second));
      }
    }

    void GroupPageState::onSelection()
    {
      if(_selectedItemID >= P_FIRST_GROUP_ITEM)
      {
        int32_t groupId = (_selectedItemID - P_FIRST_GROUP_ITEM) / GROUP_SIZE;
        lawSelection(groupId + _firstLogicalGroup);
      }
      else
      {
        lawSelection(-1);
      }
    };

    void GroupPageState::appendGroup()
    {
      int index = P_FIRST_GROUP_ITEM + _groups.size() * _groupSize;
      uint8_t y = _groupStartY + _groupSpacing * _groups.size();
      SGroup sGroup;
      sGroup.items.push_back(new Text( 11, y, 146,  8, true,  "", 1,   0, 0, 0)); //min
      sGroup.items.push_back(new Text( 27, y,  12,  8, true,  "", 1,   0, 0, 0)); //max
      sGroup.items.push_back(new Text( 44, y, 105,  8, true,  "", 1,   0, 0, 0)); //nom
      sGroup.items.push_back(new Text(152, y,   5,  8, true,  "", 1, 255, 0, 0)); //x
      _groups.push_back(sGroup);

      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;

      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[   II_MIN], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[   II_MAX], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[  II_NAME], index++));
      grp.itemIndexMap.insert(ItemIndexPair(grp.items[II_DELETE], index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.items[   II_MIN]], grp.items[   II_MIN]);
      addItem(grp.itemIndexMap[grp.items[   II_MAX]], grp.items[   II_MAX]);
      addItem(grp.itemIndexMap[grp.items[  II_NAME]], grp.items[  II_NAME]);
      addItem(grp.itemIndexMap[grp.items[II_DELETE]], grp.items[II_DELETE]);

      //et on dessine le tout
      drawItem(*grp.items[   II_MIN], false);
      drawItem(*grp.items[   II_MAX], false);
      drawItem(*grp.items[  II_NAME], false);
      drawItem(*grp.items[II_DELETE], false);
    }

    void GroupPageState::appendNewGroup(pugi::xml_node i_node)
    {
      SLogicalGroup logicalGroup(i_node);

      std::string name = "noname";
      if(i_node.attribute("name"))
      {
        name = i_node.attribute("name").as_string();
      }
      logicalGroup.strings.push_back(name);

      uint8_t min = 0;
      if(i_node.attribute("min"))
      {
        min = i_node.attribute("min").as_float();
      }

      uint8_t max = 0;
      if(i_node.attribute("max"))
      {
        max = i_node.attribute("max").as_float();
      }

      if(max - min < 2)
      {
        if(min <= 125)
        {
          max = min + 2;
        }
        else if(max >= 2)
        {
          min = max - 2;
        }
      }

      logicalGroup.i32Values.push_back(min);
      logicalGroup.i32Values.push_back(max);

      //sauvegarder la loi initiale si ce n'est pas deja le cas
      pugi::xml_node volLawSaveParent = i_node.child("vol_law_save");
      if(!volLawSaveParent)
      {
        pugi::xml_node volLawSave = i_node.append_child("vol_law_save");
        volLawSave.append_copy(i_node.child("volume_law"));
      }

      Context::getInstance().loadVolumeLaw(i_node.child("volume_law"), logicalGroup.volumeLaw);

      if(logicalGroup.volumeLaw.law.size() < 2)
      {
        Context::getInstance().setDefaultVolumeLaw(logicalGroup.volumeLaw);
      }

      logicalGroup.line.clear();
      logicalGroup.line.reserve(logicalGroup.volumeLaw.law.size());
      for(VolumeLaw::VolumeLawMap::iterator it = logicalGroup.volumeLaw.law.begin() ; it != logicalGroup.volumeLaw.law.end() ; ++it)
      {
        logicalGroup.line.addPoint(vol2FrameCoordX(it->first), vol2FrameCoordY(it->second));
      }

      logicalGroup.line.setRed(180).setGreen(180).setBlue(180);
      drawItem(logicalGroup.line);
      launchComm();

      logicalGroup.i32Values.push_back(GT_UNKNOWN);

      _logicalGroups.push_back(logicalGroup);
    }

    void GroupPageState::lawSelection(uint32_t i_id, bool doDraw)
    {
      //griser l'ancienne
      if(_lawSelectId != -1)
      {
        _logicalGroups[_lawSelectId].line.setRed(UNSELECTED_LINE_COL).setGreen(UNSELECTED_LINE_COL).setBlue(UNSELECTED_LINE_COL);
        if(doDraw)
        {
          drawItem(_logicalGroups[_lawSelectId].line);
        }
      }

      _lawSelectId = i_id;

      //colorer la nouvelle
      if(_lawSelectId != -1)
      {
        _logicalGroups[_lawSelectId].line.setRed(0).setGreen(0).setBlue(255);
        if(doDraw)
        {
          drawItem(_logicalGroups[_lawSelectId].line);
        }
      }
      launchComm();
    }

    void GroupPageState::rebuildSelectionList()
    {
      int32_t oldSelId = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();
      _selectionList.push_back(P_NOTE_ID);
      _selectionList.push_back(P_NOTE_NAME);
      _selectionList.push_back(P_ADD_GROUP);
      _selectionList.push_back(P_GROUPNAME);

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->items[II_MIN]]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void GroupPageState::updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp)
    {
      updateText(io_grp.itemIndexMap[io_grp.items[II_NAME]], io_logicalGrp.strings[IS_NAME]);

      std::ostringstream ostr;
      ostr.width(2);
      ostr.fill('0');
      ostr << std::uppercase << std::hex << io_logicalGrp.i32Values[IV_MIN];
      updateText(io_grp.itemIndexMap[io_grp.items[II_MIN]], ostr.str());

      ostr.str("");
      ostr.width(2);
      ostr.fill('0');
      ostr << std::uppercase << std::hex << io_logicalGrp.i32Values[IV_MAX];
      updateText(io_grp.itemIndexMap[io_grp.items[II_MAX]],  ostr.str());

      io_grp.pLogicalGroup = &io_logicalGrp;
    }

    void GroupPageState::handleMessage(const QMessage& i_qm)
    {
      if(i_qm.id == MID_MIDI_CMD)
      {
        if(_hitInfoDisplayed)
        {
          drawItem(_hitCursor, true);
          _hitInfoDisplayed = false;

          if(_cursorDisplayed)
          {
            drawItem(_cursor);
          }
        }

        unsigned char* pCmd = (unsigned char*)i_qm.u.pData;
        if((pCmd[1] & 0xF0) == 0x90)
        {
          if(std::find(_noteList.begin(), _noteList.end(), pCmd[2]) != _noteList.end())
          {
            std::ostringstream ostr;

            //velocity
            ostr << "v=";
            ostr.width(2);
            ostr.fill('0');
            ostr << std::hex << std::uppercase << (int)pCmd[3];

            ostr.width(0);
            ostr << " m=";
            ostr.width(1);
            ostr.fill(' ');
            ostr.precision(3);

            if(_lawSelectId >= 0 && (uint32_t)_lawSelectId < _logicalGroups.size())
            {
              ostr << std::fixed << _logicalGroups[_lawSelectId].volumeLaw.getValue(pCmd[3]);
            }
            else
            {
              ostr << "--";
            }

            updateText(P_HIT_INFO, ostr.str().c_str());

            uint8_t xBase = vol2FrameCoordX((int)pCmd[3]);
            _hitCursor[0].x = xBase;
            _hitCursor[1].x = xBase + 3;
            _hitCursor[2].x = xBase - 3;
            _hitCursor[3].x = xBase;
            drawItem(_hitCursor);
            _hitInfoDisplayed = true;
          }
          else
          {
            updateText(P_HIT_INFO, "");
          }

          launchComm();
        }
      }
    }

    void GroupPageState::onPageExit()
    {
      for(LogicalGroups::iterator it = _logicalGroups.begin() ; it != _logicalGroups.end() ; ++it)
      {
        //effacer toutes les lignes
        drawItem(it->line, true);

        //effacer toutes les sauvegardes de lois de volume
        if(_doRemoveSavedLaws)
        {
          it->xmlNode.remove_child("vol_law_save");
        }
      }

      drawItem(_cursor, true);
      _cursorDisplayed = false;
      setNoFill();
      clearStrokeColor();
      drawRect(BASE_FRAME_X, BASE_FRAME_Y, FRAME_WIDTH, FRAME_HEIGHT);

      clearGroups();

      clearAllItems();
    }
  };

} /* namespace ISM */

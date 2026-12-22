/*
 * BrowserPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include "BrowserPageState.h"
#include <../IhmStateMachine.h>
#include <sstream>
#include <algorithm>
#include <fstream>

#define GROUP_SIZE 1
#define GROUP_START_Y 24
#define GROUP_SPACING 11

#define GROUP_MAX_COUNT 9

#define MAX_LABEL_LEN 25

namespace ISM
{
  namespace BROWSE
  {
    BrowserPageState::BrowserPageState(StateMachine* i_parentState):
          UnoBaseState("BrowserPageState", i_parentState),
          _groupLastIndex(0),
          _firstLogicalGroup(0),
          _highestFirstLogicalGroup(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE, new Text(40,  2,  34, 16, false, "Fichier", 2, 0,   0, 0));

      addItem(P_SCROLLBAR, new ScrollBar(3, GROUP_START_Y, 120));
      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      uint8_t col[3] = {22, 10, 255};
#define HP_POSITION_X  15
#define HP_POSITION_Y   8
      Line* pHpOn = new Line(HP_POSITION_X + 2, HP_POSITION_Y, HP_POSITION_X, HP_POSITION_Y, col, 8);
      pHpOn->addPoint(HP_POSITION_X,     HP_POSITION_Y + 4);
      pHpOn->addPoint(HP_POSITION_X + 2, HP_POSITION_Y + 4);
      pHpOn->addPoint(HP_POSITION_X + 2, HP_POSITION_Y);
      pHpOn->addPoint(HP_POSITION_X + 5, HP_POSITION_Y - 3);
      pHpOn->addPoint(HP_POSITION_X + 5, HP_POSITION_Y + 7);
      pHpOn->addPoint(HP_POSITION_X + 2, HP_POSITION_Y + 4);
      addItem(P_SPEAKER, pHpOn);

      uint8_t col2[3] = {240, 0, 0};
      pHpOn = new Line(HP_POSITION_X - 2, HP_POSITION_Y - 3, HP_POSITION_X + 8, HP_POSITION_Y + 8, col2, 4);
      pHpOn->addPoint( HP_POSITION_X + 8, HP_POSITION_Y - 3, false);
      pHpOn->addPoint( HP_POSITION_X - 2, HP_POSITION_Y + 8);
      addItem(P_SPEAKER_CROSS, pHpOn);

      //creation de la liste de selection
      _selectionList.clear();
    }

    BrowserPageState::~BrowserPageState()
    {
      // TODO Auto-generated destructor stub
    }

    void BrowserPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if( i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          doQuit();
        }
        else if(_selectedItemID == NO_SELECTION && (i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
        {
          if(_groups.size() != 0)
          {
            selectItem(NO_SELECTION);
            scrollToExtr(true);
            selectItem(_groups[0].itemIndexMap[_groups[0].pLabel]);
            Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._sndPreviewTimeout, Context::TC_RESTART));
          }
        }
        //cas particulier de la gestion de la selection dans la zone a defilement
        else if(_groups.size() != 0 && _selectedItemID >= P_FIRST_GROUP && (i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED && _selectionList.size() != 0)
        {
          //il faut scroller vers le haut ou quitter le premier
          if(i_field.index == BTN_PLUS && _selectedItemID == _groups[0].itemIndexMap[_groups[0].pLabel])
          {
            selectItem(NO_SELECTION);
            //il faut quitter le premier et selectionner le dernier
            if(_firstLogicalGroup == 0)
            {
              scrollToExtr(false);
              selectItem(_groups[_groupLastIndex].itemIndexMap[_groups[_groupLastIndex].pLabel]);
            }
            //il faut scroller vers le haut
            else
            {
              //scroller vers le haut
              int32_t newIndex = -1 - updateGroupDisplay(false);

              selectItem(_groups[newIndex].itemIndexMap[_groups[newIndex].pLabel]);
            }
          }
          //il faut scroller vers le bas ou quitter le dernier
          else if(i_field.index == BTN_MINUS && _selectedItemID == _groups[_groupLastIndex].itemIndexMap[_groups[_groupLastIndex].pLabel])
          {
            selectItem(NO_SELECTION);
            //il faut quitter le dernier
            if(_firstLogicalGroup == _highestFirstLogicalGroup)
            {
              scrollToExtr(true);
              selectItem(_groups[0].itemIndexMap[_groups[0].pLabel]);
            }
            //il faut scroller vers le bas
            else
            {
              //scroller vers le bas
              int32_t newIdx  = GROUP_MAX_COUNT - updateGroupDisplay(true);

              //selectionner ce qu'il faut : le volume du dernier
              selectItem(_groups[newIdx].itemIndexMap[_groups[newIdx].pLabel]);
            }
          }
          else
          {
            //selection sans defilement

            int32_t groupID = (_selectedItemID - P_FIRST_GROUP) / GROUP_SIZE;
            SGroup& grp     = _groups[groupID];

            selectItem(NO_SELECTION);
            if(i_field.index == BTN_MINUS)
            {
              SGroup& nextGrp = _groups[groupID + 1];
              selectItem(nextGrp.itemIndexMap[nextGrp.pLabel]);
            }
            else if(i_field.index == BTN_PLUS)
            {
              //on doit etre sur le volume : on selectionne le pan de la ligne precedente
              SGroup& nextGrp = _groups[groupID - 1];
              selectItem(nextGrp.itemIndexMap[nextGrp.pLabel]);
            }
          }
          Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._sndPreviewTimeout, Context::TC_RESTART));
        }
        else if(_selectedItemID >= P_FIRST_GROUP)
        {
          if((i_field.index == BTN_LEFT || i_field.index == BTN_RIGHT) && i_field.u8 == BTN_PRESSED)
          {
            if(i_field.index == BTN_LEFT)
            {
              std::string::size_type pos = Context::getInstance()._browsePath.rfind("/");
              if(pos != std::string::npos)
              {
                std::string prevFolder = Context::getInstance()._browsePath.substr(pos+1);
                if(!prevFolder.empty() && prevFolder[prevFolder.length() - 1] == '/')
                {
                  prevFolder = prevFolder.substr(0, prevFolder.length() - 1);
                }

                Context::getInstance()._browsePath = Context::getInstance()._browsePath.substr(0, pos);
                newPage(prevFolder);
              }
            }
            else
            {
              int32_t groupID = (_selectedItemID - P_FIRST_GROUP) / GROUP_SIZE;
              SGroup& grp     = _groups[groupID];
              if(grp.pLogicalGroup->isDir)
              {
                printf("%s\n", Context::getInstance()._browsePath.c_str());
                if(Context::getInstance()._browsePath[Context::getInstance()._browsePath.length() - 1] != '/')
                {
                  Context::getInstance()._browsePath += '/';
                }
                Context::getInstance()._browsePath += grp.pLogicalGroup->label;
                newPage("");
              }
            }
          }
          else
          {
            if(i_field.u8 == BTN_PRESSED)
            {
              int32_t groupId = (_selectedItemID - P_FIRST_GROUP) / GROUP_SIZE;

              if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
              {
                SGroup& grp = _groups[groupId];
                SLogicalGroup& logicalGroup = *grp.pLogicalGroup;
                if(i_field.index == BTN_ENTER)
                {
                  printf("%s\n", Context::getInstance()._browsePath.c_str());
                  if(Context::getInstance()._browsePath[Context::getInstance()._browsePath.length() - 1] != '/')
                  {
                    Context::getInstance()._browsePath += '/';
                  }
                  Context::getInstance()._browsePath += grp.pLogicalGroup->label;
                  if(logicalGroup.isDir)
                  {
                    newPage("");
                  }
                  else
                  {
                    Context::getInstance()._selectedFile = Context::getInstance()._browsePath;
                    doQuit();
                  }
                }
              }
            }
            else if(i_field.u8 == BTN_LONG_PRESSED)
            {
              Context::getInstance()._soundPreview = !Context::getInstance()._soundPreview;
              if(!Context::getInstance()._soundPreview)
              {
                drawItem(P_SPEAKER_CROSS);
                qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
              }
              else
              {
                drawItem(P_SPEAKER, true);
                drawItem(P_SPEAKER_CROSS, true);
                drawItem(P_SPEAKER);
                onPreviewTimer();
              }
              launchComm();
            }
          }
        }
      }
    }

    void BrowserPageState::doQuit()
    {
      qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
      clearAllItems();
      printf("Fin browser %d\n", Context::getInstance()._sourcePageIndex);
      setParentState(Context::getInstance()._sourcePageIndex);
    }

    void BrowserPageState::newPage(std::string i_toSelect)
    {
      selectItem(NO_SELECTION);
      qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
      clearGroupItems();
      deleteGroupItems();
      rebuildPage();

      //on va chercher a selectionner i_toSelect
      if(!i_toSelect.empty())
      {
        //cherche le groupe logique
        bool found = false;
        int32_t selLogGrp = 0;
        LogicalGroups::iterator it = _logicalGroups.begin();
        while(found == false && it != _logicalGroups.end())
        {
          if(i_toSelect == it->label)
          {
            found = true;
          }
          else
          {
            selLogGrp++;
            ++it;
          }
        }

        if(found)
        {
          _firstLogicalGroup = std::min(selLogGrp, _highestFirstLogicalGroup);

          applyPagePosition();

          int32_t selIdx = selLogGrp;

          if(_firstLogicalGroup == 0)
          {
            //RAF
          }
          else if(_firstLogicalGroup == _highestFirstLogicalGroup)
          {
            selIdx = selIdx - _firstLogicalGroup;
          }
          else
          {
            selIdx = 0;
          }
          selectItem(_groups[selIdx].itemIndexMap[_groups[selIdx].pLabel]);
        }
        else
        {
          if(_groups.size() != 0)
          {
            selectItem(P_FIRST_GROUP);
          }
        }
      }
      else
      {
        if(_groups.size() != 0)
        {
          selectItem(P_FIRST_GROUP);
        }
      }

      Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._sndPreviewTimeout, Context::TC_RESTART));
    }

    void BrowserPageState::appendGroup()
    {
      int index = P_FIRST_GROUP + _groups.size() * GROUP_SIZE;
      uint8_t y = GROUP_START_Y + GROUP_SPACING * _groups.size();
      _groups.push_back(SGroup(new Text(7, y, 150,  8, false, "", 1, 0, 0, 0)));
      _groupLastIndex   = _groups.size() - 1;
      SGroup& grp       = _groups.back();
      grp.pLogicalGroup = NULL;

      //creation de la map des index (dans les 2 sens)
      grp.itemIndexMap.insert(ItemIndexPair(grp.pLabel, index++));

      //ajouter les items
      addItem(grp.itemIndexMap[grp.pLabel], grp.pLabel);

      //et on dessine le tout
      drawItem(*grp.pLabel, false);
    }

    void BrowserPageState::appendGroup(std::string i_path, bool i_isDir)
    {
      SLogicalGroup lg(i_path, i_isDir);
      lg.color[0] = 0;
      lg.color[1] = 0;
      if(i_isDir)
      {
        lg.color[2] = 255;
      }
      else
      {
        lg.color[2] = 0;
      }

      _logicalGroups.push_back(lg);

      if(_groups.size() < GROUP_MAX_COUNT)
      {
        appendGroup();
        _highestFirstLogicalGroup = 0;
      }
      else
      {
        _highestFirstLogicalGroup = _logicalGroups.size() - GROUP_MAX_COUNT;
      }
    }

    void BrowserPageState::rebuildSelectionList()
    {
      int32_t oldSelId    = _selectedItemID;

      //deselectionner
      selectItem(NO_SELECTION);

      _selectionList.clear();

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        _selectionList.push_back(it->itemIndexMap[it->pLabel]);
      }

      //reselectionner le meme ID
      selectItem(oldSelId);
    }

    void BrowserPageState::applyPagePosition()
    {
      if(_groups.size() != 0)
      {
        int32_t i = _firstLogicalGroup;
        for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
        {
          it->pLabel->setColor(_logicalGroups[i].color[0], _logicalGroups[i].color[1], _logicalGroups[i].color[2]);
          updateText(it->itemIndexMap[it->pLabel], limitStringSize(_logicalGroups[i].label, MAX_LABEL_LEN));

          it->pLogicalGroup = &_logicalGroups[i];

          i++;
        }
      }

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, _firstLogicalGroup);

      launchComm();
    }

    void BrowserPageState::scrollToExtr(bool i_toTop)
    {
      if(i_toTop == true)
      {
        _firstLogicalGroup = 0;
      }
      else
      {
        _firstLogicalGroup = _highestFirstLogicalGroup;
      }
      applyPagePosition();
    }

    int32_t BrowserPageState::updateGroupDisplay(bool i_scrollDown)
    {
      int32_t oldPos = _firstLogicalGroup;
      if(_groups.size() != 0)
      {
        if(i_scrollDown)
        {
          _firstLogicalGroup = std::min(_firstLogicalGroup + GROUP_MAX_COUNT, _highestFirstLogicalGroup);
        }
        else
        {
          if(_firstLogicalGroup >= GROUP_MAX_COUNT)
          {
            _firstLogicalGroup -= GROUP_MAX_COUNT;
          }
          else
          {
            _firstLogicalGroup = 0;
          }
        }

        int32_t i = _firstLogicalGroup;
        for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
        {
          it->pLabel->setColor(_logicalGroups[i].color[0], _logicalGroups[i].color[1], _logicalGroups[i].color[2]);
          updateText(it->itemIndexMap[it->pLabel], limitStringSize(_logicalGroups[i].label, MAX_LABEL_LEN));
          it->pLogicalGroup = &_logicalGroups[i];

          i++;
        }

        updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, _firstLogicalGroup);

        launchComm();
      }

      return (int32_t)_firstLogicalGroup - oldPos;
    }

    void BrowserPageState::rebuildPage()
    {
      _dirs.clear();
      _files.clear();
      buildDirContent(Context::getInstance()._browsePath, _dirs, _files);

      _groupLastIndex = 0;
      _firstLogicalGroup = 0;
      _highestFirstLogicalGroup = 0;

      for(StringSet::iterator it = _dirs.begin() ; it != _dirs.end() ; ++it)
      {
        if(*it != "." && *it != "..")
        {
          appendGroup(*it, true);
        }
      }

      for(StringSet::iterator it = _files.begin() ; it != _files.end() ; ++it)
      {
        appendGroup(*it, false);
      }

      scrollToExtr(true);

      rebuildSelectionList();

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), GROUP_MAX_COUNT, 0);

      launchComm();
    }

    void BrowserPageState::onPageEntry()
    {
      drawItem(P_SPEAKER, true);
      drawItem(P_SPEAKER_CROSS, true);
      drawItem(P_SPEAKER);

      if(!Context::getInstance()._soundPreview)
      {
        drawItem(P_SPEAKER_CROSS);
      }

      rebuildPage();

      if(_logicalGroups.size() != 0)
      {
        //chercher a selectionner le fichier
        LogicalGroups::iterator it = _logicalGroups.begin();
        bool found = false;
        int32_t i = 0;
        while(!found && it != _logicalGroups.end())
        {
          if(Context::getInstance()._selectedFile == it->label)
          {
            found = true;
          }
          else
          {
            i++;
          }

          ++it;
        }

        if(found)
        {
          _firstLogicalGroup = std::min(i, _highestFirstLogicalGroup);

          applyPagePosition();

          int32_t selIdx = i;

          if(_firstLogicalGroup == 0)
          {
            //RAF
          }
          else if(_firstLogicalGroup == _highestFirstLogicalGroup)
          {
            selIdx = selIdx - _firstLogicalGroup;
          }
          else
          {
            selIdx = 0;
          }
          selectItem(_groups[selIdx].itemIndexMap[_groups[selIdx].pLabel]);
        }
      }
      Context::getInstance()._selectedFile.clear();
    }

    void BrowserPageState::clearGroupItems()
    {
      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        updateText(it->itemIndexMap[it->pLabel], "");
      }
    }

    void BrowserPageState::deleteGroupItems()
    {
      //supprimer les groupes et leurs elements
      //on sait qu'ils sont en fin de liste
      int nItemsToDelete = _groups.size() * GROUP_SIZE;

      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        ItemIndexMap& map = it->itemIndexMap;
        for(ItemIndexMap::iterator itMap = map.begin() ; itMap != map.end() ; ++itMap)
        {
          _allItemsMap.erase(itMap->second);
        }
      }

      for(int i = _specItems.size() - nItemsToDelete ; i < nItemsToDelete ; i++)
      {
        delete _specItems[i];
      }
      _specItems.erase(_specItems.end()-nItemsToDelete, _specItems.end());
      _groups.clear();

      _logicalGroups.clear();
    }

    void BrowserPageState::onPageExit()
    {
      deleteGroupItems();
      qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
    }

    void BrowserPageState::onEndCom()
    {
    }

    void BrowserPageState::handleMessage(const QMessage& /*i_qm*/)
    {

    }

    void BrowserPageState::onPreviewTimer()
    {
      if(_selectedItemID >= P_FIRST_GROUP)
      {
        int32_t groupID = (_selectedItemID - P_FIRST_GROUP) / GROUP_SIZE;
        SGroup& grp     = _groups[groupID];
        if(!grp.pLogicalGroup->isDir && Context::getInstance()._soundPreview)
        {
          std::string path = Context::getInstance()._browsePath;
          path += '/';
          path += grp.pLogicalGroup->label;
          printf("Timer echantillon son %s\n", path.c_str());


          SoundItem* pSndItem = new SoundItem;
          if(pSndItem->load(path.c_str()))
          {
            QMessage msg;
            msg.id      = MID_NEW_PREVIEW_SAMPLE;
            msg.u.pData = pSndItem;
            qsend(Context::getInstance()._configManagerQueue, msg);
          }
          else
          {
            printf("Echec chargement\n");
            delete pSndItem;
            qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
          }
        }
        else
        {
          qsendSimple(Context::getInstance()._configManagerQueue, MID_STOP_PREVIEW);
        }
      }
    }

    void BrowserPageState::onTimer(FWK::IoTimerId i_id)
    {
      if(i_id == Context::getInstance()._sndPreviewTimeout)
      {
        onPreviewTimer();
      }
    }
  };

} /* namespace ISM */

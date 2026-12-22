/*
 * PageWithList.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <../IhmStateMachine.h>
#include "PageWithList.h"
#include "../../Context.h"
#include "../../utils.h"

namespace ISM
{
  PageWithList::PageWithList(const char* i_name, StateMachine* i_parentState, uint32_t i_groupSize, uint32_t i_groupStartY, uint32_t i_groupSpacing, uint32_t i_groupMaxCount, uint32_t i_firstGroupItem):
        UnoBaseState(i_name, i_parentState),
        _groupLastIndex(0),
        _firstLogicalGroup(0),
        _highestFirstLogicalGroup(0),
        _selectedItem(-1),
        _groupSize(i_groupSize),
        _groupStartY(i_groupStartY),
        _groupSpacing(i_groupSpacing),
        _groupMaxCount(i_groupMaxCount),
        _firstGroupItem(i_firstGroupItem)
  {
    addItem(P_SCROLLBAR, new ScrollBar(3, _groupStartY, 127));
    updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), _groupMaxCount, 0);

    _selectionList.clear();
  }

  PageWithList::~PageWithList()
  {
  }

  void PageWithList::onPageEntry()
  {
    if(Context::getInstance()._itemEditSubNode)
    {
      _groupLastIndex           = 0;
      _firstLogicalGroup        = 0;
      _highestFirstLogicalGroup = 0;

      if(Context::getInstance()._itemEditSubNode)
      {
        for (pugi::xml_node_iterator item = Context::getInstance()._itemEditSubNode.children().begin(); item != Context::getInstance()._itemEditSubNode.children().end(); ++item)
        {
          bool found = false;
          stringVector::iterator strIt = _soundNodeNames.begin();
          while(!found && strIt != _soundNodeNames.end())
          {
            if(strcmp(item->name(), (*strIt).c_str()) == 0)
            {
              appendGroup(*item);
              found = true;
            }
            ++strIt;
          }
        }
      }

      resetGroupDisplay();

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), _groupMaxCount, 0);

      launchComm();
    }
  }

  PageWithList::EScrollResult PageWithList::handleListScroll(const ParamValue& i_field, uint32_t i_itemLeaveFirst, uint32_t i_itemLeaveLast)
  {
    EScrollResult result = SR_NONE;
    if(_groups.size() != 0 && _selectedItemID >= (int32_t)_firstGroupItem && (i_field.index == BTN_RIGHT || i_field.index == BTN_LEFT) && i_field.u8 == BTN_PRESSED && _selectionList.size() != 0)
    {
      //il faut scroller vers le haut ou quitter le premier
      if(i_field.index == BTN_LEFT && _selectedItemID == _groups[0].getItemIndex(_groupSelectionList.front()))
      {
        //il faut quitter le premier
        if(_firstLogicalGroup == 0)
        {
          result = SR_LEAVE_TOP;
          selectItem(i_itemLeaveFirst);
        }
        //il faut scroller vers le haut
        else
        {
          //scroller vers le haut
          int32_t newIndex = -1 - updateGroupDisplay(false);

          //selectionner ce qu'il faut : le dernier du precedent
          //selectItem(_groups[newIndex].itemIndexMap[_groups[newIndex].items.back()]);
          selectItem(_groups[newIndex].getItemIndex(_groupSelectionList.back()));

          result = SR_DONE;
        }
      }
      //il faut scroller vers le bas ou quitter le dernier
      else if(i_field.index == BTN_RIGHT && _selectedItemID == _groups[_groupLastIndex].getItemIndex(_groupSelectionList.back()))
      {
        //il faut quitter le dernier
        if(_firstLogicalGroup == _highestFirstLogicalGroup)
        {
          result = SR_LEAVE_BOTTOM;
          selectItem(i_itemLeaveLast);
        }
        //il faut scroller vers le bas
        else
        {
          //scroller vers le bas
          int32_t newIdx  = _groupMaxCount - updateGroupDisplay(true);

          //selectionner ce qu'il faut : le fichier du dernier
          selectItem(_groups[newIdx].getItemIndex(_groupSelectionList.front()));

          result = SR_DONE;
        }
      }
      else
      {
        //selection sans defilement
        result = SR_DONE;

        int32_t groupID = (_selectedItemID - _firstGroupItem) / _groupSize;
        SGroup& grp     = _groups[groupID];

        if(i_field.index == BTN_RIGHT)
        {
          //if(_selectedItemID == grp.itemIndexMap[grp.items.back()])
          if(_selectedItemID == grp.getItemIndex(_groupSelectionList.back()))
          {
            //on est sur le dernier : selectionner le premier de la ligne suivante
            SGroup& nextGrp = _groups[groupID + 1];
            //selectItem(nextGrp.itemIndexMap[nextGrp.items.front()]);
            selectItem(nextGrp.getItemIndex(_groupSelectionList.front()));
          }
          else
          {
            //selectionner le suivant
            selectItem(_selectedItemID + 1);
          }
        }
        else if(i_field.index == BTN_LEFT)
        {
          //if(_selectedItemID == grp.itemIndexMap[grp.items.front()])
          if(_selectedItemID == grp.getItemIndex(_groupSelectionList.front()))
          {
            //on doit etre sur le fichier : on selectionne le volume de la ligne precedente
            SGroup& nextGrp = _groups[groupID - 1];
            //selectItem(nextGrp.itemIndexMap[nextGrp.items.back()]);
            selectItem(nextGrp.getItemIndex(_groupSelectionList.back()));
          }
          else
          {
            //selectionner le suivant
            selectItem(_selectedItemID - 1);
          }
        }
      }
    }
    return result;
  }

  void PageWithList::clearGroups()
  {
    //supprimer les groupes et leurs elements
    //on sait qu'ils sont en fin de liste
    int nItemsToDelete = _groups.size() * _groupSize;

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

  void PageWithList::appendGroup(pugi::xml_node i_node)
  {
    appendNewGroup(i_node);

    if(_groups.size() < _groupMaxCount)
    {
      appendGroup();

      _groupLastIndex = _groups.size() - 1;

      _highestFirstLogicalGroup = 0;
    }
    else
    {
      _highestFirstLogicalGroup = _logicalGroups.size() - _groupMaxCount;
    }
  }

  void PageWithList::applyPagePosition()
  {
    if(_groups.size() != 0)
    {
      int32_t i = _firstLogicalGroup;
      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        updateItem(*it, _logicalGroups[i]);
        i++;
      }
      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), _groupMaxCount, _firstLogicalGroup);
      launchComm();
    }
  }

  void PageWithList::resetGroupDisplay()
  {
    if(_groups.size() != 0)
    {
      _firstLogicalGroup = 0;

      applyPagePosition();
    }
  }

  int32_t PageWithList::updateGroupDisplay(bool i_scrollDown)
  {
    int32_t oldPos = _firstLogicalGroup;
    if(_groups.size() != 0)
    {
      if(i_scrollDown)
      {
        _firstLogicalGroup = std::min(_firstLogicalGroup + (int32_t)_groupMaxCount, _highestFirstLogicalGroup);
      }
      else
      {
        if(_firstLogicalGroup >= (int32_t)_groupMaxCount)
        {
          _firstLogicalGroup -= _groupMaxCount;
        }
        else
        {
          _firstLogicalGroup = 0;
        }
      }

      int32_t i = _firstLogicalGroup;
      for(Groups::iterator it = _groups.begin() ; it != _groups.end() ; ++it)
      {
        updateItem(*it, _logicalGroups[i]);
        i++;
      }

      updateScrollBar(P_SCROLLBAR, _logicalGroups.size(), _groupMaxCount, _firstLogicalGroup);

      launchComm();
    }

    return (int32_t)_firstLogicalGroup - oldPos;
  }

  void PageWithList::deleteSelectedGroup()
  {
    if(_selectedItemID >= (int32_t)_firstGroupItem)
    {
      int32_t groupId = (_selectedItemID - _firstGroupItem) / _groupSize;

      if(groupId < (int32_t)_groups.size() && _groups[groupId].pLogicalGroup != NULL)
      {
        SGroup& grp                 = _groups[groupId];
        SLogicalGroup& logicalGroup = *grp.pLogicalGroup;

        int32_t selSound = groupId + _firstLogicalGroup;

        _logicalGroups.erase(_logicalGroups.begin() + selSound);

        if(_highestFirstLogicalGroup != 0)
        {
          _highestFirstLogicalGroup--;

          _firstLogicalGroup = std::min(_firstLogicalGroup, _highestFirstLogicalGroup);
        }
        else
        {
          if(_groups.size() != 0)
          {
            //supprimer le dernier groupe
            SGroup& lastGrp = _groups.back();
            for(ItemBasePVector::iterator it = lastGrp.items.begin() ; it != lastGrp.items.end() ; ++it)
            {
              drawItem(*(*it), true);
              _allItemsMap.erase(lastGrp.itemIndexMap[*it]);
            }

            //supprimer le dernier groupe et ses elements
            int nItemsToDelete = _groupSize;

            for(int i = _specItems.size() - nItemsToDelete ; i < nItemsToDelete ; i++)
            {
              delete _specItems[i];
            }
            _specItems.erase(_specItems.end()-nItemsToDelete, _specItems.end());


            _groups.pop_back();
            _groupLastIndex--;
          }
          _firstLogicalGroup = 0;
        }
        applyPagePosition();

        if(groupId == 0)
        {
          if(_logicalGroups.size() == 0)
          {
            selectItem(NO_SELECTION);
          }
          else
          {
            selectItem(_groups[0].itemIndexMap[*(_groups[0].items.begin())]);
          }
        }
        else
        {
          selectItem(_groups[groupId - 1].itemIndexMap[*(_groups[0].items.begin())]);
        }
        launchComm();
      }
    }
  }

  void PageWithList::onPageExit()
  {
    clearGroups();
  }
} /* namespace ISM */

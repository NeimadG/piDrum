/*
 * PageWithList.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_PageWithList_H_
#define SRC_UNO_PAGES_PageWithList_H_

#include "UnoBaseState.h"
#include "../../Context.h"

typedef std::vector<int32_t> i32vector;

namespace ISM
{
    class PageWithList : public UnoBaseState
    {
      protected:
        struct SLogicalGroup
        {
          i32vector      i32Values;
          stringVector   strings;
          VolumeLaw      volumeLaw;
          Line           line;
          pugi::xml_node xmlNode;

          SLogicalGroup(pugi::xml_node i_node):xmlNode(i_node){}
        };

        typedef std::map<ItemBase*, int32_t> ItemIndexMap;
        typedef std::pair<ItemBase*, int32_t> ItemIndexPair;
        typedef std::vector<ItemBase*> ItemBasePVector;
        struct SGroup
        {
          ItemBasePVector items; //tous les items du groupe
          ItemIndexMap    itemIndexMap;
          SLogicalGroup*  pLogicalGroup;

          SGroup():
            pLogicalGroup(NULL){}

          int32_t getItemIndex(int32_t i_grpItemIndex)
          {
            int32_t index = -1;
            if(i_grpItemIndex < (int32_t)items.size())
            {
              index = itemIndexMap[items[i_grpItemIndex]];
            }
            return index;
          }
        };
        typedef std::vector<SGroup> Groups;
        typedef std::vector<SLogicalGroup> LogicalGroups;
      public:

      protected:
        Groups        _groups;
        uint32_t      _groupLastIndex;
        LogicalGroups _logicalGroups;
        int32_t       _firstLogicalGroup;
        int32_t       _highestFirstLogicalGroup;
        int32_t       _selectedItem;

        stringVector  _soundNodeNames;
        i32vector     _groupSelectionList;

      protected:
        enum EPageWithListItems
        {
          P_SCROLLBAR = CI_NUMBER,
          P_FIRST_SPECIFIC_ITEM
        };
        const uint32_t _groupSize;
        const uint32_t _groupStartY;
        const uint32_t _groupSpacing;
        const uint32_t _groupMaxCount;
        const uint32_t _firstGroupItem;
        enum EScrollResult
        {
          SR_NONE,
          SR_DONE,
          SR_LEAVE_TOP,
          SR_LEAVE_BOTTOM
        };

      public:
        PageWithList(const char* i_name, StateMachine* i_parentState, uint32_t i_groupSize, uint32_t i_groupStartY, uint32_t i_groupSpacing, uint32_t i_groupMaxCount, uint32_t i_firstGroupItem);
        virtual ~PageWithList();

      private:
        int32_t updateGroupDisplay(bool i_scrollDown);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp) = 0;

      protected:
        virtual void appendGroup() = 0;
        virtual void appendNewGroup(pugi::xml_node i_node) = 0;
        void clearGroups();
        void appendGroup(pugi::xml_node i_node);
        void applyPagePosition();
        EScrollResult handleListScroll(const ParamValue& i_field, uint32_t i_itemLeaveFirst, uint32_t i_itemLeaveLast);
        void resetGroupDisplay();
        void deleteSelectedGroup();

        virtual void onPageEntry();
        virtual void onPageExit();
    };
};

#endif /* SRC_UNO_PAGES_MAINPAGESTATE_H_ */

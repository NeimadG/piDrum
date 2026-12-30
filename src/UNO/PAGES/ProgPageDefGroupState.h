/*
 * ProgPageDefGroupState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_PROGPAGEDEFGROUPSTATE_H_
#define SRC_UNO_PAGES_PROGPAGEDEFGROUPSTATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace DEFGROUP
  {
    class ProgPageDefGroupState : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_STRATEGY,
          P_HELP,
          P_NEW_SOUND,
          P_ITEM_NAME,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EItemIndex //dans l'ordre de appendGroup()
        {
          II_VOLUME,
          II_FILE,
        };
        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_VOLUME
        };
        enum EStrValue
        {
          IS_FILE,
        };

        logGrpMap     _logicalGroupMaps;
        bool          _creatingNewSound;
        int32_t       _strategy;


      public:
        ProgPageDefGroupState(StateMachine* i_parentState);
        virtual ~ProgPageDefGroupState();

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();
        void updateHeader();
        void updateStrategy();
        void toggleStrategy();
        void updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, std::string& o_strId);
        bool setNewSound(uint32_t i_nodeId, SLogicalGroup& i_loGrp);

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        //virtual void onPageExit();

    };
  };
};

#endif /* SRC_UNO_PAGES_MAINPAGESTATE_H_ */

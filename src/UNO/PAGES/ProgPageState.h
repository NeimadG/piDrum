/*
 * ProgPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_PROGPAGESTATE_H_
#define SRC_UNO_PAGES_PROGPAGESTATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace PROG
  {
    class ProgPageState : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_NEW_SOUND,
          P_VOLLAW,
          P_ITEM_NAME,
          P_NOTE_NAME,
          P_NOTE_ID,
          P_HIT_VELOCITY,
          P_HIT_NOTE_ID,
          P_HIT_NOTE_NAME,
          P_FADE_DURATION,
          P_STRATEGY,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EItemIndex
        {
          II_FILE, //dans l'ordre de appendGroup()
          II_MIN,
          II_MAX,
          II_VOLUME,
          II_ATT,
        };
        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_MIN,
          IV_MAX,
          IV_VOLUME
        };
        enum EStrValue
        {
          IS_FILE,
          IS_ATT,
        };

        logGrpMap     _logicalGroupMaps;
        bool          _creatingNewSound;
        int32_t       _strategy;


      public:
        ProgPageState(StateMachine* i_parentState);
        virtual ~ProgPageState();

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();
        void updateHeader();
        void updateStrategy();
        void toggleStrategy();
        //void updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, std::string& o_strId);
        bool setNewSound(uint32_t i_nodeId, SLogicalGroup& i_loGrp);

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        //virtual void onPageExit();

      public:
        virtual void handleMessage(const QMessage& i_qm);
    };
  };
};

#endif /* SRC_UNO_PAGES_MAINPAGESTATE_H_ */

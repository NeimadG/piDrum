/*
 * HiHatProgPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_HIHATPROGPAGESTATE_H_
#define SRC_UNO_PAGES_HIHATPROGPAGESTATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace HHPROG
  {
    class HiHatProgPageState : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_HIT_VELOCITY,
          P_HIT_NOTE_ID,
          P_HIT_NOTE_NAME,
          P_ITEM_NAME,
          P_NEW_SOUND,
          P_NEW_SOUND_MAXLVL,
          P_VOLUME_LAW,
          P_NOTE_ID,
          P_NOTE_NAME,
          P_NOTE_LEVEL_ID,
          P_NOTE_LEVEL_NAME,
          P_AUTOLEVEL,
          P_AUTOLEVEL_VALUE,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EItemIndex
        {
          II_MAX_LEVEL, //dans l'ordre de appendGroup()
          II_VOLUME,
        };
        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_MAX_LEVEL,
          IV_VOLUME
        };

        std::string    _noteLevelName;
        uint8_t        _noteLevelId;
        uint8_t        _newMaxLevel;
        logGrpMap      _logicalGroupMaps;
        int32_t        _autoLevelIndex;
        uint8_t        _autolevelThreshold;
        bool           _autolevelEnabled;


      public:
        HiHatProgPageState(StateMachine* i_parentState);
        virtual ~HiHatProgPageState();

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();
        void updateHeader();
        void updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, std::string& o_strId, bool i_reassignPdlId);
        bool isLevelValueInUse(uint8_t i_newLevel);
        void updateAutolevel();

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

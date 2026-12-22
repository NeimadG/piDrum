/*
 * ProgPageState.h
 *
 *  Created on: 16 d�c. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_HHPEDALPAGE_H_
#define SRC_UNO_PAGES_HHPEDALPAGE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace HHPDL
  {
    class HHPedalPage : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_NEW_SOUND,
          P_ITEM_NAME,
          P_NOTE_NAME,
          P_NOTE_ID,
          P_CLOSE_VELOCITY,
          P_HIT_VELOCITY,

          P_LABEL_MIN,
          P_MIN_VELOCITY,
          P_VOL_MIN_VEL,
          P_LABEL_MAX,
          P_MAX_VELOCITY,
          P_VOL_MAX_VEL,
          P_LABEL_OPEN,
          P_NIV_OPEN,
          P_LABEL_CLOSE,
          P_NIV_CLOSE,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EItemIndex
        {
          II_FILE, //dans l'ordre de appendGroup()
          II_VOLUME,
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

        float _minLevel;
        float _maxLevel;
        float _volumeMinLevel;
        float _volumeMaxLevel;
        int32_t _closeLevel;
        int32_t _openLevel;


      public:
        HHPedalPage(StateMachine* i_parentState);
        virtual ~HHPedalPage();

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();
        void updateHeader();
        bool setNewSound(uint32_t i_nodeId, SLogicalGroup& i_loGrp);
        void updateData();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();

      public:
        virtual void handleMessage(const QMessage& i_qm);
    };
  };
};

#endif /* SRC_UNO_PAGES_HHPEDALPAGE_H_ */

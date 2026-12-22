/*
 * HiHatLvlPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_HIHATLVLPAGESTATE_H_
#define SRC_UNO_PAGES_HIHATLVLPAGESTATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace HHPROGLVL
  {
    class HiHatLvlPageState : public PageWithList
    {
      public:
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_NEW_SOUND,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EItemIndex
        {
          II_SOUND, //dans l'ordre de appendGroup()
          II_VOLUME,
        };
        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_VOLUME
        };
        enum EStrValue //dans le meme ordre que appendNewGroup
        {
          IS_FILE
        };
        enum ENewSoundType
        {
          NST_NONE,
          NST_NEW,
          NST_UPDATE,
        };

        ENewSoundType _newSound;

      public:
        HiHatLvlPageState(StateMachine* i_parentState);
        virtual ~HiHatLvlPageState();

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        //virtual void onPageExit();
    };
  };
};

#endif /* SRC_UNO_PAGES_HIHATLVLPAGESTATE_H_ */

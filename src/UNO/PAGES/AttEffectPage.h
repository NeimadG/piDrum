/*
 * HiHatProgPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_ATTACK_EFFECT_H_
#define SRC_UNO_PAGES_ATTACK_EFFECT_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace ATTACK_EFFECT
  {
    class AttEffectPage : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        typedef std::map<uint32_t, pugi::xml_node> NodeIdMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_EFFECT_NAME,
          P_GAIN_dB_DEFAULT,
          P_DURATION_DEFAULT,


          P_FIRST_GROUP_ITEM,
        };

      private:

        enum ESelectType
        {
          ST_ELEM_SELECTION,
          ST_PARAM_SELECTION
        };

        enum EItemIndex
        {
          II_NAME, //dans l'ordre de appendGroup()
          II_USE,
          II_GAIN,
          II_DURATION,
        };

        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_USE,
          IV_GAIN_dB, //entier en dixiemes de dB
          IV_DURATION,
        };

        enum EStringValue //dans le meme ordre que appendNewGroup
        {
          IS_NAME,
        };

        logGrpMap      _logicalGroupMaps;
        ESelectType    _selectionType;

      private:
        NodeIdMap      _nodeIdMap;


      public:
        AttEffectPage(StateMachine* i_parentState);
        virtual ~AttEffectPage();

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

#endif /* SRC_UNO_PAGES_KITPAGELIST_H_ */

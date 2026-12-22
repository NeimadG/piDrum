/*
 * HiHatProgPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_KITPAGELIST_H_
#define SRC_UNO_PAGES_KITPAGELIST_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace KITPROG
  {
    class KitPageState : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;
        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_KITNAME,
          P_VOLUME,
          P_ADD_ITEM,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EgrpType
        {
          GT_UNKNOWN,
          GT_SIMPLE,
          GT_HIHAT,
          GT_GROUP,
          GT_PEDAL,
        };

        enum ESelectType
        {
          ST_ELEM_SELECTION,
          ST_PARAM_SELECTION
        };

        enum EItemIndex
        {
          II_NAME, //dans l'ordre de appendGroup()
          II_VOLUME,
          II_PAN,
        };

        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_VOLUME,
          IV_PAN,

          IV_TYPE, //utilise uniquement pour typer le groupe
        };

        enum EStringValue //dans le meme ordre que appendNewGroup
        {
          IS_NAME,
        };

        logGrpMap      _logicalGroupMaps;
        ESelectType    _selectionType;


      public:
        KitPageState(StateMachine* i_parentState);
        virtual ~KitPageState();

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

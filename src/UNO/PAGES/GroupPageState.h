/*
 * HiHatProgPageState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_PAGES_GROUPPAGELIST_H_
#define SRC_UNO_PAGES_GROUPPAGELIST_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "PageWithList.h"

namespace ISM
{
  namespace GRPPROG
  {
    class GroupPageState : public PageWithList
    {
      public:
        typedef std::map<uint8_t, LogicalGroups*> logGrpMap;

        enum EParams
        {
          P_TITLE = P_FIRST_SPECIFIC_ITEM,
          P_HIT_INFO,
          P_GROUPNAME,
          P_ADD_GROUP,
          P_NOTE_NAME,
          P_NOTE_ID,

          P_FIRST_GROUP_ITEM,
        };

      private:
        enum EgrpType
        {
          GT_UNKNOWN,
          GT_SIMPLE,
          GT_HIHAT,
        };

        enum ESelectType
        {
          ST_ELEM_SELECTION,
          ST_PARAM_SELECTION,
          ST_LAW_EDITOR,
        };

        enum EItemIndex
        {
          II_MIN,//dans l'ordre de appendGroup()
          II_MAX,
          II_NAME,
          II_DELETE
        };

        enum EI32Value //dans le meme ordre que appendNewGroup
        {
          IV_MIN,
          IV_MAX,

          IV_TYPE, //utilise uniquement pour typer le groupe
        };

        enum EStringValue //dans le meme ordre que appendNewGroup
        {
          IS_NAME,
        };

        logGrpMap      _logicalGroupMaps;
        ESelectType    _selectionType;
        Line           _cursor;
        Line           _hitCursor;
        bool           _cursorDisplayed;
        bool           _hitInfoDisplayed;
        int32_t        _lawSelectId;
        uint32_t       _pointIndex;
        NoteList       _noteList;
        bool           _doRemoveSavedLaws;


      public:
        GroupPageState(StateMachine* i_parentState);
        virtual ~GroupPageState();

        void handleMessage(const QMessage& i_qm);

      private:
        virtual void appendGroup();
        virtual void appendNewGroup(pugi::xml_node i_node);
        virtual void updateItem(SGroup& io_grp, SLogicalGroup& io_logicalGrp);
        void rebuildSelectionList();
        uint8_t vol2FrameCoordX(uint8_t i_x);
        uint8_t vol2FrameCoordY(float i_y);
        void lawSelection(uint32_t i_id, bool doDraw = true);
        void updateVolumeLaw(SLogicalGroup& i_law);
        void refreshLaws();

        void refreshNoteList();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onSelection();
        virtual void onPageEntry();
        virtual void onPageExit();
    };
  };
};

#endif /* SRC_UNO_PAGES_KITPAGELIST_H_ */

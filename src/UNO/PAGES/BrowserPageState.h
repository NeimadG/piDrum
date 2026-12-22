

#ifndef SRC_UNO_PAGES_BROWSERPAGESTATE_H_
#define SRC_UNO_PAGES_BROWSERPAGESTATE_H_

#include "UnoBaseState.h"
#include "../../Context.h"
#include "../../utils.h"

namespace ISM
{
  namespace BROWSE
  {
    class BrowserPageState : public UnoBaseState
    {
      private:
        struct SLogicalGroup
        {
            std::string     label;
            uint8_t         color[3];
            bool            isDir;

            SLogicalGroup(std::string i_label, bool i_isDir):
              label(i_label), isDir(i_isDir){}
        };

        typedef std::map<ItemBase*, int32_t> ItemIndexMap;
        typedef std::pair<ItemBase*, int32_t> ItemIndexPair;
        struct SGroup
        {
          Text*           pLabel;
          ItemIndexMap    itemIndexMap;
          SLogicalGroup*  pLogicalGroup;

          SGroup(Text* i_pLabel):
            pLabel(i_pLabel),
            pLogicalGroup(NULL){}
        };
        typedef std::vector<SGroup> Groups;
        typedef std::vector<SLogicalGroup> LogicalGroups;

      public:
        enum EParams
        {
          P_TITLE = CI_NUMBER,
          P_SPEAKER,
          P_SPEAKER_CROSS,
          P_SCROLLBAR,
          P_FIRST_GROUP,
        };

      private:
        Groups        _groups;
        uint32_t      _groupLastIndex;
        LogicalGroups _logicalGroups;
        int32_t       _firstLogicalGroup;
        int32_t       _highestFirstLogicalGroup;
        StringSet     _dirs;
        StringSet     _files;

      public:
        BrowserPageState(StateMachine* i_parentState);
        virtual ~BrowserPageState();


      public:
        virtual void onTimer(FWK::IoTimerId i_id);

      private:
        void appendGroup();
        void appendGroup(std::string i_path, bool i_isDir);
        void rebuildSelectionList();
        int32_t updateGroupDisplay(bool i_scrollDown);
        void scrollToExtr(bool i_toTop);
        void deleteGroupItems();
        void clearGroupItems();
        void rebuildPage();
        void onPreviewTimer();
        void newPage(std::string i_toSelect);
        void doQuit();
        void applyPagePosition();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit();
        virtual void onEndCom();

      public:
        virtual void handleMessage(const QMessage& i_qm);
    };
  };
};

#endif

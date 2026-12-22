

#ifndef SRC_UNO_PAGES_RENAMEPAGESTATE_H_
#define SRC_UNO_PAGES_RENAMEPAGESTATE_H_

#include "UnoBaseState.h"

namespace ISM
{
  namespace RNM
  {
    class RenamePageState : public UnoBaseState
    {
      public:
        enum EParams
        {
          P_TITLE  = CI_NUMBER,
          P_STRING,
          P_SELECTOR
        };


      protected:
        std::string         _string;
        const std::string   _charList;
        int32_t             _charIndex;
        int32_t             _charListIndex;
        std::string         _selectorString;




      public:
        RenamePageState(StateMachine* i_parentState);
        virtual ~RenamePageState();

      private:
        void updateSelectorString();

      protected:
        virtual void handleData(const ParamValue& i_field);

        virtual void onPageEntry();
        virtual void onPageExit();

    };
  };
};

#endif

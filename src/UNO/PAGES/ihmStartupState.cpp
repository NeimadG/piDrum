/*
 * hmStartupState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "ihmStartupState.h"
#include "IhmStateMachine.h"
#include "../Context.h"

#include "Text.h"

extern bool gTraces;

namespace ISM
{
  namespace STARTUP
  {
    ihmStartupState::ihmStartupState(StateMachine* i_parentState):
        UnoBaseState("ihmStartupState", i_parentState)
    {
      _commonItemsSelection.push_back(CI_BACKGROUND);

      _specItems.push_back(new Text(10, 50, 0, 0, false, "piDrum", 4, 255, 255, 255));
      if(gTraces)
      {
        _specItems.push_back(new Text(10, 100, 0, 0, false, "traces", 1, 255, 255, 255));
      }
    }

    ihmStartupState::~ihmStartupState()
    {
      // TODO Auto-generated destructor stub
    }

    void ihmStartupState::onPageEntry()
    {

    }


    void ihmStartupState::handleData(const ParamValue& /*i_field*/)
    {
      //RAF
    }

    void ihmStartupState::onEndCom()
    {


      static uint8_t col = 255;
      static bool quitPage = false;

      if(quitPage == false)
      {
        if(col >= 5)
        {
          col -= 5;

          if(_specItems.size() != 0)
          {
            for(ItemBasePtrArray::iterator it = _specItems.begin() ; it != _specItems.end() ; ++it)
            {
              ItemBase& item = *(*it);
              if(item.getType() == ItemBase::IT_TEXT)
              {
                Text& textItem = *static_cast<Text*>(&item);
                textItem.setColor(col, col, col);
              }
            }
          }

          drawItems();
          launchComm();
        }
        else
        {
          //effacer le texte
          if(_specItems.size() != 0)
          {
            for(ItemBasePtrArray::iterator it = _specItems.begin() ; it != _specItems.end() ; ++it)
            {
              ItemBase& item = *(*it);
              if(item.getType() == ItemBase::IT_TEXT)
              {
                Text& textItem = *static_cast<Text*>(&item);
                textItem.setColor(255, 255, 255);
              }
            }
          }
          drawItems();
          launchComm();

          quitPage = true;
        }
      }
      else
      {
        //preparer la page principale
        setParentState(IhmStateMachine::ISM_AUDIO);

        QMessage msgConfig;
        if(Context::getInstance()._useSynth == true)
        {
          msgConfig.id = MID_ENABLE_SYNTH;
        }
        else
        {
          msgConfig.id = MID_DISABLE_SYNTH;
        }
        qsend(Context::getInstance()._configManagerQueue, msgConfig);
      }
    }

    void ihmStartupState::onPageExit()
    {

    }
  };
};


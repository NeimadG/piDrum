/*
 * MainPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "MainPageState.h"
#include "../../Context.h"

namespace ISM
{
  namespace MAIN
  {

    MainPageState::MainPageState(StateMachine* i_parentState):
          UnoBaseState("MainPageState", i_parentState)
    {
      // TODO Auto-generated constructor stub

    }

    MainPageState::~MainPageState()
    {
      // TODO Auto-generated destructor stub
    }

    void MainPageState::handleData(const ParamValue& /*i_field*/)
    {
      //RAF
    }

    void MainPageState::onPageEntry()
    {

    }
  };

} /* namespace ISM */

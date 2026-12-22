/*
 * StateMachine.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <StateMachine.h>

StateMachine::StateMachine(const char* i_name, StateMachine* i_parentState, uint32_t i_nStates):
  _pParentState(i_parentState),
  _currentState(NULL),
  _name(i_name)
{
  if(i_nStates != 0)
  {
    _states.reserve(i_nStates);
  }
}

StateMachine::~StateMachine()
{
  for(StatesArray::iterator i = _states.begin() ; i != _states.end() ; ++i)
  {
    if(*i != NULL)
    {
      delete *i;
      *i = NULL;
    }
  }
}

void StateMachine::addState(StateMachine* i_pState)
{
  _states.push_back(i_pState);
}


void StateMachine::deactivate()
{
  RecursiveExit();
  _currentState = NULL;
}

void StateMachine::setState(uint32_t i_stateIndex)
{
  RecursiveExit();

  if(i_stateIndex < _states.size())
  {
    _currentState = _states[i_stateIndex];
    _currentState->onEntry();
  }
  else
  {
    _currentState = NULL;
  }
}

void StateMachine::setParentState(uint32_t i_stateIndex)
{
  if(_pParentState != NULL)
  {
    _pParentState->setState(i_stateIndex);
  }
}

void StateMachine::onExecute()
{

}

void StateMachine::RecursiveExit()
{
  if(_currentState != NULL)
  {
    _currentState->RecursiveExit();
    _currentState->onExit();
  }
}

StateMachine* StateMachine::getDeepestState()
{
  StateMachine* pState = this;
  if(_currentState != NULL)
  {
    pState = _currentState->getDeepestState();
  }
  return pState;
}

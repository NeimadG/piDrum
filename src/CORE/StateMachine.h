/*
 * StateMachine.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_CORE_STATEMACHINE_H_
#define SRC_CORE_STATEMACHINE_H_

#include <vector>
#include <stdint.h>
#include <stdlib.h>

class StateMachine
{
  private:
    typedef std::vector<StateMachine*> StatesArray;

  public:
  StateMachine(const char* i_name, StateMachine* i_pParentState = NULL, uint32_t i_nStates = 0);
  virtual ~StateMachine();

  private:
    StateMachine* _pParentState;
    StatesArray   _states;
    StateMachine* _currentState;

  protected:
    const char*   _name;

    void addState(StateMachine* i_pState);

  public:
    void setState(uint32_t i_stateIndex);
    void setParentState(uint32_t i_stateIndex);
    void deactivate();

  protected:
    virtual void onEntry() = 0;
    virtual void onExit()  = 0;
    virtual void onExecute();
    StateMachine* getDeepestState();

  private:
    void RecursiveExit();
};

#endif /* SRC_CORE_STATEMACHINE_H_ */

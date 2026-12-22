/*
 * RenamePageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "RenamePageState.h"
#include "../../Context.h"

#define CHAR_LIST "_- "
namespace ISM
{
  namespace RNM
  {
    RenamePageState::RenamePageState(StateMachine* i_parentState):
          UnoBaseState("RenamePageState", i_parentState),
          _charList(CHAR_LIST),
          _charIndex(0),
          _charListIndex(-1)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,      new Text(30,  2,  60, 16, false, "renommer", 2, 0, 0, 0));
      addItem(P_STRING,     new Text( 5, 35, 130, 16, false,        ".", 2, 0, 0, 0));
      addItem(P_SELECTOR,   new Text( 5, 45, 130, 16, false,        ".", 2, 0, 0, 0));

      //creation de la liste de selection
      _selectionList.clear();
    }

    RenamePageState::~RenamePageState()
    {
    }

    void RenamePageState::updateSelectorString()
    {
      _selectorString.clear();
      if(_charIndex != 0)
      {
        for(int i = 0 ; i < _charIndex ; i++)
        {
          _selectorString += ' ';
        }
      }
      _selectorString += '.';
      updateText(P_SELECTOR, _selectorString);
      launchComm();
    }

    void RenamePageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.u8 == BTN_PUSH || i_field.u8 == BTN_LONG_REPEAT)
        {
          if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
          {
            int mod = -1;
            if(i_field.index == BTN_PLUS)
            {
              mod = 1;
            }

            if(_string.length() == 0)
            {
              _string    = _charList[0];
              _charIndex = 0;
            }
            else
            {
              char lims[] = {'A', 'Y', 'a', 'y', '0', '8'};
              if(mod == -1)
              {
                lims[0] = 'B';
                lims[1] = 'Z';
                lims[2] = 'b';
                lims[3] = 'z';
                lims[4] = '1';
                lims[5] = '9';
              }
              if(    (_string[_charIndex] >= lims[0] && _string[_charIndex] <= lims[1])
                  || (_string[_charIndex] >= lims[2] && _string[_charIndex] <= lims[3])
                  || (_string[_charIndex] >= lims[4] && _string[_charIndex] <= lims[5])
                  )
              {
                _string[_charIndex] += mod;
              }
              else
              {
                if(mod == 1)
                {
                  if(_string[_charIndex] == 'Z' || _string[_charIndex] == 'z')
                  {
                    _string[_charIndex] = '0';
                  }
                  else if(_string[_charIndex] == '9')
                  {
                    _charListIndex      = 0;
                    _string[_charIndex] = _charList[_charListIndex];
                  }
                  else if(_charListIndex == (int32_t)_charList.length() - 1)
                  {
                    _charListIndex = -1;
                    _string[_charIndex] = 'a';
                  }
                  else if(_charListIndex < (int32_t)_charList.length() - 1)
                  {
                    _charListIndex++;
                    _string[_charIndex] = _charList[_charListIndex];
                  }
                }
                else
                {
                  if(_string[_charIndex] == 'a' || _string[_charIndex] == 'A')
                  {
                    _charListIndex      = _charList.length() - 1;
                    _string[_charIndex] = _charList[_charListIndex];
                  }
                  else if(_string[_charIndex] == '0')
                  {
                    _string[_charIndex] = 'z';
                  }
                  else if(_charListIndex == 0)
                  {
                    _charListIndex = -1;
                    _string[_charIndex] = '9';
                  }
                  else if(_charListIndex > 0)
                  {
                    _charListIndex--;
                    _string[_charIndex] = _charList[_charListIndex];
                  }
                }
              }
            }
            updateText(P_STRING, _string);
          }
          else if(i_field.index == BTN_LEFT || i_field.index == BTN_RIGHT)
          {
            if(i_field.index == BTN_LEFT)
            {
              if(_charIndex > 0)
              {
                _charIndex--;
              }
            }
            else
            {
              if(_charIndex == (int32_t)_string.length() - 1)
              {
                _string += 'a';
              }
              _charIndex++;
            }
            updateText(P_STRING, _string);
            updateSelectorString();
          }
        }
        else if(i_field.u8 == BTN_PRESSED)
        {
          if(i_field.index == BTN_ESC)
          {
            if(_string.length() != 0)
            {
              if(_charIndex == (int32_t)_string.length() - 1)
              {
                _charIndex--;
                updateSelectorString();
              }
              _string = _string.substr(0, _string.length() - 1);
              updateText(P_STRING, _string);
            }
          }
          else if(i_field.index == BTN_ENTER && _string.length() != 0)
          {
            if(_string[_charIndex] >= 'a' && _string[_charIndex] <= 'z')
            {
              _string[_charIndex] -= 'a' - 'A';
            }
            else if(_string[_charIndex] >= 'A' && _string[_charIndex] <= 'Z')
            {
              _string[_charIndex] += 'a' - 'A';
            }
            updateText(P_STRING, _string);
          }
        }
        else if(i_field.u8 == BTN_LONG_PRESSED)
        {
          if(i_field.index == BTN_ESC)
          {
            Context::getInstance()._renameString.clear();
            setParentState(Context::getInstance()._sourcePageIndex);
          }
          else if(i_field.index == BTN_ENTER)
          {
            Context::getInstance()._renameString = _string;
            if(Context::getInstance()._renamedAttribute)
            {
              printf("Attribut %s\n", Context::getInstance()._renamedAttribute.as_string());
              Context::getInstance()._renamedAttribute.set_value(_string.c_str());
            }
            setParentState(Context::getInstance()._sourcePageIndex);
          }
        }
        launchComm();
      }
    }

    void RenamePageState::onPageEntry()
    {
      _charIndex     = 0;
      _charListIndex = -1;
      if(Context::getInstance()._renamedAttribute)
      {
        _string = Context::getInstance()._renamedAttribute.as_string();
      }
      else
      {
        _string = Context::getInstance()._renameString;
      }

      if(_string.length() != 0)
      {
        _charIndex = _string.length() - 1;
      }
      //mise a jour des differents elements

      //chaine de caracteres
      updateText(P_STRING, _string);
      updateSelectorString();

      launchComm();
    }

    void RenamePageState::onPageExit()
    {
      clearAllItems();
    }
  };

} /* namespace ISM */

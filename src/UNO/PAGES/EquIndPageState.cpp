/*
 * EquIndPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "EquIndPageState.h"
#include "../../Context.h"
#include "../../utils.h"
#include <iomanip>
#include <math.h>
#include <sstream>

#define BG_HEIGHT    58
#define BG_TOP       67
#define BG_LABEL_TOP 55

#define BAND_RANGE_dB 24.0f
#define BAND_dB_MIN   12.0f


namespace ISM
{
  namespace EQUIND
  {
    EquIndPageState::EquIndPageState(StateMachine* i_parentState):
          UnoBaseState("EquIndPageState", i_parentState),
          _currentInstrumentOffset(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,       new Text( 15,  2,  60, 16, false, "egalisation", 2, 0, 0, 0));
      addItem(P_EFFECT_NAME, new Text( 20, 23, 120, 16,  true,          "Ag", 2, 0, 0, 0));
      addItem(P_INSTNAME,    new Text( 20, 42, 120, 16,  true,            "", 2, 0, 0, 0));

      //bandes de l'egaliseur
      #define SPACING 15
      for(int i = 0 ; i < 3 ; i++)
      {
        std::ostringstream ostr;
        ostr << "band" << (i+1);
        addBargraphItem(P_EQBAND1 + i, new Bargraph(45 + i*(10+SPACING), BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 190, 0), ostr.str());
      }

      addItem(P_CHECKBOX_USEEQ, new Checkbox(5, 43, 10, false, false, 0, 0, 0,   0, 0, 255));


      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_CHECKBOX_USEEQ);
      _selectionList.push_back(P_INSTNAME);
      _selectionList.push_back(P_EQBAND1);
      _selectionList.push_back(P_EQBAND2);
      _selectionList.push_back(P_EQBAND3);
      _selectionList.push_back(P_EFFECT_NAME);
    }

    EquIndPageState::~EquIndPageState()
    {
      // TODO Auto-generated destructor stub
    }

    void EquIndPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          //changer de page
          setParentState(IhmStateMachine::ISM_EFFECT_PAGE);
        }
        else if(manageSelection(i_field) == false)
        {
          switch(_selectedItemID)
          {
            case P_EQBAND1:
            case P_EQBAND2:
            case P_EQBAND3:
              {
                SBargraphCtx& ctx = _bargraphCtxMap[_selectedItemID];
                if(ctx.pBg != NULL)
                {
                  if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
                  {
                    float sign = 1.0f;
                    if(i_field.index == BTN_MINUS)
                    {
                      sign = -1.0f;
                    }

                    if(i_field.u8 == BTN_MID_REPEAT)
                    {
                      sign *= 2.0f;
                    }
                    else if(i_field.u8 == BTN_LONG_REPEAT)
                    {
                      sign *= 4.0f;
                    }

                    float newValue = ctx.pBg->getValue() * 100.0f + sign;
                    if(newValue > 100.0f)
                    {
                      newValue = 100.0f;
                    }
                    else if(newValue < 0.0f)
                    {
                      newValue = 0.0f;
                    }

                    updateBarGraph(*ctx.pBg, newValue);
                    launchComm();

                    pugi::xml_attribute att;
                    switch(_selectedItemID)
                    {
                      case P_EQBAND1:
                        att = _currentInstrumentEffect.attribute("eq_b1");
                        break;

                      case P_EQBAND2:
                        att = _currentInstrumentEffect.attribute("eq_b2");
                        break;

                      case P_EQBAND3:
                        att = _currentInstrumentEffect.attribute("eq_b3");
                        break;
                    }

                    att.set_value(bgToParam(newValue));

                    Context::getInstance().applyInstEq(_currentInstrumentOffset,
                                                       _currentInstrumentEffect.attribute("use_eq").as_bool(),
                                                       _currentInstrumentEffect.attribute("eq_b1").as_float(),
                                                       _currentInstrumentEffect.attribute("eq_b2").as_float(),
                                                       _currentInstrumentEffect.attribute("eq_b3").as_float());
                  }
                  else
                  {
                    if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                    {
                      _currentInstrumentEffect.attribute("use_eq").set_value(! _currentInstrumentEffect.attribute("use_eq").as_bool());
                      Context::getInstance().applyInstEq(_currentInstrumentOffset,
                                                         _currentInstrumentEffect.attribute("use_eq").as_bool(),
                                                         _currentInstrumentEffect.attribute("eq_b1").as_float(),
                                                         _currentInstrumentEffect.attribute("eq_b2").as_float(),
                                                         _currentInstrumentEffect.attribute("eq_b3").as_float());



                      //mettre a jour la valeur sur l'interface
                      updateCheckBox(P_CHECKBOX_USEEQ, _currentInstrumentEffect.attribute("use_eq").as_bool());
                      launchComm();
                    }
                  }
                }
              }
              break;

            case P_CHECKBOX_USEEQ:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _currentInstrumentEffect.attribute("use_eq").set_value(! _currentInstrumentEffect.attribute("use_eq").as_bool());
                Context::getInstance().applyInstEq(_currentInstrumentOffset,
                                                   _currentInstrumentEffect.attribute("use_eq").as_bool(),
                                                   _currentInstrumentEffect.attribute("eq_b1").as_float(),
                                                   _currentInstrumentEffect.attribute("eq_b2").as_float(),
                                                   _currentInstrumentEffect.attribute("eq_b3").as_float());



                //mettre a jour la valeur sur l'interface
                updateCheckBox(P_CHECKBOX_USEEQ,  _currentInstrumentEffect.attribute("use_eq").as_bool());
                launchComm();
              }
              break;

            case P_INSTNAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                _currentInstrumentEffect.attribute("use_eq").set_value(! _currentInstrumentEffect.attribute("use_eq").as_bool());
                Context::getInstance().applyInstEq(_currentInstrumentOffset,
                                                   _currentInstrumentEffect.attribute("use_eq").as_bool(),
                                                   _currentInstrumentEffect.attribute("eq_b1").as_float(),
                                                   _currentInstrumentEffect.attribute("eq_b2").as_float(),
                                                   _currentInstrumentEffect.attribute("eq_b3").as_float());

                //mettre a jour la valeur sur l'interface
                updateCheckBox(P_CHECKBOX_USEEQ,  _currentInstrumentEffect.attribute("use_eq").as_bool());
              }
              else if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS ) && i_field.u8 == BTN_PRESSED)
              {
                if(i_field.index == BTN_PLUS)
                {
                  _currentInstrument = Context::getInstance().nextInstrument(_currentInstrument);
                  if(!_currentInstrument)
                  {
                    _currentInstrumentOffset = 0;
                    _currentInstrument       = Context::getInstance().firstInstrument();
                  }
                  else
                  {
                    _currentInstrumentOffset++;
                  }
                }
                else
                {
                  if(_currentInstrumentOffset == 0)
                  {
                    _currentInstrumentOffset = Context::getInstance().countInstruments() - 1;
                    _currentInstrument       = Context::getInstance().firstInstrument(true);
                  }
                  else
                  {
                    _currentInstrument = Context::getInstance().nextInstrument(_currentInstrument, false);
                    _currentInstrumentOffset--;

                    if(!_currentInstrument)
                    {
                      _currentInstrumentOffset = Context::getInstance().countInstruments() - 1;
                      _currentInstrument       = Context::getInstance().firstInstrument(true);
                    }
                  }
                }

                if(_currentInstrument)
                {
                  updateText(P_INSTNAME, _currentInstrument.attribute("name").as_string());

                  _currentInstrumentEffect = Context::findNodeByName(_currentInstrument.child("effects"),
                                                                     "effect",
                                                                     Context::getInstance()._effectNode.attribute("active").as_string());
                  updateItems();

                }
              }

              launchComm();
              break;
          }
        }
      }
    }

    void EquIndPageState::onPageEntry()
    {
      //mise a jour des differents elements

      //recherche du premier instrument
      _currentInstrument       = Context::getInstance().firstInstrument();
      _currentInstrumentOffset = 0;

      //si pas de noeud trouve, quitter
      if(!_currentInstrument)
      {
        setParentState(IhmStateMachine::ISM_EFFECT_PAGE);
      }
      else
      {
        //nom de l'instrument en cours
        updateText(P_INSTNAME, _currentInstrument.attribute("name").as_string());

        _currentInstrumentEffect = Context::findNodeByName(_currentInstrument.child("effects"),
                                                           "effect",
                                                           Context::getInstance()._effectNode.attribute("active").as_string());

        updateItems();

        //selectionner l'instrument en cours
        selectItem(P_INSTNAME);
      }

      launchComm();
    }

    void EquIndPageState::onPageExit()
    {
      clearAllItems();
    }

    void EquIndPageState::updateItems()
    {
      if(_currentInstrumentEffect)
      {
        bool cb_status = _currentInstrumentEffect && _currentInstrumentEffect.attribute("use_eq") && _currentInstrumentEffect.attribute("use_eq").as_bool();
        updateCheckBox(P_CHECKBOX_USEEQ, cb_status);

        updateBarGraph(P_EQBAND1, paramToBG(_currentInstrumentEffect.attribute("eq_b1").as_float()));
        updateBarGraph(P_EQBAND2, paramToBG(_currentInstrumentEffect.attribute("eq_b2").as_float()));
        updateBarGraph(P_EQBAND3, paramToBG(_currentInstrumentEffect.attribute("eq_b3").as_float()));
      }
    }

    uint32_t EquIndPageState::paramToBG(float i_fValue)
    {
      float res = 0;
      if(i_fValue > 0)
      {
        res = (( (10.0f * log10(i_fValue)) + BAND_dB_MIN) / BAND_RANGE_dB) * 100.0f;
      }

      return std::min(100.0f, std::max(0.0f, res));
    }

    float EquIndPageState::bgToParam(uint32_t i_value)
    {
      float res = 0.0f;
      if(i_value >= 1)
      {
        res = pow(10.0f, (((i_value * 0.01f) * BAND_RANGE_dB) - BAND_dB_MIN) * 0.1f);
      }

      return res;
    }

    void EquIndPageState::onEndCom()
    {
    }
  };

} /* namespace ISM */

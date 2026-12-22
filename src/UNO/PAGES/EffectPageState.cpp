/*
 * EffectPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "EffectPageState.h"
#include "../../Context.h"
#include <sstream>

#define BG_HEIGHT    66
#define BG_LABEL_TOP 38
#define BG_TOP       (BG_LABEL_TOP + 13)
#define ATTACK_TXT_TOP_1 (BG_TOP + BG_HEIGHT + 2)
#define ATTACK_TXT_TOP_2 (ATTACK_TXT_TOP_1 + 9)

namespace ISM
{
  namespace EFFECT
  {
    EffectPageState::EffectPageState(StateMachine* i_parentState):
          UnoBaseState("EffectPageState", i_parentState),
          _gain(0),
          _duration(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,      new Text( 50,  2,  60, 16, false, "effet", 2, 0, 0, 0));

      addItem(P_NEW_EFFECT, new Text(144, 24,  10, 12, false, "+", 2, 0, 128, 0));

      addItem(P_EFFECTNAME, new Text( 21, 27, 120,  8,  true,      "", 1, 0, 0, 0));

      addItem(P_CHECKBOX,   new Checkbox(5, 25, 10, false, false, 0, 0, 0,   0, 0, 255));
      int x = 20;
#define SPACING 31

      _specItems.push_back( new Text(  x, BG_LABEL_TOP, 0, 0, false, "Size",  1, 0, 0, 0));
      addBargraphItem(P_BG_ROOMSIZE, new Bargraph( x + 7, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 255, 0), "roomsize");
      x += SPACING;

      _specItems.push_back( new Text( x, BG_LABEL_TOP, 0, 0, false, "Damp",  1, 0, 0, 0));
      addBargraphItem(P_BG_DAMPING,  new Bargraph( x + 7, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 255, 0), "damping");
      x += SPACING;

      _specItems.push_back( new Text( x - 3, BG_LABEL_TOP, 0, 0, false, "Width", 1, 0, 0, 0));
      addBargraphItem(P_BG_WIDTH,    new Bargraph( x + 7, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 255, 0), "width");
      x += SPACING;

      _specItems.push_back( new Text( x + 5, BG_LABEL_TOP, 0, 0, false, "Mix",   1, 0, 0, 0));
      addBargraphItem(P_BG_MIX,      new Bargraph(x + 7, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 255, 0), "mix");

      addItem(P_ATTACK_TITLE,    new Text(  1, ATTACK_TXT_TOP_1,  120, 16,  false, "Attaque", 1, 0, 0, 0));
      addItem(P_ATTACK_GAIN,     new Text( 45, ATTACK_TXT_TOP_1,   23,  7,  true, "00.0", 1, 0, 0, 0));
      addItem(P_ATTACK_LABEL_2,  new Text( 71, ATTACK_TXT_TOP_1, 120, 16,  false, "dB", 1, 0, 0, 0));
      addItem(P_ATTACK_DURATION, new Text( 87, ATTACK_TXT_TOP_1,  23,  7,  true, "0000", 1, 0, 0, 0));
      addItem(P_ATTACK_MS      , new Text(113, ATTACK_TXT_TOP_1, 120, 16,  false, "ms", 1, 0, 0, 0));
      addItem(P_EQ      ,        new Text(133, ATTACK_TXT_TOP_1,  23,  7,  false, "equ.", 1, 0, 0, 0));

      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_CHECKBOX);
      _selectionList.push_back(P_EFFECTNAME);
      _selectionList.push_back(P_NEW_EFFECT);
      _selectionList.push_back(P_BG_ROOMSIZE);
      _selectionList.push_back(P_BG_DAMPING);
      _selectionList.push_back(P_BG_WIDTH);
      _selectionList.push_back(P_BG_MIX);
      _selectionList.push_back(P_ATTACK_GAIN);
      _selectionList.push_back(P_ATTACK_DURATION);
      _selectionList.push_back(P_EQ);
    }

    EffectPageState::~EffectPageState()
    {
      // TODO Auto-generated destructor stub
    }

    void EffectPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          //changer de page
          setParentState(IhmStateMachine::ISM_AUDIO);
        }
        else if(manageSelection(i_field) == false)
        {
          switch(_selectedItemID)
          {
            case P_BG_DAMPING:
            case P_BG_ROOMSIZE:
            case P_BG_MIX:
            case P_BG_WIDTH:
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

//                    printf("mise a jour bargraph %s %f -> %f\n", ctx.groupName.c_str(), (ctx.pBg->getValue()) * 100.0f, newValue);

                    updateBarGraph(*ctx.pBg, newValue);
                    launchComm();

                    QMessage msg;
                    msg.u.f = ctx.pBg->getValue();

                    switch(_selectedItemID)
                    {
                      case P_BG_DAMPING:
                        msg.id = MID_SET_FREEVERB_DAMPING;
                        Context::getInstance()._currentEffectNode.attribute("damping").set_value(newValue * 0.01f);
                        break;

                      case P_BG_ROOMSIZE:
                        msg.id = MID_SET_FREEVERB_SIZE;
                        Context::getInstance()._currentEffectNode.attribute("roomsize").set_value(newValue * 0.01f);
                        break;

                      case P_BG_MIX:
                        msg.id = MID_SET_FREEVERB_MIX;
                        Context::getInstance()._currentEffectNode.attribute("mix").set_value(newValue * 0.01f);
                        break;

                      case P_BG_WIDTH:
                        msg.id = MID_SET_FREEVERB_WIDTH;
                        Context::getInstance()._currentEffectNode.attribute("width").set_value(newValue * 0.01f);
                        break;

                      default:
                        break;
                    }

                    qsend(Context::getInstance()._configManagerQueue, msg);
                  }
                  else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    Context::getInstance().updateEffect(!Context::getInstance().isAmbianceUsed());

                    //mettre a jour la valeur sur l'interface
                    updateCheckBox(P_CHECKBOX, Context::getInstance().isAmbianceUsed());
                    launchComm();
                  }
                }

              }
              break;


            case P_CHECKBOX:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                Context::getInstance().updateEffect(!Context::getInstance().isAmbianceUsed());

                //mettre a jour la valeur sur l'interface
                updateCheckBox(P_CHECKBOX, Context::getInstance().isAmbianceUsed());
                launchComm();
              }
              break;


            case P_ATTACK_DURATION:
            case P_ATTACK_GAIN:
              if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
              {
                if(i_field.u8 == BTN_PUSH || i_field.u8 == BTN_LOW_REPEAT || i_field.u8 == BTN_MID_REPEAT || i_field.u8 == BTN_LONG_REPEAT)
                {
                  Text* pText = static_cast<Text*>(_allItemsMap[_selectedItemID]);
                  uint32_t* pNewVal = NULL;
                  std::string attributeName;
                  std::ostringstream ostr;
                  uint32_t maxValue = 9999;
                  if(_selectedItemID == P_ATTACK_GAIN)
                  {
                    ostr.width(4);
                    ostr.fill(' ');
                    ostr.precision(1);
                    ostr << std::fixed;
                    pNewVal       = &_gain;
                    attributeName = "attack_gain";
                    maxValue      = 499;
                  }
                  else if(_selectedItemID == P_ATTACK_DURATION)
                  {
                    ostr.width(4);
                    ostr.fill(' ');
                    pNewVal       = &_duration;
                    attributeName = "attack_duration";
                  }

                  if(pNewVal != NULL)
                  {
                    int modifier = 0;
                    if(i_field.u8 == BTN_PUSH)
                    {
                      modifier = 1;
                    }
                    else if(i_field.u8 == BTN_MID_REPEAT)
                    {
                      modifier = 2;
                    }
                    else if(i_field.u8 == BTN_LONG_REPEAT)
                    {
                      modifier = 5;
                    }

                    if(i_field.index == BTN_MINUS)
                    {
                      if(*pNewVal < (uint32_t)modifier)
                      {
                        *pNewVal = 0;
                      }
                      else
                      {
                        *pNewVal -= modifier;
                      }
                    }
                    else
                    {
                      *pNewVal += modifier;
                      if(*pNewVal > maxValue)
                      {
                        *pNewVal = maxValue;
                      }
                    }


                    if(_selectedItemID == P_ATTACK_GAIN)
                    {
                      ostr << (*pNewVal) * 0.1f;
                    }
                    else
                    {
                      ostr << *pNewVal;
                    }

                    updateText(*pText, ostr.str());

                    //mise a jour de l'attribut XML
                    if(Context::getInstance()._currentEffectNode)
                    {
                      if(_selectedItemID == P_ATTACK_GAIN)
                      {
                        Context::getInstance()._currentEffectNode.attribute(attributeName.c_str()).set_value((*pNewVal) * 0.1f);
                      }
                      else
                      {
                        Context::getInstance()._currentEffectNode.attribute(attributeName.c_str()).set_value(*pNewVal);
                      }
                    }
                  }
                }
                else if(i_field.u8 == BTN_PRESSED || i_field.u8 == BTN_LONG_PRESSED)
                {
                  Context::getInstance().setDefaultAttackFactors();
                }

                launchComm();
              }

              else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //il faut effacer les elements
                clearAllItems();

                setParentState(IhmStateMachine::ISM_EFFECT_ATTACK_PROG_PAGE);
              }
              break;

            case P_EFFECTNAME:
            case P_NEW_EFFECT:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                Context::getInstance()._sourcePageIndex = IhmStateMachine::ISM_EFFECT_PAGE;

                //il faut effacer les elements
                clearAllItems();

                if(_selectedItemID == P_EFFECTNAME)
                {
                  Context::getInstance()._renameString = Context::getInstance()._currentEffectNode.attribute("name").as_string();
                }
                else
                {
                  Context::getInstance()._renameString     = Context::findNewName(Context::getInstance()._effectNode, "effet");
                }
                Context::getInstance()._renamedAttribute = pugi::xml_node();
                setParentState(IhmStateMachine::ISM_RENAME_PAGE);
              }
              else if(_selectedItemID == P_EFFECTNAME && i_field.u8 == BTN_PRESSED && (i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
              {
                Context::getInstance().changeEffect(i_field.index == BTN_PLUS);
                refreshAll();
              }
              break;

            case P_EQ:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //changer de page
                setParentState(IhmStateMachine::ISM_EQIND_PAGE);
              }
              break;
          }
        }
      }
    }


    void EffectPageState::onPageExit()
    {
      clearAllItems();
      launchComm();
    }

    void EffectPageState::onPageEntry()
    {
      if(Context::getInstance()._renameString.length() != 0)
      {
        if(_selectedItemID == P_NEW_EFFECT)
        {
          //s'assurer que le nom n'existe pas deja
          pugi::xml_node existingEffect = Context::findNodeByName(Context::getInstance()._effectNode, "effect", Context::getInstance()._renameString.c_str());
          if(existingEffect)
          {
            Context::getInstance()._renameString = Context::findNewName(Context::getInstance()._effectNode, Context::getInstance()._renameString.c_str());
          }

          Context::getInstance()._currentEffectNode = Context::getInstance()._effectNode.append_child("effect");
          Context::getInstance()._currentEffectNode.append_attribute("name").set_value(Context::getInstance()._renameString.c_str());

          Context::getInstance()._effectNode.attribute("active").set_value(Context::getInstance()._renameString.c_str());

          Context::getInstance().checkCurrentEffect();
        }
        else if(_selectedItemID == P_EFFECTNAME)
        {
          Context::getInstance().renameEffect(Context::getInstance()._renameString);
        }
        Context::getInstance()._renameString.clear();
      }

      selectItem(P_BG_ROOMSIZE);
      //mise a jour des differents elements

      refreshAll();
    }

    void EffectPageState::refreshAll()
    {
      updateCheckBox(P_CHECKBOX, Context::getInstance().isAmbianceUsed());

      updateBarGraph(P_BG_DAMPING,  Context::getInstance()._currentEffectNode.attribute("damping").as_float()  * 100.0f);
      updateBarGraph(P_BG_ROOMSIZE, Context::getInstance()._currentEffectNode.attribute("roomsize").as_float() * 100.0f);
      updateBarGraph(P_BG_MIX,      Context::getInstance()._currentEffectNode.attribute("mix").as_float()      * 100.0f);
      updateBarGraph(P_BG_WIDTH,    Context::getInstance()._currentEffectNode.attribute("width").as_float()    * 100.0f);

      updateText(P_EFFECTNAME, Context::getInstance()._currentEffectNode.attribute("name").as_string());

      _gain     = roundf(Context::getInstance()._currentEffectNode.attribute("attack_gain").as_float() * 10.0f);
      _duration = Context::getInstance()._currentEffectNode.attribute("attack_duration").as_uint();

      {
        std::ostringstream ostr;
        ostr.width(4);
        ostr.fill(' ');
        ostr.precision(1);
        ostr << std::fixed;
        ostr << _gain * 0.1f;
        updateText(P_ATTACK_GAIN, ostr.str());
      }

      {
        std::ostringstream ostr;
        ostr.width(4);
        ostr.fill(' ');
        ostr << _duration;
        updateText(P_ATTACK_DURATION, ostr.str());
      }

      launchComm();
    }

    void EffectPageState::onEndCom()
    {
    }
  };

} /* namespace ISM */

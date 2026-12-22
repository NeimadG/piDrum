/*
 * AttackProgPage.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <sstream>
#include <iomanip>
#include <../IhmStateMachine.h>
#include "AttackProgPage.h"
#include "../../Context.h"


namespace ISM
{
  namespace ATTACKPROG
  {

    AttackProgPage::AttackProgPage(StateMachine* i_parentState):
          UnoBaseState("AttackProgPage", i_parentState),
          _factor(1.0f),
          _duration(0)
    {
      _commonItemsSelection.push_back(CI_HEADER);

#define Y_LINE_1 30
#define Y_LINE_2 45
#define Y_LINE_3 60
#define Y_LINE_4 75
#define Y_LINE_1_LAST 106
#define Y_LINE_LAST 115

#define X_ROW_1 10
#define X_ROW_2 55
#define X_ROW_3 110

#define GRAY_COMPONENT 110


      addItem(P_TITLE,           new Text(43,  6,  78, 8, false,  "Attaque", 1, 0, 0, 0));

      addItem(P_T_LABEL     ,     new Text( X_ROW_1 + 10, Y_LINE_1,  60, 16, false, "t"       , 1, 0, 0, 0));
      addItem(P_GAIN_LABEL_0  ,     new Text( X_ROW_2 -  5, Y_LINE_1,  60, 16, false, "gain 0"  , 1, 0, 0, 0));
      addItem(P_GAIN_LABEL_128,     new Text( X_ROW_3 - 10, Y_LINE_1,  60, 16, false, "gain 128", 1, 0, 0, 0));

      addItem(P_T_0           ,     new Text( X_ROW_1, Y_LINE_2,  23, 7, false, "   0"    , 1, GRAY_COMPONENT, GRAY_COMPONENT, GRAY_COMPONENT));
      addItem(P_GAIN_0_0      ,     new Text( X_ROW_2, Y_LINE_2,  23, 7, false, "x.xx"    , 1, 0, 0, 0));
      addItem(P_GAIN_0_128    ,     new Text( X_ROW_3, Y_LINE_2,  23, 7, false, "x.xx"    , 1, 0, 0, 0));

      addItem(P_T_A           ,     new Text( X_ROW_1, Y_LINE_3,  23, 7, false, "xxxx"    , 1, 0, 0, 0));
      addItem(P_GAIN_A_0      ,     new Text( X_ROW_2, Y_LINE_3,  23, 7, false, "x.xx"    , 1, 0, 0, 0));
      addItem(P_GAIN_A_128    ,     new Text( X_ROW_3, Y_LINE_3,  23, 7, false, "x.xx"    , 1, 0, 0, 0));

      addItem(P_T_B           ,     new Text( X_ROW_1, Y_LINE_4,  23, 7, false, "xxxx"    , 1, 0, 0, 0));
      addItem(P_GAIN_B_0      ,     new Text( X_ROW_2, Y_LINE_4,  23, 7, false, "1.00"    , 1, GRAY_COMPONENT, GRAY_COMPONENT, GRAY_COMPONENT));
      addItem(P_GAIN_B_128    ,     new Text( X_ROW_3, Y_LINE_4,  23, 7, false, "1.00"    , 1, GRAY_COMPONENT, GRAY_COMPONENT, GRAY_COMPONENT));

      addItem(P_HELP          ,     new Text( 5, Y_LINE_1_LAST,  23, 7, false, "t=0:Suppr."    , 1, 0, 0, 0));
      addItem(P_HELP          ,     new Text( 5, Y_LINE_LAST,    23, 7, false, "ESC:Annuler  ENT:OK"    , 1, 0, 0, 0));

      _selectionList.clear();
      _selectionList.push_back(P_GAIN_0_0);
      _selectionList.push_back(P_GAIN_0_128);
      _selectionList.push_back(P_T_A);
      _selectionList.push_back(P_GAIN_A_0);
      _selectionList.push_back(P_GAIN_A_128);
      _selectionList.push_back(P_T_B);
    }

    AttackProgPage::~AttackProgPage()
    {
    }

    void AttackProgPage::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
        {
          AttackTable* pTable = new AttackTable(_existingAttack);
          if(!Context::getInstance().sendUpdtMsgPtr(MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT, (void*)pTable, Context::getInstance()._itemSelStack))
          {
            delete pTable;
          }

          clearAllItems();
          setParentState(Context::getInstance()._sourcePageIndex);
        }
        else
        {
          if(manageSelection(i_field) == false)
          {
            if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
            {
              pugi::xml_node node = Context::getInstance()._xmlNodeStack.top();

              //mise a jour de l'attribut XML
              if(node)
              {
                //suppression de l'attribut existant
                node.remove_child(node.child("attack"));

                //gestion suppression de la loi
                if(_setAttack[1].ms == 0)
                {
                  node.append_child("attack");
                }
                else
                {
                  node.append_copy(_setNode.child("attack"));
                }
              }
              else
              {
                printf("Noeud XML invalide\n");
              }

              clearAllItems();
              setParentState(Context::getInstance()._sourcePageIndex);
            }
            else
            {
              switch(_selectedItemID)
              {
                case P_GAIN_0_0:
                case P_GAIN_0_128:
                case P_GAIN_A_0:
                case P_GAIN_A_128:
                  if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
                  {
                    pugi::xml_node node = _setNode.child("attack");
                    float* pFloat       = NULL;
                    pugi::xml_attribute xmlAttribute;

                    switch(_selectedItemID)
                    {
                      case P_GAIN_0_0:
                        pFloat       = &_setAttack[0].gain_0;
                        xmlAttribute = node.child("p").attribute("g0");
                        break;
                      case P_GAIN_0_128:
                        pFloat       = &_setAttack[0].gain_128;
                        xmlAttribute = node.child("p").attribute("g128");
                        break;
                      case P_GAIN_A_0:
                        pFloat       = &_setAttack[1].gain_0;
                        xmlAttribute = node.child("p").next_sibling("p").attribute("g0");
                        break;
                      case P_GAIN_A_128:
                        pFloat       = &_setAttack[1].gain_128;
                        xmlAttribute = node.child("p").next_sibling("p").attribute("g128");
                        break;
                    }

                    if(pFloat != NULL)
                    {
                      float modifier = 0;
                      if(i_field.u8 == BTN_PUSH)
                      {
                        modifier = 0.01f;
                      }
                      else if(i_field.u8 == BTN_MID_REPEAT)
                      {
                        modifier = 0.03f;
                      }
                      else if(i_field.u8 == BTN_LONG_REPEAT)
                      {
                        modifier = 0.10f;
                      }

                      if(i_field.index == BTN_MINUS)
                      {
                        modifier *= -1;
                      }

                      *pFloat += modifier;
                      if(*pFloat >= 9.99f)
                      {
                        *pFloat = 9.99f;
                      }
                      else if(*pFloat < 0.0f)
                      {
                        *pFloat = 0.0f;
                      }

                      xmlAttribute.set_value(*pFloat);

                      std::ostringstream ostr;
                      ostr << std::fixed << std::setw( 4 ) << std::setprecision( 2 ) << *pFloat;
                      updateText(_selectedItemID, ostr.str());

                      launchComm();
                    }
                  }

                  break;

                case P_T_A:
                case P_T_B:
                  if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
                  {
                    pugi::xml_node node = _setNode.child("attack");
                    uint32_t* pUint32   = NULL;
                    pugi::xml_attribute xmlAttribute;

                    uint32_t minmax[2] = {0, 9999};

                    switch(_selectedItemID)
                    {
                      case P_T_A:
                        pUint32       = &_setAttack[1].ms;
                        xmlAttribute = node.child("p").next_sibling("p").attribute("t");

                        minmax[1] = _setAttack[2].ms - 1;
                        break;

                      case P_T_B:
                        pUint32       = &_setAttack[2].ms;
                        xmlAttribute = node.child("p").next_sibling("p").next_sibling("p").attribute("t");

                        minmax[0] = _setAttack[1].ms + 1;
                        break;
                    }

                    if(pUint32 != NULL)
                    {
                      int32_t modifier = 0;
                      if(i_field.u8 == BTN_PUSH)
                      {
                        modifier = 1;
                      }
                      else if(i_field.u8 == BTN_MID_REPEAT)
                      {
                        modifier = 3;
                      }
                      else if(i_field.u8 == BTN_LONG_REPEAT)
                      {
                        modifier = 10;
                      }

                      if(i_field.index == BTN_MINUS)
                      {
                        if(int32_t(*pUint32) >= modifier)
                        {
                          *pUint32 -= modifier;
                        }
                        else
                        {
                          *pUint32 = 0;
                        }

                        if(*pUint32 < minmax[0])
                        {
                          *pUint32 = minmax[0];
                        }

                      }
                      else
                      {
                        *pUint32 += modifier;
                        if(*pUint32 >= 9999)
                        {
                          *pUint32 = 9999;
                        }
                        else if(*pUint32 > minmax[1])
                        {
                          *pUint32 = minmax[1];
                        }
                      }

                      xmlAttribute.set_value(*pUint32);

                      std::ostringstream ostr;
                      ostr << std::setw( 4 ) << std::setfill(' ') << *pUint32;
                      updateText(_selectedItemID, ostr.str());

                      launchComm();
                    }
                  }
                  break;
              }

              AttackTable* pTable = new AttackTable(_setAttack);

              //gestion suppression de la table
              if(_setAttack[1].ms == 0)
              {
                pTable->clear();
              }

              if(!Context::getInstance().sendUpdtMsgPtr(MID_UPDATE_ATTACK_SIMPLE_INSTRUMENT, (void*)pTable, Context::getInstance()._itemSelStack))
              {
                delete pTable;
              }
            }
          }
        }
      }
    }

    void AttackProgPage::updateLawDisp()
    {
      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 2 ) << _setAttack[0].gain_0;
        updateText(P_GAIN_0_0, ostr.str());
      }
      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 2 ) << _setAttack[0].gain_128;
        updateText(P_GAIN_0_128, ostr.str());
      }


      {
        std::ostringstream ostr;
        ostr.width(4);
        ostr.fill(' ');
        ostr << _setAttack[1].ms;
        updateText(P_T_A, ostr.str());
      }
      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 2 ) << _setAttack[1].gain_0;
        updateText(P_GAIN_A_0, ostr.str());
      }
      {
        std::ostringstream ostr;
        ostr << std::fixed << std::setw( 4 ) << std::setprecision( 2 ) << _setAttack[1].gain_128;
        updateText(P_GAIN_A_128, ostr.str());
      }



      {
        std::ostringstream ostr;
        ostr.width(4);
        ostr.fill(' ');
        ostr << _setAttack[2].ms;
        updateText(P_T_B, ostr.str());
      }
    }

    void AttackProgPage::onPageEntry()
    {
      Context::printSelection("Selection a l'entree de la page attaque : ");

      pugi::xml_node node = Context::getInstance()._xmlNodeStack.top();

      _existingAttack.clear();
      Context::loadAttack(node.child("attack"), _existingAttack);

      _setAttack = _existingAttack;

      if(_setAttack.size() != 3)
      {
        _setAttack.clear();
        _setAttack.push_back(SAttackTablePoint(0, 1.0f, 1.0f));
        _setAttack.push_back(SAttackTablePoint(0, 1.0f, 1.0f));
        _setAttack.push_back(SAttackTablePoint(0, 1.0f, 1.0f));
      }

      Context::attackLawToNode(_setAttack, _setNode.append_child("attack"));

      selectItem(P_GAIN_0_0);

      updateLawDisp();

      launchComm();
    }

    void AttackProgPage::onPageExit()
    {
      Context::getInstance()._xmlNodeStack.pop();
    }
  };

} /* namespace ISM */

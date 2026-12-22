/*
 * ClickPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "ClickPageState.h"
#include "../../Context.h"
#include "../../utils.h"
#include <sstream>

#define DRAW_SUBDIV_X 50
#define DRAW_SUBDIV_Y 95

namespace ISM
{
  namespace CLICK
  {
    ClickPageState::ClickPageState(StateMachine* i_parentState):
          UnoBaseState("ClickPageState", i_parentState)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,          new Text( 27,   2,  60, 16, false,  "metronome", 2, 0, 0, 0));
      addItem(P_METRONOME_NAME, new Text( 20,  25, 130, 16,  true,   "--metr--", 2, 0, 0, 0));
      addItem(P_TEMPO,          new Text( 45,  45,  71, 28,  true,        "   ", 4, 0, 0, 0));
      addItem(P_BARLEN,         new Text(  7,  65,  22, 14,  true,          "4", 2, 0, 0, 0));
      addItem(P_SUBDIV,         new Text( 45,  85,  60, 40,  true,           "", 2, 0, 0, 0));
      addItem(P_VOLUME,         new Text(  7,  45,  34, 14,  true,        "100", 2, 0, 0, 0));

      addItem(P_ACTIVATE_CHKBX, new Checkbox(5, 28, 10, false, false, 0, 0, 0,   0, 0, 255));


      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_METRONOME_NAME);
      _selectionList.push_back(P_VOLUME);
      _selectionList.push_back(P_BARLEN);
      _selectionList.push_back(P_TEMPO);
      _selectionList.push_back(P_SUBDIV);

      //creer de quoi gerer l'unite de pulsation
      uint8_t lineColor[3] = {0,0,0};
      _pulseUnitDic[1] = new Line(20 + DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y, 20 + DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y + 23, lineColor);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[1]->addPoint(20 + DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[2] = new Line(10 + DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y, 10 + DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y + 23, lineColor);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 + 11, DRAW_SUBDIV_Y, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 + 11, DRAW_SUBDIV_Y + 23);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 20 +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  0, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 31, DRAW_SUBDIV_Y +  0);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  1, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 31, DRAW_SUBDIV_Y +  1);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  2, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 31, DRAW_SUBDIV_Y +  2);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  3, false);
      _pulseUnitDic[2]->addPoint(10 + DRAW_SUBDIV_X + 31, DRAW_SUBDIV_Y +  3);



      _pulseUnitDic[3] = new Line(DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y, DRAW_SUBDIV_X + 11, DRAW_SUBDIV_Y + 23, lineColor);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 + 11, DRAW_SUBDIV_Y, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 + 11, DRAW_SUBDIV_Y + 23);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 20 +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 + 11, DRAW_SUBDIV_Y, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 + 11, DRAW_SUBDIV_Y + 23);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 + 10, DRAW_SUBDIV_Y + 25, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 + 10, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  9, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  9, DRAW_SUBDIV_Y + 26);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  8, DRAW_SUBDIV_Y + 26, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  8, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  7, DRAW_SUBDIV_Y + 19, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  7, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  6, DRAW_SUBDIV_Y + 27, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  6, DRAW_SUBDIV_Y + 19);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  5, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  5, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  4, DRAW_SUBDIV_Y + 20, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  4, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  3, DRAW_SUBDIV_Y + 21, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  3, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  2, DRAW_SUBDIV_Y + 22, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  2, DRAW_SUBDIV_Y + 27);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  1, DRAW_SUBDIV_Y + 24, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 40 +  1, DRAW_SUBDIV_Y + 26);

      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  0, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 51, DRAW_SUBDIV_Y +  0);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  1, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 51, DRAW_SUBDIV_Y +  1);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  2, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 51, DRAW_SUBDIV_Y +  2);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 12, DRAW_SUBDIV_Y +  3, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 51, DRAW_SUBDIV_Y +  3);

      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 32 - 3, DRAW_SUBDIV_Y - 2 - 8, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 36 - 3, DRAW_SUBDIV_Y - 2 - 8);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 36 - 3, DRAW_SUBDIV_Y - 2 - 1);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 36 - 3, DRAW_SUBDIV_Y - 2 - 2, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 32 - 3, DRAW_SUBDIV_Y - 2 - 2);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 32 - 3, DRAW_SUBDIV_Y - 2 - 5, false);
      _pulseUnitDic[3]->addPoint(DRAW_SUBDIV_X + 36 - 3, DRAW_SUBDIV_Y - 2 - 5);


      //nom des metronomes
      //d'apres les valeurs de SClickConfig::EClickProfile
      _metronomeNames.push_back("Clic 1");
      _metronomeNames.push_back("Clic 2");
      _metronomeNames.push_back("Clic 3");
      _metronomeNames.push_back("Clic 4");
      _metronomeNames.push_back("Clic 5");
      _metronomeNames.push_back("Clic 6");
      _metronomeNames.push_back("Clic 7");
      _metronomeNames.push_back("Clic 8");
      _metronomeNames.push_back("Clic 9");
    }

    ClickPageState::~ClickPageState()
    {
      for(ItemPMap::iterator it = _pulseUnitDic.begin() ; it != _pulseUnitDic.end() ; ++it)
      {
        if(it->second != NULL)
        {
          delete it->second ;
          it->second = NULL;
        }
      }
    }

    void ClickPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        if(manageSelection(i_field) == false)
        {
          if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
          {
            Context::getInstance().toggleMetronome();

            //mettre a jour la valeur sur l'interface
            updateCheckBox(P_ACTIVATE_CHKBX,  Context::getInstance()._clickConfig.activated);
            launchComm();

          }
          else if(i_field.index == BTN_ESC && i_field.u8 == BTN_PRESSED)
          {
            //il faut effacer les elements
            clearAllItems();

            //effacer les notes de subdivision
            ItemPMap::iterator subDivIt = _pulseUnitDic.find(Context::getInstance()._clickConfig.subdiv);
            if(subDivIt != _pulseUnitDic.end())
            {
              drawLineItem(*(subDivIt->second), true);
            }

            //changer de page
            setParentState(IhmStateMachine::ISM_AUDIO);
          }
          else
          {
            switch(_selectedItemID)
            {
              case P_METRONOME_NAME:
                if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS ) && i_field.u8 == BTN_PRESSED)
                {
                  int currentProfile = (int)Context::getInstance()._clickConfig.profile;
                  if(i_field.index == BTN_PLUS)
                  {
                    currentProfile++;
                    if(currentProfile >= (int)SClickConfig::E_CLICK_NUM)
                    {
                      //le premier
                      currentProfile = 0;
                    }
                  }
                  else
                  {
                    if(currentProfile == 0)
                    {
                      //le dernier
                      currentProfile = (int)SClickConfig::E_CLICK_NUM - 1;
                    }
                    else
                    {
                      currentProfile--;
                    }
                  }
                  Context::getInstance()._clickConfig.profile = (SClickConfig::EClickProfile)currentProfile;
                  Context::getInstance()._clickNode.attribute("profile").set_value(currentProfile);

                  Context::getInstance().createNewMetronome();

                  //MAJ nom du metronome
                  if((uint32_t)Context::getInstance()._clickConfig.profile < _metronomeNames.size())
                  {
                    updateText(P_METRONOME_NAME, _metronomeNames[(uint32_t)Context::getInstance()._clickConfig.profile]);
                  }
                  else
                  {
                    updateText(P_METRONOME_NAME, "Defaut");
                  }

                  launchComm();
                }

                break;

              case P_ACTIVATE_CHKBX:
                if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                {
                  Context::getInstance().toggleMetronome();

                  //mettre a jour la valeur sur l'interface
                  updateCheckBox(P_ACTIVATE_CHKBX,  Context::getInstance()._clickConfig.activated);
                  launchComm();
                }
                break;

              case P_SUBDIV:
                if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
                {
                  ItemPMap::iterator subDivIt = _pulseUnitDic.find(Context::getInstance()._clickConfig.subdiv);
                  if(subDivIt == _pulseUnitDic.end())
                  {
                    subDivIt = _pulseUnitDic.begin();
                  }

                  if(subDivIt->second != NULL)
                  {
                    drawLineItem(*(subDivIt->second), true);
                  }

                  if(subDivIt != _pulseUnitDic.end())
                  {
                    if(i_field.index == BTN_PLUS)
                    {
                      ++subDivIt;

                      if(subDivIt == _pulseUnitDic.end())
                      {
                        subDivIt = _pulseUnitDic.begin();
                      }
                    }
                    else
                    {
                      if(subDivIt == _pulseUnitDic.begin())
                      {
                        //le dernier element
                        subDivIt = _pulseUnitDic.find(_pulseUnitDic.rbegin()->first);
                      }
                      else
                      {
                        --subDivIt;
                      }
                    }

                    if(subDivIt != _pulseUnitDic.end() && subDivIt->second != NULL)
                    {
                      drawLineItem(*(subDivIt->second), false);
                    }

                    Context::getInstance()._clickConfig.subdiv = subDivIt->first;

                    QMessage msg;

                    struct timeval period;
                    msg.id = MID_SET_CLICK_TEMPO;
                    Context::getInstance()._clickConfig.toPeriod(period);
                    msg.u.ul  = period.tv_sec;
                    msg.u2.ul = period.tv_usec;
                    qsend(Context::getInstance()._configManagerQueue, msg);

                    msg.id = MID_SET_CLICK_SND_MAPPING;
                    SndDefVector *sndMapping = new SndDefVector ;
                    Context::getInstance()._clickConfig.mapSounds(*sndMapping);
                    msg.u.pData = sndMapping;

                    if(qsend(Context::getInstance()._configManagerQueue, msg) == false)
                    {
                      delete (SndDefVector*)msg.u.pData;
                    }
                    launchComm();
                  }
                  else
                  {
                    Context::getInstance()._clickConfig.subdiv = 1;
                  }

                  Context::getInstance()._clickNode.attribute("subdiv").set_value(Context::getInstance()._clickConfig.subdiv);

                }
                break;

              case P_TEMPO:
              case P_VOLUME:
              case P_BARLEN:
                if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
                {
                  QMessage msg;

                  int maxValue = 999;
                  int minValue = 0;
                  int32_t* pIntValue = NULL;
                  switch(_selectedItemID)
                  {
                    case P_TEMPO:
                      msg.id = MID_SET_CLICK_TEMPO;
                      maxValue  = CLICK_MAX_TEMPO;
                      minValue  = 1;
                      pIntValue = &Context::getInstance()._clickConfig.tempo;
                      break;

                    case P_VOLUME:
                      msg.id = MID_SET_CLICK_VOLUME;
                      pIntValue = &Context::getInstance()._clickConfig.volume;
                      break;

                    case P_BARLEN:
                      maxValue  = 32;
                      minValue  =  1;
                      pIntValue = &Context::getInstance()._clickConfig.barLen;
                      msg.id = MID_SET_CLICK_SND_MAPPING;
                      break;
                  }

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
                    modifier *= -1;
                  }


                  *pIntValue += modifier;
                  if(*pIntValue > maxValue)
                  {
                    *pIntValue = maxValue;
                  }
                  else if(*pIntValue < minValue)
                  {
                    *pIntValue = minValue;
                  }

                  std::ostringstream ostr;

                  pugi::xml_attribute xmlattr;
                  switch(_selectedItemID)
                  {
                    case P_TEMPO:
                      {
                        ostr.width(3);
                        xmlattr = Context::getInstance()._clickNode.attribute("tempo");

                        struct timeval period;
                        Context::getInstance()._clickConfig.toPeriod(period);
                        msg.u.ul  = period.tv_sec;
                        msg.u2.ul = period.tv_usec;
                      }
                      break;

                    case P_VOLUME:
                      ostr.width(3);
                      xmlattr = Context::getInstance()._clickNode.attribute("vol");
                      msg.u.f = (float)Context::getInstance()._clickConfig.volume / 100.0f;
                      break;

                    case P_BARLEN:
                      ostr.width(2);
                      xmlattr = Context::getInstance()._clickNode.attribute("bar_length");
                      SndDefVector *sndMapping = new SndDefVector ;
                      Context::getInstance()._clickConfig.mapSounds(*sndMapping);
                      msg.u.pData = sndMapping;
                      break;
                  }
                  ostr << *pIntValue;
                  updateText(_selectedItemID, ostr.str());

                  //mise a jour de l'attribut XML
                  if(xmlattr)
                  {
                    xmlattr.set_value(*pIntValue);
                  }
                  else
                  {
                    printf("Noeud XML invalide\n");
                  }

                  if(qsend(Context::getInstance()._configManagerQueue, msg) == false && _selectedItemID == P_BARLEN)
                  {
                    delete (SndDefVector*)msg.u.pData;
                  }

                  launchComm();
                }

                break;
            }
          }
        }
      }
    }

    void ClickPageState::onPageEntry()
    {
      selectItem(P_TEMPO);

      //mise a jour des differents elements

      if((uint32_t)Context::getInstance()._clickConfig.profile < _metronomeNames.size())
      {
        updateText(P_METRONOME_NAME, _metronomeNames[(uint32_t)Context::getInstance()._clickConfig.profile]);
      }
      else
      {
        updateText(P_METRONOME_NAME, "Defaut");
      }

      {
        std::ostringstream ostr;
        ostr.width(3);
        ostr << Context::getInstance()._clickConfig.tempo;
        updateText(P_TEMPO, ostr.str());
      }

      {
        std::ostringstream ostr;
        ostr.width(2);
        ostr << Context::getInstance()._clickConfig.barLen;
        updateText(P_BARLEN, ostr.str());
      }

      {
        std::ostringstream ostr;
        ostr.width(3);
        ostr << Context::getInstance()._clickConfig.volume;
        updateText(P_VOLUME, ostr.str());
      }

      updateCheckBox(P_ACTIVATE_CHKBX, Context::getInstance()._clickConfig.activated);


      ItemPMap::iterator subDivIt = _pulseUnitDic.find(Context::getInstance()._clickConfig.subdiv);
      if(subDivIt != _pulseUnitDic.end())
      {
        drawLineItem(*(subDivIt->second), false);
      }

      //selectionner le volume
      selectItem(P_TEMPO);

      launchComm();
    }


    void ClickPageState::onEndCom()
    {
    }
  };

} /* namespace ISM */

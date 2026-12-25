/*
 * UnoBaseState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include "UnoBaseState.h"
#include <string.h>
#include "serial.h"
#include "../Context.h"
#include <algorithm>


#include <ostream>
#include <sstream>

namespace ISM
{
  UnoBaseState::TxFrames UnoBaseState::_txFrames;
  UnoBaseState::RxFrames UnoBaseState::_rxFrames;
  UnoBaseState::TxState  UnoBaseState::_txState;
  UnoBaseState::ItemBasePtrArray UnoBaseState::_commonItems;

  uint8_t UnoBaseState::_clearColor[3];

  #define UNO_SEIRAL_TIMEOUT 3000


  UnoBaseState::UnoBaseState(const char* _name, StateMachine* i_parentState, uint32_t i_nStates):
    StateMachine(_name, i_parentState, i_nStates),
    _selectedItemID(NO_SELECTION),
    _selectedItemIndex(NO_SELECTION)
  {
    _txFrames.reserve(10);
    _rxFrames.reserve(10);

    _pageIndexConf = PC_NONE;


    //ajouter les items communs a tous les items de la page
    uint32_t i = 0;
    for(ItemBasePtrArray::iterator it = _commonItems.begin() ; it != _commonItems.end() ; ++it)
    {
      _allItemsMap.insert(ParamItemPair(i, *it));
      i++;
    }
  }

  UnoBaseState::~UnoBaseState()
  {
    for(ItemBasePtrArray::iterator iter = _specItems.begin() ; iter != _specItems.end() ; ++iter)
    {
      if(*iter != NULL)
      {
        delete *iter;
      }
    }
    _specItems.clear();

    for(ItemBasePtrArray::iterator iter = _commonItems.begin() ; iter != _commonItems.end() ; ++iter)
    {
      if(*iter != NULL)
      {
        delete *iter;
      }
    }
    _commonItems.clear();
  }

  UnoBaseState::SFrame& UnoBaseState::createOrGetlastFrame()
  {
    SFrame* pCurFrame = NULL;
    if(_txFrames.size() == 0 || _txFrames.back().closed)
    {
      pCurFrame = &openFrame();
    }
    else
    {
      pCurFrame = &_txFrames.back();
    }
    return *pCurFrame;
  }

  void UnoBaseState::printTxFrames()
  {
    for(size_t i = 0 ; i < _txFrames.size() ; i++)
    {
      printf("Trame %d\n", uint32_t(i));
      for(size_t j = 0 ; j < _txFrames[i].size ; j++)
      {
        printf("%02X ", _txFrames[i][j]);
      }
      printf("\n");
    }
  }

  void UnoBaseState::addItem(uint32_t i_id, ItemBase* i_pItem)
  {
    //les items specifiques a la page (seront deletes)
    _specItems.push_back(i_pItem);

    //probleme s'il existe deja
    if(_allItemsMap.find(i_id) != _allItemsMap.end())
    {
      printf("ATTENTION : un item avec l'ID %d existe deja et est de type %d\n", i_id, _allItemsMap[i_id]->getType());
    }

    //map de referencement des items
    _allItemsMap.insert(ParamItemPair(i_id, i_pItem));
  }

  void UnoBaseState::addBargraphItem(uint32_t i_id, Bargraph* i_pBargraph, std::string i_groupName)
  {
    addItem(i_id, i_pBargraph);
    _bargraphCtxMap.insert(BargraphCtxPair(i_id, SBargraphCtx(i_pBargraph, i_groupName)));
  }

  //fonctions de trace
  void UnoBaseState::setNoStroke()
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 1 octet
    if(pCurFrame->size + 1 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_NOSTROKE);
  }

  void UnoBaseState::setNoFill()
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 1 octet
    if(pCurFrame->size + 1 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_NOFILL);
  }

  void UnoBaseState::setBackgroundColor(uint8_t i_r, uint8_t i_g, uint8_t i_b)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 4 octets
    if(pCurFrame->size + 4 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_BACKGROUND);
    pCurFrame->push_back(i_r);
    pCurFrame->push_back(i_g);
    pCurFrame->push_back(i_b);
  }

  void UnoBaseState::setFillColor(uint8_t i_r, uint8_t i_g, uint8_t i_b)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 4 octets
    if(pCurFrame->size + 4 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_FILLCOLOR);
    pCurFrame->push_back(i_r);
    pCurFrame->push_back(i_g);
    pCurFrame->push_back(i_b);
  }
  void UnoBaseState::setStrokeColor(uint8_t i_r, uint8_t i_g, uint8_t i_b)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 4 octets
    if(pCurFrame->size + 4 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_STROKECOLOR);
    pCurFrame->push_back(i_r);
    pCurFrame->push_back(i_g);
    pCurFrame->push_back(i_b);
  }
  void UnoBaseState::drawLine(uint8_t i_x1,uint8_t i_y1, uint8_t i_x2, uint8_t i_y2)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 5 octets
    if(pCurFrame->size + 5 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_LINE);
    pCurFrame->push_back(i_x1);
    pCurFrame->push_back(i_y1);
    pCurFrame->push_back(i_x2);
    pCurFrame->push_back(i_y2);
  }

  void UnoBaseState::drawRect(uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 5 octets
    if(pCurFrame->size + 5 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_RECT);
    pCurFrame->push_back(i_x);
    pCurFrame->push_back(i_y);
    pCurFrame->push_back(i_w);
    pCurFrame->push_back(i_h);
  }


  void UnoBaseState::drawRect(const ItemBase& i_itembase)
  {
    drawRect(i_itembase.getX(), i_itembase.getY(), i_itembase.getWidth(), i_itembase.getHeight());
  }

  void UnoBaseState::setTextSize(uint8_t i_textSize)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();

    //on va ajouter 2 octets
    if(pCurFrame->size + 2 > MAX_PAYLOAD_SIZE)
    {
      closeFrame();
      pCurFrame = &openFrame();
    }

    pCurFrame->push_back(SC_TEXT_SIZE);
    pCurFrame->push_back(i_textSize);
  }

  void UnoBaseState::drawText(uint8_t i_x, uint8_t i_y, std::string i_text)
  {
    SFrame* pCurFrame = &createOrGetlastFrame();


    const char* pPtr   = i_text.c_str();
    const char* pZero  = pPtr + i_text.size();
    uint32_t charsLeft = i_text.size();
    bool first = true;

    while(pPtr != pZero)
    {
      //on doit au moins mettre la position (2), la taille , le nombre d'octets dans le bloc et un caractere
      if(pCurFrame->size + 5 > MAX_PAYLOAD_SIZE)
      {
        closeFrame();
        pCurFrame = &openFrame();
      }

      if(first)
      {
        //type
        pCurFrame->push_back(SC_TEXT);
        //position
        pCurFrame->push_back(i_x);
        pCurFrame->push_back(i_y);
        pCurFrame->push_back(charsLeft);
      }
      else
      {
        //type
        pCurFrame->push_back(SC_TEXT_CONTINUE);
      }

      //taille restante dans la trame
      uint32_t bytesLeft = MAX_PAYLOAD_SIZE - pCurFrame->size;
      //nb octets ds le bloc
      uint32_t toWrite = 0;
      if(charsLeft + 1 > bytesLeft)
      {
        toWrite = bytesLeft - 1;
      }
      else
      {
        toWrite = charsLeft;
      }
      //nb octets dans le bloc
      pCurFrame->push_back(toWrite);

      charsLeft -= toWrite;

      first = false;

      memcpy(&(pCurFrame->array[pCurFrame->size]), pPtr, toWrite);
      pCurFrame->size += toWrite;
      pPtr += toWrite;
    }
  }

  UnoBaseState::SFrame& UnoBaseState::openFrame()
  {
    //prendre une nouvelle trame
    SFrame &newFrame = _txFrames.new_elem();
    newFrame.init();

    //ajouter le mot magique
    newFrame.push_back(MAGIC_WORK_B1);
    newFrame.push_back(MAGIC_WORK_B2);
    newFrame.push_back(MAGIC_WORK_B3);
    newFrame.push_back(MAGIC_WORK_B4);

    //la taille de la trame sera ici
    newFrame.push_back(0);

    return newFrame;
  }

  void UnoBaseState::closeFrame()
  {
    closeFrame(_txFrames.back());
  }

  void UnoBaseState::closeFrame(SFrame& io_frame)
  {
    if(io_frame.closed == false)
    {
      io_frame.array[4] = io_frame.size;
      io_frame.closed   = true;
    }
  }

  bool UnoBaseState::receiveFrame()
  {
    bool success = true;

    ExpFrame* pCurFrame = NULL;

    //si il n'y a eu aucune reception, nouvelle trame
    if(_rxFrames.size() == 0)
    {
      pCurFrame = &_rxFrames.new_elem();
      pCurFrame->clear();
    }
    else
    {
      //sinon, si la derniere trame est libre on va l'utiliser
      //sinon en allouer une autre
      pCurFrame = &_rxFrames.back();
      if(pCurFrame->nElems != 0)
      {
        //prendre un nouvel element. Il est peut etre deja dote d'un buffer, dans ce cas le garder
        pCurFrame = &_rxFrames.new_elem();
        pCurFrame->clear();
      }
    }

    //il faut au moins les mots magiques et la taille
    pCurFrame->reserve(5);

    //reinitialiser les mots magiques au cas ou
    memset(&((*pCurFrame)[0]), 0, 4);

    //printf("reception du mot magique ...\n");
    //recevoir les mots magiques
    if(readSerial(&((*pCurFrame)[0]), 4))
    {
      pCurFrame->nElems = 4;

      if(    (*pCurFrame)[0] == MAGIC_WORK_B1
          && (*pCurFrame)[1] == MAGIC_WORK_B2
          && (*pCurFrame)[2] == MAGIC_WORK_B3
          && (*pCurFrame)[3] == MAGIC_WORK_B4)
      {
        //printf("Recu mot magique\n");
        //lire la taille de la trame
        if(readSerial(&((*pCurFrame)[4]), 1))
        {
          //printf("Recu taille %d\n", (*pCurFrame)[4]);
          pCurFrame->nElems++;
          pCurFrame->reserve((*pCurFrame)[4]);

          //lire le reste
          if(readSerial(&((*pCurFrame)[5]), (*pCurFrame)[4] - 5))
          {
            pCurFrame->nElems = (*pCurFrame)[4];
          }
          else
          {
            success = false;
          }
        }
        else
        {
          success = false;
        }
      }
      else
      {
        success = false;
      }
    }
    return success;
  }

  void UnoBaseState::manageFrame(const ExpFrame& i_frame)
  {
    uint32_t i = 5; //on commence apres l'entete
    while(i < i_frame.size())
    {
      _paramValue.init();
      switch(i_frame.at(i))
      {
        case SC_BTN_STATUS:
          {
            //si il y a appui bouton, il est possible qu'il faille enregistrer. Positionner l'indicateur dans le contexte
            Context::getInstance().handleSaveBtnEvt();

            _paramValue.type  = SC_BTN_STATUS;
            _paramValue.index = i_frame.at(i + 1);
            _paramValue.u8    = i_frame.at(i + 2);
            i += 3;

            //complement a l'etat des boutons
            ButtonCtx& ctx   = _btnCtxMap[_paramValue.index];
            uint8_t curState = _paramValue.u8;

            //si on vient de relacher le bouton
            if(curState != BTN_PUSH && curState != BTN_REPEAT)
            {
              ctx.pressed = false;
              if(ctx.counter >= LONG_PUSH_THRESHOLD)
              {
                _paramValue.u8 = BTN_LONG_PRESSED;
              }
              else if(ctx.counter != 0)
              {
                _paramValue.u8 = BTN_PRESSED;
              }

              ctx.counter = 0;
            }
            else
            {
              ctx.pressed = true;
              if(ctx.counter == 0)
              {
                _paramValue.u8 = BTN_PUSH;
              }
              else if(ctx.counter < 3)
              {
                _paramValue.u8 = BTN_LOW_REPEAT;
              }
              else if(ctx.counter < LONG_PUSH_THRESHOLD)
              {
                _paramValue.u8 = BTN_MID_REPEAT;
              }
              else
              {
                _paramValue.u8 = BTN_LONG_REPEAT;
              }

              if(ctx.counter < LONG_PUSH_THRESHOLD)
              {
                ctx.counter++;
              }
            }

            handleData(_paramValue);
          }
          break;

        default:
          printf("Donnee serie non supportee %u a l'index %u\n", i_frame.at(i), i);
          //cas non supporte, on arrete tout
          i = i_frame.size();
          break;
      }
    }
  }

  void UnoBaseState::handleDirectButtons(const ExpFrame& i_frame)
  {
    int nBtns = i_frame.at(6);
    if(nBtns != 0)
    {
      for(int i = 0 ; i < nBtns ; i++)
      {
        EButtonActivity btnStatus = (EButtonActivity)(0x3 & (i_frame.at(7 + (i / 4)) >> (2 * ((4 - 1) - (i % 4)))));
        //printf("Bouton direct : %d %d\n", i, btnStatus);
        onDirectButton(i, btnStatus);
      }
    }
  }

  void UnoBaseState::handleFrame()
  {
    if(receiveFrame())
    {
      /*printf("HandleFrame : ");
      for(size_t i = 0 ; i < _rxFrames.back().size() ; i++)
      {
        printf("%02X ", _rxFrames.back()[i]);
      }
      printf("\n");*/
      //si on est en com, on attend des acquittements
      if(_txState.commState == CS_TRANSMITTING)
      {
        if(_rxFrames.back()[5] == SC_ACK)
        {
          //printf("Desactivation timeout\n");
          Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._serialTimeout, Context::TC_STOP));
          _rxFrames.back().clear();

          _txState.curFrmIndex++;
          if(_txState.curFrmIndex >= _txFrames.size())
          {
            _txState.init();

            _txFrames.clear();

            //on a fini, traiter toutes les trames recues en attente
            for(uint32_t i = 0 ; i < _rxFrames.size() ; i++)
            {
              if(_rxFrames[i].size() != 0)
              {
                if(_rxFrames[i][5] == SC_DBG_STR)
                {
                  printf("DBG : %s\n", &(_rxFrames[i][6]));
                }
                else
                {
                  manageFrame(_rxFrames[i]);
                }
              }
              _rxFrames[i].clear();
            }
            _rxFrames.clear();

            onEndCom();
          }
          else
          {
            SFrame& curFrame = _txFrames[_txState.curFrmIndex];
            closeFrame(curFrame);
            writeToSerial(curFrame.array, curFrame.size);
            Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._serialTimeout, Context::TC_START_TIMEOUT, UNO_SEIRAL_TIMEOUT));
          }
        }
        else if(_rxFrames.back()[5] == SC_DBG_STR)
        {
          printf("DBG : %s\n", &(_rxFrames.back()[6]));
          _rxFrames.back().clear();
        }
        else if(_rxFrames.back()[5] == SC_DIRECT_BUTTONS)
        {
          handleDirectButtons(_rxFrames.back());
          _rxFrames.back().clear();
        }

        //sinon on garde la trame en attente, traitement a la fin de la com
      }
      else
      {
        if(_rxFrames.back().size() != 0)
        {
          if(_rxFrames.back()[5] == SC_DBG_STR)
          {
            printf("DBG : %s\n", &(_rxFrames.back()[6]));
          }
          else if(_rxFrames.back()[5] == SC_DIRECT_BUTTONS)
          {
            handleDirectButtons(_rxFrames.back());
          }
          else
          {
            manageFrame(_rxFrames.back());
          }
        }
        _rxFrames.back().clear();
      }
    }
  }


  void UnoBaseState::launchComm()
  {
    if(_txFrames.size() != 0)
    {
      if(_txState.commState == CS_READY)
      {
        _txState.commState   = CS_TRANSMITTING;
        _txState.curFrmIndex = 0;

        //fermer la derniere trame si besoin
        //closeFrame();

        //s'assurer que le premiere trame est fermee
        closeFrame(_txFrames[0]);
        writeToSerial(_txFrames[0].array, _txFrames[0].size);

        //on va attendre les acquittements sur select
        Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._serialTimeout, Context::TC_START_TIMEOUT, UNO_SEIRAL_TIMEOUT));
      }
    }
    else
    {
      _txState.init();
    }
  }


  void UnoBaseState::resetComm()
  {
    _txFrames.clear();
    _txState.init();
    _rxFrames.clear();
  }

  void UnoBaseState::onEndCom()
  {
    // a surcharger
  }

  void UnoBaseState::handleMessage(const QMessage& /*i_qm*/)
  {
    //RAF
  }

  void UnoBaseState::handleHihatLockBtn(EButtonActivity i_status)
  {
    switch(i_status)
    {
      case E_PRESSED:
        Context::getInstance().sendSimpleIntMsg(MID_TOGGLE_LOCK_HIHAT, 1);
        break;
      case E_RELEASE:
        Context::getInstance().sendSimpleIntMsg(MID_TOGGLE_LOCK_HIHAT, 0);
        break;

      default:
        break;
    }
  }

  void UnoBaseState::onDirectButton(int i_buttonId, EButtonActivity i_status)
  {
    switch(i_buttonId)
    {
      //si indication pedale haute charleston
      case DIRECT_BTN_HIHAT_LOCK:
        if(Context::getInstance()._hiHatLockReady == true)
        {
          handleHihatLockBtn(i_status);
          Context::getInstance()._previousHihatLockStatus = i_status;
          Context::getInstance()._pendingHihatLockStatus  = E_NONE;
          Context::getInstance()._hiHatLockReady          = false;
        }
        else
        {
          Context::getInstance()._pendingHihatLockStatus = i_status;
        }

        Context::getInstance()._timeCmds.push_back(Context::STimerCmd(Context::getInstance()._hihatLockTimeout, Context::TC_START_TIMEOUT, 100));
        break;

      default:
        break;
    }
  }


  uint32_t UnoBaseState::getCurFrameSize()
  {
    uint32_t res = 0;
    if(_txFrames.size() != 0)
    {
      res = _txFrames.back().size;
    }

    return res;
  }

  //fonction de trace des Items

  void UnoBaseState::drawCommonItems()
  {
    drawItems(_commonItems, &_commonItemsSelection);
  }

  void UnoBaseState::drawItems()
  {
    drawItems(_specItems);
  }

  void UnoBaseState::setVisible(uint32_t i_id, bool i_visible)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL)
    {
      (it->second)->_visible = i_visible;
    }
  }

  void UnoBaseState::drawItem(uint32_t i_id, bool i_clearing)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL)
    {
      drawItem(*(it->second), i_clearing);
    }
  }

  void UnoBaseState::drawItem(const ItemBase& i_item, bool i_clear)
  {
    if(i_item._visible)
    {
      switch(i_item.getType())
      {
        case ItemBase::IT_BACKGROUND:
          drawBackGround(*(static_cast<const Background*>(&i_item)));
          break;

        case ItemBase::IT_LINE:
          drawLineItem(*(static_cast<const Line*>(&i_item)), i_clear);
          break;

        case ItemBase::IT_RECT:
          break;

        case ItemBase::IT_TEXT:
          drawText(*(static_cast<const Text*>(&i_item)), i_clear);
          break;

        case ItemBase::IT_CHECKBOX:
          drawCheckBox(*const_cast<Checkbox*>(static_cast<const Checkbox*>(&i_item)), i_clear);
          break;

        case ItemBase::IT_BARGRAPH:
          drawBarGraph(*(const_cast<Bargraph*>(static_cast<const Bargraph*>(&i_item))), i_clear);
          break;

        case ItemBase::IT_SCROLLBAR:
          {
            ScrollBar& sb = *(const_cast<ScrollBar*>(static_cast<const ScrollBar*>(&i_item)));
            if(i_clear)
            {
              clearStrokeColor();
              drawLine(sb.getX(), sb.getY(), sb.getX(), sb.getY() + sb.getHeight());
            }
            else
            {
              setStrokeColor(200, 200, 200);
              drawLine(sb.getX(), sb.getY(), sb.getX(), sb.getY() + sb.getHeight());
              setStrokeColor(sb._r, sb._g, sb._b);
              drawLine(sb.getX(), sb.getY() + sb.getYSlider(), sb.getX(), sb.getY() + sb.getYSlider()+sb.getHSlider());
            }
          }
          break;

        default: break;
      }
    }
  }

  void UnoBaseState::drawItems(const ItemBasePtrArray& i_items, const CommonItemsSelection* i_pSelection)
  {
    if(i_pSelection != NULL)
    {
      for(CommonItemsSelection::const_iterator iter = i_pSelection->begin() ; iter != i_pSelection->end() ; ++iter)
      {
        if(*iter < i_items.size())
        {
          drawItem(*i_items[*iter], false);
        }
        else
        {
          printf("Impossible de dessiner l'element a l'index %d (nombre d'elements : %d)\n", *iter, uint32_t(i_items.size()));
        }

      }
    }
    else
    {
      for(ItemBasePtrArray::const_iterator iter = i_items.begin() ; iter != i_items.end() ; ++iter)
      {
        drawItem(*(*iter), false);
      }
    }
  }

  void UnoBaseState::drawLineItem(const Line& i_line, bool i_clear)
  {
    if(i_line.count() > 1)
    {
      uint8_t xp, yp;
      Line::Points::const_iterator iter = i_line.begin();
      xp = iter->x;
      yp = iter->y;
      ++iter;

      if(i_clear)
      {
        clearStrokeColor();
      }
      else
      {
        setStrokeColor(i_line.red(), i_line.green(), i_line.blue());
      }

      while(iter !=  i_line.end())
      {
        if(iter->pen)
        {
          drawLine(xp, yp, iter->x, iter->y);
        }
        xp = iter->x;
        yp = iter->y;

        ++iter;
      }
    }
  }


  void UnoBaseState::updateLinePoint(Line& i_line, size_t i_pointIndex, uint8_t i_x, uint8_t i_y)
  {
    if(i_pointIndex < i_line.count() && i_line.count() >= 2)
    {
      clearStrokeColor();
      if(i_pointIndex == 0)
      {
        drawLine(i_line[i_pointIndex].x, i_line[i_pointIndex].y, i_line[i_pointIndex + 1].x, i_line[i_pointIndex + 1].y);
        setStrokeColor(i_line.red(), i_line.green(), i_line.blue());
        i_line[i_pointIndex].x = i_x;
        i_line[i_pointIndex].y = i_y;
        drawLine(i_line[i_pointIndex].x, i_line[i_pointIndex].y, i_line[i_pointIndex + 1].x, i_line[i_pointIndex + 1].y);
      }
      else if(i_pointIndex == i_line.count() - 1)
      {
        drawLine(i_line[i_pointIndex - 1].x, i_line[i_pointIndex - 1].y, i_line[i_pointIndex].x, i_line[i_pointIndex].y);
        setStrokeColor(i_line.red(), i_line.green(), i_line.blue());
        i_line[i_pointIndex].x = i_x;
        i_line[i_pointIndex].y = i_y;
        drawLine(i_line[i_pointIndex - 1].x, i_line[i_pointIndex - 1].y, i_line[i_pointIndex].x, i_line[i_pointIndex].y);
      }
      else
      {
        drawLine(i_line[i_pointIndex - 1].x, i_line[i_pointIndex - 1].y, i_line[i_pointIndex].x, i_line[i_pointIndex].y);
        drawLine(i_line[i_pointIndex].x, i_line[i_pointIndex].y, i_line[i_pointIndex + 1].x, i_line[i_pointIndex + 1].y);
        setStrokeColor(i_line.red(), i_line.green(), i_line.blue());
        i_line[i_pointIndex].x = i_x;
        i_line[i_pointIndex].y = i_y;
        drawLine(i_line[i_pointIndex - 1].x, i_line[i_pointIndex - 1].y, i_line[i_pointIndex].x, i_line[i_pointIndex].y);
        drawLine(i_line[i_pointIndex].x, i_line[i_pointIndex].y, i_line[i_pointIndex + 1].x, i_line[i_pointIndex + 1].y);
      }
    }
  }

  void UnoBaseState::drawBackGround(const Background& i_background)
  {
    setBackgroundColor(i_background.getR(), i_background.getG(), i_background.getB());
  }


  void UnoBaseState::drawText(const Text& i_text, bool i_clear)
  {
    setTextSize(i_text.getFontSize());
    if(i_clear)
    {
      clearStrokeColor();
    }
    else
    {
      setStrokeColor(i_text.getR(), i_text.getG(), i_text.getB());
    }
    drawText(i_text.getX(), i_text.getY(), i_text.getText());
  }

  void UnoBaseState::updateText(Text& i_text, std::string i_newvalue)
  {
    if(i_text.getText().length() != 0)
    {
      //effacer l'ancien texte
      clearStrokeColor();
      setTextSize(i_text.getFontSize());

      //chercher les caracteres a effacer
      std::string newStr = i_text.getText();
      int32_t nChars = std::min(newStr.length(), i_newvalue.length());
      bool done = false;
      int32_t i = 0;
      while(!done && i < nChars)
      {
        if(newStr[i] == i_newvalue[i])
        {
          newStr[i] = ' ';
        }
        else
        {
          done = true;
        }
        i++;
      }
      drawText(i_text.getX(), i_text.getY(), newStr);
    }

    i_text.updateText(i_newvalue);
    if(i_newvalue.length() != 0)
    {
      drawText(i_text, false);
    }
  }

  void UnoBaseState::updateText(uint32_t i_id, std::string i_newvalue)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_TEXT )
    {
      updateText(*static_cast<Text*>(it->second), i_newvalue);
    }
  }

  void UnoBaseState::setTextColor(uint32_t i_id, uint8_t i_r, uint8_t i_g, uint8_t i_b)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_TEXT )
    {
      static_cast<Text*>(it->second)->setColor(i_r, i_g, i_b);
    }
  }

  void UnoBaseState::updateBarGraph(Bargraph& i_bargraph, float i_newvalue)
  {
    if(i_newvalue > 100.0f)
    {
      i_newvalue = 100.0f;
    }
    else if(i_newvalue < 0.0f)
    {
      i_newvalue = 0.0f;
    }
    i_newvalue *= 0.01f;
    if(i_bargraph.getValue() != i_newvalue)
    {
      Bargraph::SBGDim oldDim;
      Bargraph::SBGDim newDim;
      i_bargraph.computeDimensions(i_bargraph.getValue(), oldDim);
      i_bargraph.computeDimensions(i_newvalue           , newDim);

      setNoStroke();

      //baisse du niveau : effacer le differenciel
      if(i_bargraph.getValue() > i_newvalue)
      {
        uint8_t y = 1 + oldDim.emptyHeight;
        uint8_t h = newDim.emptyHeight - oldDim.emptyHeight;

        if(h != 0)
        {
          clearFillColor();
          drawRect(i_bargraph.getX() + 1, i_bargraph.getY() + y, i_bargraph.getWidth() - 2, h);
        }
      }
      //augmentation du niveau : ajouter du remplissage
      else
      {
        uint8_t y = 1 + newDim.emptyHeight;
        uint8_t h = oldDim.emptyHeight - newDim.emptyHeight;

        if(h != 0)
        {
          setFillColor(i_bargraph.getFR(), i_bargraph.getFG(), i_bargraph.getFB());
          drawRect(i_bargraph.getX() + 1, i_bargraph.getY() + y, i_bargraph.getWidth() - 2, h);
        }
      }
    }
    i_bargraph.setValue(i_newvalue);
  }

  void UnoBaseState::updateBarGraph(uint32_t i_id, float i_newvalue)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_BARGRAPH )
    {
      updateBarGraph(*static_cast<Bargraph*>(it->second), i_newvalue);
    }
  }

  void UnoBaseState::changeBargraphFillColor(uint32_t i_id, uint8_t i_newColor[3])
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_BARGRAPH )
    {
      Bargraph* pBg = static_cast<Bargraph*>(it->second);
      float oldValue = pBg->getValue();
      //artificiellement positionner le BG a 0
      pBg->setValue(0.0f);

      //"MAJ", avec l'ancienne valeur pour forcer le redessin de ce qui etait deja dessine, mais dans une autre couleur
      pBg->changeFillColor(i_newColor);
      updateBarGraph(*pBg, oldValue);
    }
  }

  void UnoBaseState::drawBarGraph(Bargraph& i_bargraph, bool i_clear)
  {
    if(i_clear)
    {
      clearStrokeColor();
    }
    else
    {
      setStrokeColor(i_bargraph.getOR(), i_bargraph.getOG(), i_bargraph.getOB());
    }
    setNoFill();
    drawRect(i_bargraph);

    updateBarGraph(i_bargraph, i_clear ? 0.0f : i_bargraph.getValue() * 100.0f);
  }

  void UnoBaseState::drawCheckBox(Checkbox& i_checkbox, bool i_clear)
  {
    if(i_clear)
    {
      clearFillColor();
      clearStrokeColor();
    }
    else
    {
      setNoFill();
      setStrokeColor(i_checkbox.getOR(), i_checkbox.getOG(), i_checkbox.getOB());
    }
    drawRect(i_checkbox);

    if(i_checkbox.isChecked() && !i_clear)
    {
      updateCheckBox(i_checkbox, true);
    }
  }

  void UnoBaseState::updateCheckBox(Checkbox& i_checkbox, bool i_newvalue)
  {
    setNoStroke();
    if(i_newvalue)
    {
      setFillColor(i_checkbox.getFR(), i_checkbox.getFG(), i_checkbox.getFB());
    }
    else
    {
      clearFillColor();
    }
    drawRect(i_checkbox.getX() + 2, i_checkbox.getY() + 2, i_checkbox.getWidth() - 4, i_checkbox.getHeight() - 4);
    i_checkbox.setValue(i_newvalue);
  }

  void UnoBaseState::updateCheckBox(uint32_t i_id, bool i_newvalue)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_CHECKBOX )
    {
      updateCheckBox(*static_cast<Checkbox*>(it->second), i_newvalue);
    }
  }

  void UnoBaseState::updateScrollBar(uint32_t i_id, uint32_t i_range, uint32_t i_viewRange, uint32_t i_pos)
  {
    ParamItemMap::iterator it = _allItemsMap.find(i_id);
    if(it != _allItemsMap.end() && it->second != NULL && it->second->getType() == ItemBase::IT_SCROLLBAR )
    {
      ScrollBar& pSb = *static_cast<ScrollBar*>(it->second);
      pSb.update(i_range, i_viewRange, i_pos);

      drawItem(pSb,  true);
      drawItem(pSb, false);
    }
  }

  void UnoBaseState::clearStrokeColor()
  {
    setStrokeColor(_clearColor[0], _clearColor[1], _clearColor[2]);
  }


  void UnoBaseState::clearFillColor()
  {
    setFillColor(_clearColor[0], _clearColor[1], _clearColor[2]);
  }

  void UnoBaseState::clearSelection()
  {
    setNoFill();

    //effacer la selection precedente si on peut/doit
    if(_selectedItemID != NO_SELECTION && _allItemsMap.find(_selectedItemID) != _allItemsMap.end())
    {
      const ItemBase& oldItem = *_allItemsMap[_selectedItemID];
      clearStrokeColor();
      drawRect(oldItem.getSelX(), oldItem.getSelY(), oldItem.getSelWidth(), oldItem.getSelHeight());
    }
  }

  void UnoBaseState::selectItem(int32_t i_id)
  {
    clearSelection();

//    printf("select %d\n", i_id);

    if(i_id != NO_SELECTION)
    {
//      printf("selection de %d parmi : \n", i_id);
//      for(Int32vector::iterator it = _selectionList.begin() ; it != _selectionList.end() ; ++it)
//      {
//        printf("%d ", *it);
//      }
//      printf("\n");
      Int32vector::iterator it = std::find(_selectionList.begin(), _selectionList.end(), i_id);

      //printf(" select non trouve  %d\n", it == _selectionList.end());

      if(it != _selectionList.end())
      {
        _selectedItemID    = i_id;
        _selectedItemIndex = it - _selectionList.begin();


        //printf(" select dessin %d %d\n", _selectedItemID, _allItemsMap.find(_selectedItemID) != _allItemsMap.end());

        //dessiner la nouvelle selection
        if(_selectedItemID != NO_SELECTION && _allItemsMap.find(_selectedItemID) != _allItemsMap.end())
        {
          const ItemBase& newItem = *_allItemsMap[_selectedItemID];
          setStrokeColor(SELECTION_COLOR);
          drawRect(newItem.getSelX(), newItem.getSelY(), newItem.getSelWidth(), newItem.getSelHeight());

          //printf(" draw sel %d %d %d %d\n", newItem.getSelX(), newItem.getSelY(), newItem.getSelWidth(), newItem.getSelHeight());

          onSelection();
        }
        else
        {
          _selectedItemID    = NO_SELECTION;
          _selectedItemIndex = NO_SELECTION;

//          printf("Pas toruve dans la map\n");
        }
      }
      else
      {
        _selectedItemID    = NO_SELECTION;
        _selectedItemIndex = NO_SELECTION;
//        printf("Pas trouve dans la liste de selection\n");
      }
    }

    launchComm();
  }

  bool UnoBaseState::manageSelection(const ParamValue& i_field)
  {
    bool selectionManaged = false;
    if((i_field.index == BTN_RIGHT || i_field.index == BTN_LEFT) && i_field.u8 == BTN_PRESSED && _selectionList.size() != 0)
    {
      selectionManaged = true;
      if(i_field.index == BTN_RIGHT)
      {
        if(_selectedItemIndex == NO_SELECTION)
        {
          _selectedItemIndex = 0;
          selectItem(_selectionList.front());
        }
        else
        {
          //s'il n'y en a qu'un, on ne fait rien
          if(_selectionList.size() != 1)
          {
            if(_selectedItemIndex == (int32_t)(_selectionList.size() - 1))
            {
              _selectedItemIndex = 0;
            }
            else
            {
              _selectedItemIndex++;
            }
            selectItem(_selectionList[_selectedItemIndex]);
          }
        }
      }
      else
      {
        if(_selectedItemIndex == NO_SELECTION)
        {
          _selectedItemIndex = _selectionList.size() - 1;
          selectItem(_selectionList.back());
        }
        else
        {
          //s'il n'y en a qu'un, on ne fait rien
          if(_selectionList.size() != 1)
          {
            if(_selectedItemIndex == 0)
            {
              _selectedItemIndex = _selectionList.size() - 1;
            }
            else
            {
              _selectedItemIndex--;
            }
            selectItem(_selectionList[_selectedItemIndex]);
          }
        }
      }
    }


    return selectionManaged;
  }

  void UnoBaseState::clearAllItems()
  {
    //effacer les elements communs
    for(CommonItemsSelection::iterator it = _commonItemsSelection.begin() ; it != _commonItemsSelection.end() ; ++it)
    {
      drawItem(*_commonItems[*it], true);
    }

    //effacer les elements specifiques
    for(ItemBasePtrArray::iterator it = _specItems.begin() ; it != _specItems.end() ; ++it)
    {
      drawItem(*(*it), true);
    }

    //effacer la selection
    clearSelection();

    launchComm();
  }

  void UnoBaseState::initCommonItems()
  {
    //creation des items commun
    //dans le meme ordre que ECommonItemsDef

    Background* pBgItem = new Background(255, 255, 255);
    _commonItems.push_back(pBgItem);

    uint8_t col[3] = {0, 0, 0};
    //cadre du haut
    Line* pNewItem = new Line(11, 0, 11, 20, col, 10);
    pNewItem->addPoint(160-11, 20);
    pNewItem->addPoint(160-12, 20, false);
    pNewItem->addPoint(160-12,  0);


    #define arrowLen 6
    #define arrowHeight 12
    #define lArrowX 5
    #define lArrowY 10
    pNewItem->addPoint(lArrowX-arrowLen/2, lArrowY, false);
    pNewItem->addPoint(lArrowX+arrowLen/2, lArrowY-arrowHeight/2);
    pNewItem->addPoint(lArrowX+arrowLen/2, lArrowY+arrowHeight/2);
    pNewItem->addPoint(lArrowX-arrowLen/2, lArrowY);

    #define rArrowX 154
    #define rArrowY 10
    pNewItem->addPoint(rArrowX+arrowLen/2, rArrowY, false);
    pNewItem->addPoint(rArrowX-arrowLen/2, rArrowY-arrowHeight/2);
    pNewItem->addPoint(rArrowX-arrowLen/2, rArrowY+arrowHeight/2);
    pNewItem->addPoint(rArrowX+arrowLen/2, rArrowY);

    _commonItems.push_back(pNewItem);
  }

  void UnoBaseState::onEntry()
  {
    //dessiner les items communs
    drawCommonItems();
    drawItems();

    printf("%s\n", _name);
    onPageEntry();

    launchComm();
  }

  void UnoBaseState::onExit()
  {
    onPageExit();
  }

  void UnoBaseState::updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, uint32_t i_itemIndex, std::string& o_strId)
  {
    std::ostringstream ostr;
    ostr.width(2);
    ostr.fill('0');
    ostr << std::hex << std::uppercase << (int)i_newNoteId;
    o_strId = ostr.str();

    //si code de note non trouvé
    if(i_newNoteName.length() == 0)
    {
      //si code de note non trouvé
      i_newNoteName = "note_" + o_strId;

      QMessage msg;
      msg.id = MID_DELETE_ITEM_NOTE_MAPPING;
      SUpdateMsg* pUpdtMsg = new SUpdateMsg;
      pUpdtMsg->indexList[INDEX_ITEM] = i_itemIndex ;
      msg.u.pData = pUpdtMsg;

      //si on quitte une note definie
      if(i_oldNoteNode)
      {
        Context::getInstance().findNote(i_oldNoteNode.attribute("id").as_string(), pUpdtMsg->noteList);
      }
      else
      {
        //si la note source etait une note automatique
        pUpdtMsg->noteList.push_back(i_oldNoteId);
      }
      printf("Vers note auto : suppression ");
      printNoteList(pUpdtMsg->noteList);
      printf("\n");
      if(! qsend(Context::getInstance()._configManagerQueue, msg))
      {
        delete pUpdtMsg;
      }

      //on va vers une note automatique

      msg.id = MID_ADD_ITEM_NOTE_MAPPING;
      pUpdtMsg = new SUpdateMsg;
      pUpdtMsg->noteList.push_back(i_newNoteId);
      pUpdtMsg->indexList[INDEX_ITEM] = i_itemIndex;
      msg.u.pData = pUpdtMsg;
      printf("Vers note auto : ajout ");
      printNoteList(pUpdtMsg->noteList);
      printf("\n");
      if(! qsend(Context::getInstance()._configManagerQueue, msg))
      {
        delete pUpdtMsg;
      }
    }
    else
    {
      QMessage msg;
      msg.id = MID_DELETE_ITEM_NOTE_MAPPING;
      SUpdateMsg* pUpdtMsg = new SUpdateMsg;
      pUpdtMsg->indexList[INDEX_ITEM] = i_itemIndex;
      msg.u.pData = pUpdtMsg;

      //si on quitte une note definie
      if(i_oldNoteNode)
      {
        printf("Quitter %s\n", i_oldNoteNode.attribute("id").as_string());
        Context::getInstance().findNote(i_oldNoteNode.attribute("id").as_string(), pUpdtMsg->noteList);
      }
      else
      {
        //si on quitte une note automatique
        printf("Quitter la note auto %02X\n", i_oldNoteId);
        pUpdtMsg->noteList.push_back(i_oldNoteId);
      }
      printf("Vers note definie %s : suppression ", i_newNoteName.c_str());
      printNoteList(pUpdtMsg->noteList);
      printf("\n");
      if(! qsend(Context::getInstance()._configManagerQueue, msg))
      {
        delete pUpdtMsg;
      }

      //on va vers une note definie

      msg.id = MID_ADD_ITEM_NOTE_MAPPING;
      pUpdtMsg = new SUpdateMsg;
      Context::getInstance().findNote(i_newNoteName, pUpdtMsg->noteList);
      pUpdtMsg->indexList[INDEX_ITEM] = i_itemIndex;
      msg.u.pData = pUpdtMsg;
      printf("Vers note definie %s : ajout ", i_newNoteName.c_str());
      printNoteList(pUpdtMsg->noteList);
      printf("\n");
      if(! qsend(Context::getInstance()._configManagerQueue, msg))
      {
        delete pUpdtMsg;
      }
    }
  }

  void printNoteList(const NoteList& il)
  {
    for(NoteList::const_iterator it = il.begin() ; it != il.end() ; ++it)
    {
      printf("%02X ", *it);
    }
  }
};

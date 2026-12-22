/*
 * UnoBaseState.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_UNOBASESTATE_H_
#define SRC_UNO_UNOBASESTATE_H_

#include <StateMachine.h>
#include <vector>
#include <map>
#include <IOWatcher.h>
#include "../SmartVector.h"
#include "../Types.h"

#include "../pugixml.hpp"
#include "../messages.h"

#include "../ITEMS/Line.h"
#include "../ITEMS/Background.h"
#include "../ITEMS/Text.h"
#include "../ITEMS/Bargraph.h"
#include "../ITEMS/Checkbox.h"
#include "../ITEMS/SelectArea.h"
#include "../ITEMS/ScrollBar.h"

#include <string>

//sur l'arduino, 64 octets max dans le buffer de l'UART
#define MAX_FRAME_SIZE 64
//reserver entete (4) + taille trame (1)
#define MAX_PAYLOAD_SIZE (MAX_FRAME_SIZE-5)

#define MAGIC_WORK_B1 0x8A
#define MAGIC_WORK_B2 0xB4
#define MAGIC_WORK_B3 0xCC
#define MAGIC_WORK_B4 0xE5

typedef SmartVector<uint8_t> U8vector;


#define HEADER_SELECTED  254


enum ESerialCmd
{
  SC_PARAM_HELLO,     // 0
  SC_BACKGROUND,      // 1
  SC_NOFILL,          // 2
  SC_FILLCOLOR,       // 3
  SC_NOSTROKE,        // 4
  SC_STROKECOLOR,     // 5
  SC_RECT,            // 6
  SC_LINE,            // 7
  SC_TEXT_SIZE,       // 8
  SC_TEXT,            // 9
  SC_TEXT_CONTINUE,   //10

  SC_BTN_STATUS,      //11

  SC_ACK,             //12

  SC_DIRECT_BUTTONS,  //13

  SC_DBG_STR,         //14

  SC_UNDEFINED,       //15
};

enum EBtnId
{
  BTN_LEFT  = 0x40,
  BTN_RIGHT = 0x10,
  BTN_PLUS  = 0x08,
  BTN_MINUS = 0x04,
  BTN_ENTER = 0x80,
  BTN_ESC   = 0x20,
};

enum EBtnState
{
  BTN_PUSH,
  BTN_REPEAT,
  BTN_PRESSED,
  BTN_NONE,

  //etats complementaires non geres dans le soft arduino
  BTN_LOW_REPEAT,
  BTN_MID_REPEAT,
  BTN_LONG_REPEAT,
  BTN_LONG_PRESSED,

};

enum EButtonActivity
{
  E_NONE    = 0,
  E_PRESSED = 1,
  E_RELEASE = 2,
};

#define DIRECT_BTN_HIHAT_LOCK 0

#define STR_MAX_SIZE 64
#define SELECTION_COLOR 255, 0, 0

#define NO_SELECTION -1

#define LONG_PUSH_THRESHOLD 10

struct ParamValue
{
  uint8_t type;
  uint8_t index;
  uint8_t subIndex;
  uint8_t u8;
  uint8_t nChars;
  char    str[STR_MAX_SIZE + 1];

  void init()
  {
    type     = SC_UNDEFINED;
    index    = 0;
    subIndex = 0;
    u8       = 0;
    nChars   = 0;
  }
};

namespace ISM
{
  void printNoteList(const NoteList& il);

  class UnoBaseState : public StateMachine
  {
    protected:

      enum EPageConfig
      {
        PC_INTRO,
        PC_MAIN,
        PC_AUDIO,

        PC_NONE,
      };

      enum ECommonItemsDef
      {
        CI_BACKGROUND,
        CI_HEADER,
        CI_HIHAT_REVERT_MODE,

        CI_NUMBER,
        //les items specifiques a chaque page commencent ici
      };

    private:

      struct SFrame
      {
          uint8_t size;
          bool    closed;
          unsigned char array[MAX_FRAME_SIZE];

          SFrame():
            size(0),
            closed(false){}

          ~SFrame(){};

          void init()
          {
            size   = 0;
            closed = false;
          }

          void push_back(unsigned char i_c)
          {
            array[size] = i_c;
            size++;
          }

          void close(unsigned char i_c)
          {
            if(!closed)
            {
              push_back(i_c);
              closed = true;
            }
          }

          unsigned char& operator[](size_t index){return array[index];}
      };

      enum ECommState
      {
        CS_READY,
        CS_TRANSMITTING,
      };

      struct TxState
      {
          ECommState commState;
          uint32_t   curFrmIndex;

          TxState():
            commState(CS_READY),
            curFrmIndex(0){}

          void init()
          {
            commState   = CS_READY;
            curFrmIndex = 0;
          }
      };

      struct ButtonCtx
      {
          uint32_t counter;
          bool     pressed;
          ButtonCtx():counter(0), pressed(0){}
      };

      typedef std::map<uint8_t, ButtonCtx>     ButtonCtxMap;

    protected:
      typedef STypedArray<unsigned char>       ExpFrame;
      typedef SmartObjectVector<ExpFrame>      RxFrames;
      typedef SmartObjectVector<SFrame>        TxFrames;
      typedef std::vector<ItemBase*>           ItemBasePtrArray;
      typedef std::vector<uint8_t>             CommonItemsSelection;
      typedef std::map<uint32_t, ItemBase*>    ParamItemMap;
      typedef std::pair<uint32_t, ItemBase*>   ParamItemPair;
      typedef std::vector<uint32_t>            Int32vector;

      struct SBargraphCtx
      {
        Bargraph*   pBg;
        std::string groupName;
        SBargraphCtx(Bargraph* i_pBg, std::string i_grpName):
          pBg(i_pBg), groupName(i_grpName){}
        SBargraphCtx():
          pBg(NULL){}
      };
      typedef std::map< uint32_t, SBargraphCtx> BargraphCtxMap;
      typedef std::pair<uint32_t, SBargraphCtx> BargraphCtxPair;

      typedef std::map<uint32_t, pugi::xml_attribute> ItemIdToXmlAttribute;


    private:
      static TxFrames  _txFrames;
      static RxFrames  _rxFrames;
      static TxState   _txState;
      ParamValue       _paramValue;
      ButtonCtxMap     _btnCtxMap;

    protected:
      EPageConfig           _pageIndexConf;
      int32_t               _selectedItemID;     //identifiant de l'item a selectionner
      int32_t               _selectedItemIndex;  //l'index dans le tableau des selections
      //items specifiques a la page
      //sert pour les delete dans le destructeur
      ItemBasePtrArray      _specItems;
      //tous les items de la page
      ParamItemMap          _allItemsMap;
      Int32vector           _selectionList;
      CommonItemsSelection  _commonItemsSelection;

      //commun a tous les etats
      static ItemBasePtrArray     _commonItems;

      BargraphCtxMap        _bargraphCtxMap;

    public:
      static uint8_t        _clearColor[3];

    public:
      UnoBaseState(const char* _name, StateMachine* i_parentState = NULL, uint32_t i_nStates = 0);
      virtual ~UnoBaseState();

    protected:
      void addRawUInt8(uint8_t i_value);
      void addUInt8Param(uint8_t i_parameterIndex, uint8_t i_value);
      void addUInt8GrpParam(uint8_t i_parameterIndex, const U8vector& i_values);
      void addString(uint8_t i_parameterIndex, const char* i_pData, uint32_t i_size);
      void launchComm();

      //fonctions de trace
      void clearStrokeColor();
      void clearFillColor();
      void setBackgroundColor(uint8_t i_r, uint8_t i_g, uint8_t i_b);
      void setNoStroke();
      void setNoFill();
      void setFillColor(uint8_t i_r, uint8_t i_g, uint8_t i_b);
      void setStrokeColor(uint8_t i_r, uint8_t i_g, uint8_t i_b);
      void drawLine(uint8_t i_x1,uint8_t i_y1, uint8_t i_x2, uint8_t i_y2);
      void setTextSize(uint8_t i_textSize);
      void drawText(uint8_t i_x, uint8_t i_y, std::string i_text);
      void drawRect(uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h);
      void drawRect(const ItemBase& i_itembase);
      void drawLine(Line& i_checkbox, bool i_clear);


      //fonction de trace des Items
      void drawLineItem(const Line& i_line, bool i_clear);
      void drawBackGround(const Background& i_background);
      void drawText(const Text& i_text, bool i_clear);
      void updateText(Text& i_text, std::string i_newvalue);
      void updateText(uint32_t i_id, std::string i_newvalue);
      void setTextColor(uint32_t i_id, uint8_t i_r, uint8_t i_g, uint8_t i_b);
      void drawBarGraph(Bargraph& i_bargraph, bool i_clear);
      void updateBarGraph(Bargraph& i_bargraph, float i_newvalue);
      void updateBarGraph(uint32_t i_id, float i_newvalue);
      void changeBargraphFillColor(uint32_t i_id, uint8_t i_newColor[3]);
      void drawCheckBox(Checkbox& i_checkbox, bool i_clear);
      void updateCheckBox(Checkbox& i_checkbox, bool i_newvalue);
      void updateCheckBox(uint32_t i_id, bool i_newvalue);
      void updateScrollBar(uint32_t i_id, uint32_t i_range, uint32_t i_viewRange, uint32_t i_pos);
      void updateLinePoint(Line& i_line, size_t i_pointIndex, uint8_t i_x, uint8_t i_y);

      //fonctions liees a la gestion de items
      void drawItems(const ItemBasePtrArray& i_items, const CommonItemsSelection* i_pSelection = NULL);
      void drawItems();
      void drawItem(uint32_t i_id, bool i_clearing = false);
      void drawItem(const ItemBase& i_item, bool i_clear = false);
      void drawCommonItems();
      void addItem(uint32_t i_id, ItemBase* i_pItem);
      void addBargraphItem(uint32_t i_id, Bargraph* i_pBargraph, std::string i_groupName);
      void setVisible(uint32_t i_id, bool i_visible);

      void clearSelection();
      void selectItem(int32_t i_id);
      bool manageSelection(const ParamValue& i_field);

      void clearAllItems();

      virtual void onPageEntry() = 0;
      virtual void onPageExit()  = 0;
      void manageFrame(const ExpFrame& i_frame);
      virtual void handleData(const ParamValue& i_field) = 0;
      virtual void onEndCom();
      virtual void onDirectButton(int i_buttonId, EButtonActivity i_status);

      virtual void onSelection(){};

      //mise a jour de note

      void updateNote(pugi::xml_node i_oldNoteNode, uint8_t i_oldNoteId, std::string& i_newNoteName, uint8_t i_newNoteId, uint32_t i_itemIndex, std::string& o_strId);


    public:
      virtual void onTimer(FWK::IoTimerId /*i_id*/){};

    private:
      virtual void onEntry();
      virtual void onExit();
      SFrame& openFrame();
      SFrame& createOrGetlastFrame();
      void closeFrame();
      void closeFrame(SFrame& io_frame);
      void handleDirectButtons(const ExpFrame& i_frame);

      bool receiveFrame();
    public:
      virtual void handleMessage(const QMessage& i_qm);
      void handleFrame();
      void resetComm();
      void handleHihatLockBtn(EButtonActivity i_status);

      void printTxFrames();
      uint32_t getCurFrameSize();

      static void initCommonItems();

  };
};

#endif /* SRC_UNO_UNOBASESTATE_H_ */

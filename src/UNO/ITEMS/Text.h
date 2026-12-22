/*
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_TEXT_H_
#define SRC_UNO_ITEMS_TEXT_H_

#include <string>
#include "ItemBase.h"


class Text : public ItemBase
{
  private:
    std::string _string;
    uint8_t     _fontSize;
    uint8_t     _color[3];

  public:
    Text();
    Text(uint8_t i_x, uint8_t i_y, uint8_t i_sw,  uint8_t i_sh, bool i_selectable, std::string i_string, uint8_t i_fontSize, uint8_t i_r, uint8_t i_g, uint8_t i_b);
    virtual ~Text();

    void               setColor(uint8_t i_r, uint8_t i_g, uint8_t i_b);


    uint8_t            getFontSize() const { return _fontSize ; }
    uint8_t            getR()        const { return _color[0];  }
    uint8_t            getG()        const { return _color[1];  }
    uint8_t            getB()        const { return _color[2];  }
    const std::string& getText()     const { return _string ;   }

    void               updateText(std::string& i_newtext) { _string = i_newtext; }

};

#endif /* SRC_UNO_ITEMS_TEXT_H_ */

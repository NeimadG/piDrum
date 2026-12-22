/*
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_CHECKBOX_H_
#define SRC_UNO_ITEMS_CHECKBOX_H_

#include <string>
#include "ItemBase.h"


class Checkbox : public ItemBase
{
  private:
    bool    _checked;
    uint8_t _outlineColor[3];
    uint8_t _fillColor[3];

  public:
    Checkbox();
    Checkbox(uint8_t i_x, uint8_t i_y, uint8_t i_edge, bool i_selectable, bool i_checked,
             uint8_t i_or, uint8_t i_og, uint8_t i_ob,
             uint8_t i_fr, uint8_t i_fg, uint8_t i_fb);
    virtual ~Checkbox();

    uint8_t            getOR()        const { return _outlineColor[0];  }
    uint8_t            getOG()        const { return _outlineColor[1];  }
    uint8_t            getOB()        const { return _outlineColor[2];  }
    uint8_t            getFR()        const { return _fillColor[0];     }
    uint8_t            getFG()        const { return _fillColor[1];     }
    uint8_t            getFB()        const { return _fillColor[2];     }

    bool               isChecked()    const { return _checked;          }
    void               setValue(bool i_newValue) { _checked = i_newValue ; }

};

#endif /* SRC_UNO_ITEMS_CHECKBOX_H_ */

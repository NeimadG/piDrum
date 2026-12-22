/*
 * ItemBase.h
 *
 *  Created on: 21 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMBASE_H_
#define SRC_UNO_ITEMBASE_H_

//definition des primitives
#include <stdint.h>
#include <auto_ptr.h>

class ItemBase
{
  public:
    enum EItemType
    {
      IT_UNDEFINED,
      IT_BACKGROUND,
      IT_LINE,
      IT_RECT,
      IT_BARGRAPH,
      IT_CHECKBOX,
      IT_TEXT,
      IT_SELECT_AREA,
      IT_SCROLLBAR
    };


  protected:
    EItemType _type;
    uint8_t   _x;
    uint8_t   _y;
    uint8_t   _width;
    uint8_t   _height;
    uint8_t   _sx;
    uint8_t   _sy;
    uint8_t   _sw;
    uint8_t   _sh;

  public:
    bool      _selectable;
    bool      _visible;

  public:
    ItemBase();
    ItemBase(EItemType i_type);
    ItemBase(EItemType i_type, uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h, uint8_t i_sx, uint8_t i_sy, uint8_t i_sw, uint8_t i_sh, bool i_selectable);
    virtual ~ItemBase();

    EItemType getType()   const { return _type ;   }
    uint8_t   getX()      const { return _x ;      }
    uint8_t   getY()      const { return _y ;      }
    uint8_t   getWidth()  const { return _width ;  }
    uint8_t   getHeight() const { return _height ; }

    void setSelectionArea(uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h)
    {
      _sx = i_x;
      _sy = i_y;
      _sw = i_w;
      _sh = i_h;
    }

    //pour les dessins de selection
    uint8_t   getSelX()      const { return _sx ;  }
    uint8_t   getSelY()      const { return _sy ;  }
    uint8_t   getSelWidth()  const { return _sw ;  }
    uint8_t   getSelHeight() const { return _sh ;  }

};


typedef std::auto_ptr<ItemBase> ItemBaseAutoPtr;

#endif /* SRC_UNO_ITEMBASE_H_ */

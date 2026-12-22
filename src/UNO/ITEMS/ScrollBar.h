/*
 * ScrollBar.h
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_SCROLLBAR_H_
#define SRC_UNO_ITEMS_SCROLLBAR_H_

#include "ItemBase.h"


class ScrollBar : public ItemBase
{
  public:
    uint8_t _r;
    uint8_t _g;
    uint8_t _b;

  private:
    uint32_t _range;
    uint32_t _pos;
    uint8_t  _ySlider;
    uint8_t  _hSlider;

  public:
    ScrollBar();
    ScrollBar(uint8_t i_x, uint8_t i_y1, uint8_t i_y2);
    virtual ~ScrollBar();

    uint8_t red()   const { return _r; }
    uint8_t green() const { return _g; }
    uint8_t blue()  const { return _b; }

    uint8_t getYSlider(){return _ySlider;}
    uint8_t getHSlider(){return _hSlider;}

    void update(uint32_t i_range, uint32_t i_viewRange, uint32_t i_pos);
};

#endif /* SRC_UNO_ITEMS_LINE_H_ */

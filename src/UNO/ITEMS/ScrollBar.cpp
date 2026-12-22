/*
 * ScrollBar.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "ScrollBar.h"
#include <string.h>
#include <algorithm>


ScrollBar::ScrollBar():
  ItemBase(IT_SCROLLBAR),
  _r(0),
  _g(0),
  _b(0),
  _range(0),
  _pos(0),
  _ySlider(0),
  _hSlider(0)
{
}

ScrollBar::ScrollBar(uint8_t i_x, uint8_t i_y1, uint8_t i_y2):
   ItemBase(IT_SCROLLBAR, i_x, i_y1, 0, i_y2 - i_y1, 0, 0, 0, 0, false),
   _r(0),
   _g(0),
   _b(0),
   _range(0),
   _pos(0),
   _ySlider(0),
   _hSlider(0)
{
}


ScrollBar::~ScrollBar()
{

}


void ScrollBar::update(uint32_t i_range, uint32_t i_viewRange, uint32_t i_pos)
{
  _range = i_range;
  if(i_viewRange >= i_range )
  {
    _ySlider = 0;
    _pos     = 0;
    _hSlider = _height;
  }
  else
  {
    float sliderHeight = ((float)i_viewRange / (float)i_range) * _height;
    _hSlider = std::max(sliderHeight, (float)3);

    _pos              = i_pos;
    uint32_t posRange = _height - _hSlider;
    _ySlider = ((float)i_pos / (float)(i_range - i_viewRange)) * posRange;
  }
}

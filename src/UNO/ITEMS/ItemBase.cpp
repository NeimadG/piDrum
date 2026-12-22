/*
 * ItemBase.cpp
 *
 *  Created on: 21 janv. 2017
 *      Author: NEi-PC7
 */

#include "ItemBase.h"

ItemBase::ItemBase():
 _type(IT_UNDEFINED),
 _x(0),
 _y(0),
 _width(0),
 _height(0),
 _sx(0),
 _sy(0),
 _sw(0),
 _sh(0),
 _selectable(false),
 _visible(true)
{
  // TODO Auto-generated constructor stub
}

ItemBase::ItemBase(EItemType i_type):
 _type(i_type),
 _x(0),
 _y(0),
 _width(0),
 _height(0),
 _sx(0),
 _sy(0),
 _sw(0),
 _sh(0),
 _selectable(false),
 _visible(true)
{
  // TODO Auto-generated constructor stub
}

ItemBase::ItemBase(EItemType i_type, uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h,
                   uint8_t i_sx, uint8_t i_sy, uint8_t i_sw, uint8_t i_sh, bool i_selectable):
  _type(i_type),
  _x(i_x),
  _y(i_y),
  _width(i_w),
  _height(i_h),
  _sx(i_sx),
  _sy(i_sy),
  _sw(i_sw),
  _sh(i_sh),
  _selectable(i_selectable),
  _visible(true)
{
}

ItemBase::~ItemBase()
{
  // TODO Auto-generated destructor stub
}


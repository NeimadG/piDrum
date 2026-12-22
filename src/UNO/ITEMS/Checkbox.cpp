/*
 * Background.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "Checkbox.h"
#include <string.h>

Checkbox::Checkbox():
  ItemBase(IT_CHECKBOX),
  _checked(false)
{
  _fillColor[0] = 0;
  _fillColor[1] = 0;
  _fillColor[2] = 0;
  _outlineColor[0] = 0;
  _outlineColor[1] = 0;
  _outlineColor[2] = 0;
}

Checkbox::Checkbox(uint8_t i_x, uint8_t i_y, uint8_t i_edge, bool i_selectable, bool i_checked,
                   uint8_t i_or, uint8_t i_og, uint8_t i_ob,
                   uint8_t i_fr, uint8_t i_fg, uint8_t i_fb):
  ItemBase(IT_CHECKBOX, i_x, i_y, i_edge, i_edge, i_x - 1, i_y - 1, i_edge + 2, i_edge + 2, i_selectable),
  _checked(i_checked)
{
  _fillColor[0]    = i_fr;
  _fillColor[1]    = i_fg;
  _fillColor[2]    = i_fb;
  _outlineColor[0] = i_or;
  _outlineColor[1] = i_og;
  _outlineColor[2] = i_ob;
}

Checkbox::~Checkbox()
{

}

/*
 * Background.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "Text.h"
#include <string.h>

Text::Text():
  ItemBase(IT_TEXT),
  _fontSize(0)
{
  _color[0] = 0;
  _color[1] = 0;
  _color[2] = 0;
}

Text::Text(uint8_t i_x, uint8_t i_y, uint8_t i_w,  uint8_t i_h, bool i_selectable, std::string i_string, uint8_t i_fontSize, uint8_t i_r, uint8_t i_g, uint8_t i_b):
  ItemBase(IT_TEXT, i_x, i_y, i_w, i_h, i_x - 2, i_y - 2, i_w + 4, i_h + 4, i_selectable),
  _string(i_string),
  _fontSize(i_fontSize)
{
  _color[0] = i_r;
  _color[1] = i_g;
  _color[2] = i_b;
}

Text::~Text()
{

}

void Text::setColor(uint8_t i_r, uint8_t i_g, uint8_t i_b)
{
  _color[0] = i_r;
  _color[1] = i_g;
  _color[2] = i_b;
}

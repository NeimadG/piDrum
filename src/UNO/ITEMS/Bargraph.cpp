/*
 * Bargraph.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "Bargraph.h"
#include <string.h>

Bargraph::Bargraph():
  ItemBase(IT_BARGRAPH),
  _value(0)
{
  _outlineColor[0] = 0;
  _outlineColor[1] = 0;
  _outlineColor[2] = 0;
  _fillColor[0]    = 0;
  _fillColor[1]    = 0;
  _fillColor[2]    = 0;
}

Bargraph::Bargraph(uint8_t i_x, uint8_t i_y,
                   uint8_t i_w, uint8_t i_h,
                   bool i_selectable,
                   uint8_t i_or, uint8_t i_og, uint8_t i_ob,
                   uint8_t i_fr, uint8_t i_fg, uint8_t i_fb):
   ItemBase(IT_BARGRAPH, i_x, i_y, i_w, i_h, i_x - 1, i_y - 1, i_w + 2, i_h + 2, i_selectable),
   _value(0)
{
  _outlineColor[0] = i_or;
  _outlineColor[1] = i_og;
  _outlineColor[2] = i_ob;
  _fillColor[0]    = i_fr;
  _fillColor[1]    = i_fg;
  _fillColor[2]    = i_fb;
}

void  Bargraph::changeFillColor(uint8_t i_newColor[3])
{
  _fillColor[0] = i_newColor[0];
  _fillColor[1] = i_newColor[1];
  _fillColor[2] = i_newColor[2];
}

Bargraph::~Bargraph()
{

}

void Bargraph::computeDimensions(float i_value, SBGDim& o_dim)
{
  uint8_t innerHeight = _height - 2;
  o_dim.filledHeight  = (innerHeight * i_value) + 0.5f; //+0.5 pour arrondir
  o_dim.emptyHeight   = innerHeight - o_dim.filledHeight;
}

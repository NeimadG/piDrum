/*
 * SelectArea.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "SelectArea.h"
#include <string.h>

SelectArea::SelectArea():
  ItemBase(IT_SELECT_AREA)
{
}

SelectArea::SelectArea(uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h):
   ItemBase(IT_SELECT_AREA, i_x, i_y, i_w, i_h, i_x, i_y, i_w, i_h, false)
{
}


SelectArea::~SelectArea()
{

}

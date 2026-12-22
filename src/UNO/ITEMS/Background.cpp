/*
 * Background.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "Background.h"
#include <string.h>

Background::Background(uint8_t i_r, uint8_t i_g, uint8_t i_b):
  ItemBase(IT_BACKGROUND)
{
  _color[0] = i_r;
  _color[1] = i_g;
  _color[2] = i_b;
}

Background::~Background()
{

}

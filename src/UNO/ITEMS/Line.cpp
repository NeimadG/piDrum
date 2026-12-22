/*
 * Line.cpp
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#include "Line.h"
#include <string.h>

Line::Line():
  ItemBase(IT_LINE)
{
  _color[0] = 0;
  _color[1] = 0;
  _color[2] = 0;
}

Line::Line(uint8_t i_x1, uint8_t i_y1, uint8_t i_x2, uint8_t i_y2, uint8_t i_color[3], uint8_t i_nPoints):
   ItemBase(IT_LINE, i_x1, i_y1, 0, 0, 0, 0, 0, 0, false)
{
  _points.reserve(i_nPoints);
  _points.push_back(Point(  _x,   _y, true));
  _points.push_back(Point(i_x2, i_y2, true));
  memcpy(_color, i_color, sizeof(_color));
}


Line::~Line()
{

}

void Line::addPoint(uint8_t i_x, uint8_t i_y, bool i_pen)
{
  _points.push_back(Point(i_x, i_y, i_pen));
}

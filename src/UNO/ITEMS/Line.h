/*
 * Line.h
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_LINE_H_
#define SRC_UNO_ITEMS_LINE_H_

#include <vector>

#include "ItemBase.h"


class Line : public ItemBase
{
  public:

    struct Point
    {
      uint8_t x;
      uint8_t y;
      bool    pen;

      Point():
        x(0),
        y(0),
        pen(true)
      {}

      Point(uint8_t i_x, uint8_t i_y, bool i_pen):
        x(i_x),
        y(i_y),
        pen(i_pen)
      {}

    };

    typedef std::vector<Point> Points;

  private:
    Points  _points;
    uint8_t _color[3];

  public:
    Line();
    Line(uint8_t i_x1, uint8_t i_y1, uint8_t i_x2, uint8_t i_y2, uint8_t i_color[3], uint8_t i_nPoints = 2);
    virtual ~Line();

    Points::const_iterator  begin() const { return _points.begin(); }
    Points::const_iterator  end()   const { return _points.end();   }
    Point&                  operator[](int i) { return _points[i];  }
    uint32_t                count() const { return _points.size();  }
    uint8_t                 red()   const { return _color[0];       }
    uint8_t                 green() const { return _color[1];       }
    uint8_t                 blue()  const { return _color[2];       }
    Line&                   setRed(uint8_t i_c)    { _color[0] = i_c; return *this; }
    Line&                   setGreen(uint8_t i_c)  { _color[1] = i_c; return *this; }
    Line&                   setBlue(uint8_t i_c)   { _color[2] = i_c; return *this; }

    void addPoint(uint8_t i_x, uint8_t i_y, bool i_pen = true);
    void reserve(uint32_t i_n) { _points.reserve(i_n);}
    void clear() { _points.clear();}
};

#endif /* SRC_UNO_ITEMS_LINE_H_ */

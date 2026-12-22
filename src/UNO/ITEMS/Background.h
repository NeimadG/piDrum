/*
 * Background.h
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_BACKGROUND_H_
#define SRC_UNO_ITEMS_BACKGROUND_H_

#include <vector>

#include "ItemBase.h"


class Background : public ItemBase
{
  private:
    uint8_t _color[3];

  public:
    Background(uint8_t i_r, uint8_t i_g, uint8_t i_b);
    virtual ~Background();

    uint8_t getR() const { return _color[0]; }
    uint8_t getG() const { return _color[1]; }
    uint8_t getB() const { return _color[2]; }
};

#endif /* SRC_UNO_ITEMS_BACKGROUND_H_ */

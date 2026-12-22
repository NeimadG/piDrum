/*
 * SelectArea.h
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_SELECTAREA_H_
#define SRC_UNO_ITEMS_SELECTAREA_H_

#include <vector>

#include "ItemBase.h"


class SelectArea : public ItemBase
{
  public:
    SelectArea();
    SelectArea(uint8_t i_x, uint8_t i_y, uint8_t i_w, uint8_t i_h);
    virtual ~SelectArea();

};

#endif /* SRC_UNO_ITEMS_SELECTAREA_H_ */

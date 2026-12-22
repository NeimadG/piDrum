/*
 * Bargraph.h
 *
 *  Created on: 22 janv. 2017
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_ITEMS_BARGRAPH_H_
#define SRC_UNO_ITEMS_BARGRAPH_H_

#include "ItemBase.h"


class Bargraph : public ItemBase
{
  public:
    struct SBGDim
    {
      uint8_t emptyHeight;
      uint8_t filledHeight;
    };
  private:
    float   _value;
    uint8_t _outlineColor[3];
    uint8_t _fillColor[3];

  public:
    Bargraph();
    Bargraph(uint8_t i_x, uint8_t i_y,
             uint8_t i_w, uint8_t i_h,
             bool i_selectable,
             uint8_t i_or, uint8_t i_og, uint8_t i_ob,
             uint8_t i_fr, uint8_t i_fg, uint8_t i_fb);
    virtual ~Bargraph();

    uint8_t getOR()  const { return _outlineColor[0] ; }
    uint8_t getOG()  const { return _outlineColor[1] ; }
    uint8_t getOB()  const { return _outlineColor[2] ; }
    uint8_t getFR()  const { return _fillColor[0]    ; }
    uint8_t getFG()  const { return _fillColor[1]    ; }
    uint8_t getFB()  const { return _fillColor[2]    ; }

    float getValue() const { return _value      ; }
    void  setValue(float i_newValue) { _value = i_newValue ; }
    void  changeFillColor(uint8_t i_newColor[3]);

    void computeDimensions(float i_value, SBGDim& o_dim);
};

#endif /* SRC_UNO_ITEMS_BARGRAPH_H_ */

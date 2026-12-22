
#ifndef __alias_cast_h
#define __alias_cast_h

/*-------------------------------INCLUDES--------------------------------*/
#ifdef DEBUG
#include "Error.h"
#endif
/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  template<typename RAW_TYPE, typename CAST_TYPE>
  struct alias_cast_t
  {
    union
    {
      RAW_TYPE  raw;
      CAST_TYPE data;
    };
  };

  template<typename CAST_TYPE, typename RAW_TYPE>
  CAST_TYPE alias_cast(const RAW_TYPE i_raw)
  {
    alias_cast_t<RAW_TYPE, CAST_TYPE> ac;
#ifdef DEBUG
    if(sizeof(RAW_TYPE) != sizeof(CAST_TYPE))
    {
      FATAL_ERROR("unexpected sizeof(RAW_TYPE) != sizeof(CAST_TYPE) ");
    }
#endif
    ac.raw = i_raw;
    return ac.data;
  }
}
#endif //__alias_cast_h

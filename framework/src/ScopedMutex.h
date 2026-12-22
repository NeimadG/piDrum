
#ifndef __ScopedMutex_h
#define __ScopedMutex_h

/*-------------------------------INCLUDES--------------------------------*/
#include "NonCopyable.h"

/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  class Mutex;

  //////////////////////////////////////////////////////////////////////////
  /**
   * @class ScopedMutex
   * @brief Classe gerant le verouillage/deverouillage d'un mutex dans un bloc
   */
  //////////////////////////////////////////////////////////////////////////
  class ScopedMutex : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

      /*-------------------------------- MEMBERS ---------------------------------*/
    protected:
      Mutex&    _mutex;

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    public:
      ScopedMutex(Mutex& i_mutex);
      ~ScopedMutex();
  };
}

#endif //__ScopedMutex_h

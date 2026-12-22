
#ifndef __Mutex_h
#define __Mutex_h

/*-------------------------------INCLUDES--------------------------------*/
#include "pthread.h"
#include "NonCopyable.h"

/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{

  //////////////////////////////////////////////////////////////////////////
  /**
   * @class Mutex
   * @brief Classe d'abstraction pour l'utilisation des mutex
   *
   */
  //////////////////////////////////////////////////////////////////////////
  class Mutex : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

      /*-------------------------------- MEMBERS ---------------------------------*/
    protected:
      pthread_mutex_t _mutex;

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    public:
      Mutex();
      ~Mutex();

      /*------------------------------- METHODS ----------------------------------*/
    public:
      void lock();
      void unlock();
  };
}

#endif //__Mutex_h

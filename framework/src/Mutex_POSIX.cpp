
#include "Mutex.h"
#include "Error.h"

namespace FWK
{
  Mutex::Mutex()
  {
    if(pthread_mutex_init(&_mutex, NULL) != 0)
    {
      FATAL_ERROR("pthread_mutex_init error");
    }
  }

  Mutex::~Mutex()
  {
    if(pthread_mutex_destroy(&_mutex) != 0)
    {
      FATAL_ERROR("pthread_mutex_destroy error");
    }
  }

  void Mutex::lock()
  {
    if(pthread_mutex_lock(&_mutex) != 0)
    {
      FATAL_ERROR("pthread_mutex_lock error");
    }
  }

  void Mutex::unlock()
  {
    if(pthread_mutex_unlock(&_mutex) != 0)
    {
      FATAL_ERROR("pthread_mutex_unlock error");
    }
  }
}

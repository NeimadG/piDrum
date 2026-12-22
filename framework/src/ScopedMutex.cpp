
#include "ScopedMutex.h"
#include "Mutex.h"

namespace FWK
{
  ScopedMutex::ScopedMutex(Mutex& i_mutex):_mutex(i_mutex)
  {
    _mutex.lock();
  }
  ScopedMutex::~ScopedMutex()
  {
    _mutex.unlock();
  }
}

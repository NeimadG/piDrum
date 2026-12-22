
#ifndef __SoundWatchdog_H_
#define __SoundWatchdog_H_

#include "defs.h"
#include "Thread.h"
#include <semaphore.h>


class SoundWatchdog : public FWK::Thread
{
  private:
    sem_t     _semaphore;

  protected:
    virtual void onStart();
    virtual void onExecute();

  public:
    SoundWatchdog();
    virtual ~SoundWatchdog();
    void stop();

  public:
    void post();
};

#endif

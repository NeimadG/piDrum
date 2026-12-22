
#include "SoundWatchdog.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>


SoundWatchdog::SoundWatchdog():
      Thread(10)
{
}

SoundWatchdog::~SoundWatchdog()
{
  sem_init(&_semaphore, 0, 0);
}

void SoundWatchdog::onStart()
{
  //attente du message de demarrage
  sem_wait(&_semaphore);
}

void SoundWatchdog::post()
{
  bool done = false;
  while(done == false)
  {
    if(sem_post(&_semaphore) < 0)
    {
      //si le semaphore est plein, ignorer le post
      if(errno == EOVERFLOW)
      {
        done = true;
      }
    }
    else
    {
      done = true;
    }
  }
}

void SoundWatchdog::stop()
{
  _stopRequested = true;
}

void SoundWatchdog::onExecute()
{
  usleep(200000);

  if(sem_trywait(&_semaphore) < 0)
  {
    //impossible de decrementer => erreur watchodog
    if(errno == EAGAIN)
    {
      printf("ERREUR : erreur de watchdog\n");
      exit(10);
    }
    else
    {
      printf("ERREUR : erreur de semaphore %d\n", errno);
      perror("erreur");
      exit(10);
    }
  }
  else
  {
    //purger
    while(sem_trywait(&_semaphore) == 0);
  }
}

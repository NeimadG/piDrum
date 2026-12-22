
#ifndef __Thread_h
#define __Thread_h

/*-------------------------------INCLUDES--------------------------------*/
#include <pthread.h>
#include "FrameworkTypes.h"
#include "NonCopyable.h"

#include <sched.h>
/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  //////////////////////////////////////////////////////////////////////////
  /**
   * @class Thread
   * @brief Classe d'abstraction pour l'utilisation des threads
   *        Exemple d'utilisation :
   *          MyThread thread = new MyThread();
   *          thread->start();   // lancement du thread
   *          //do-stuff....
   *          thread->stop();    // demande l'arret du thread
   *          thread->join();    // attente de la fin du thread
   */
  //////////////////////////////////////////////////////////////////////////
  class Thread : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

      /*-------------------------------- MEMBERS ---------------------------------*/
    private:
      pthread_t        _thread;
      ThreadPriority   _priority;
    protected:
      bool             _stopRequested;

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    public:
      Thread();
      Thread(ThreadPriority i_priority);

      virtual ~Thread();

      /*------------------------------- METHODS ----------------------------------*/
    public:

      void run();

    protected:

      virtual void onStart();

      virtual void onExecute() = 0;

      virtual void onEnd();

    public:
      inline void setPriority(const ThreadPriority i_priority){_priority = i_priority;}

      void setCPU(int i_cpu);

      void start();

      void join() const;

      void stop();

      //temp
    protected:
      pthread_t getThread() const {return _thread;}

  };
}

#endif //__Thread_h

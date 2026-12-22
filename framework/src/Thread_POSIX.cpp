
#include "Thread.h"
#include "FwkLogDef.h"
#include "Error.h"
#include "FrameworkDef.h"  //pour SIGNAL_STOP_THREAD
#include <errno.h>
#include <signal.h>

#define  THREAD_UNDEF  0
namespace FWK
{


  static void stop_thread_handler(int /*i_signal*/)
  {
    /* On ne fait rien ici,
     * le signal permet d'arreter les appels systemes bloquant en cours
     */
  }

  static void * register_stop_thread_handler()
  {
    /*
     * Etablissement de la callback pour un signal de type SIGNAL_STOP_THREAD
     * il faut definir une callback sinon le signal n'est pas gere au niveau applicatif
     */
    struct sigaction sigAction;
    sigAction.sa_handler = stop_thread_handler;
    sigAction.sa_flags = 0;
    sigemptyset(&sigAction.sa_mask);
    if (sigaction(SIGNAL_STOP_THREAD, &sigAction, NULL) == -1)
    {
      FATAL_ERROR("sigaction() errno="<<errno);
    }
    return NULL;
  }

  static void * g_dummy_variable = register_stop_thread_handler(); /* initialisation de la callback sur le signal SIGNAL_STOP_THREAD au demarrage de l'appli*/

  static void * run_callback(void * i_pThis)
  {
    //Execution de la routine du thread
    (reinterpret_cast<Thread*> (i_pThis))->run();
    return NULL;
  }

  Thread::Thread():
      _thread(THREAD_UNDEF),
      _priority(THREAD_PRIORITY_UNDEF),
      _stopRequested(false)
  {
  }

  Thread::Thread(ThreadPriority i_priority):
      _thread(THREAD_UNDEF),
      _priority(i_priority),
      _stopRequested(false)
  {
  }

  Thread::~Thread()
  {
    /* destructeur a surcharger */
  }


  void Thread::run()
  {
    try
    {
      /* maskage de tous les signaux excepte SIGNAL_STOP_THREAD et SIGNAL_TIMER*/
      sigset_t  signals;
      sigfillset(&signals);                    //tous les signaux doivent etre bloques
      sigdelset(&signals, SIGNAL_TIMER);       //sauf les signaux de type timers
      sigdelset(&signals, SIGNAL_STOP_THREAD); //sauf les signaux de type stop thread
      const int result = pthread_sigmask(SIG_SETMASK,&signals, NULL /*oldset*/);
      switch(result)
      {
        case 0:       /*success*/                                break;
        case EFAULT : FATAL_ERROR("pthread_sigmask [EFAULT]");   break;
        case EINVAL : FATAL_ERROR("pthread_sigmask [EINVAL]");   break;
        default:      FATAL_ERROR("pthread_sigmask "<<result);    break;
      }

      onStart();

      while(_stopRequested == false)
      {
        onExecute();
      }

      onEnd();
    }
    catch(FatalErrorException const& )
    {
      //il y a eu un appel a FATAL_ERROR, fin du thread
    }
    catch(std::exception const& e)
    {
      try
      {
        FATAL_ERROR("std::exception(" << e.what()<<")");
      }
      catch(FatalErrorException const& )
      {
        //il y a eu un appel a FATAL_ERROR, fin du thread
      }
    }
    _thread = THREAD_UNDEF;
  }

  void Thread::onStart()
  {
    /* methode a surcharger */
  }

  void Thread::onEnd()
  {
    /* methode a surcharger */
  }

  void Thread::setCPU(int i_cpu)
  {
    if(_thread != THREAD_UNDEF)
    {
      cpu_set_t set;
      CPU_ZERO(&set);
      CPU_SET(i_cpu,&set);
      const int result = pthread_setaffinity_np(_thread, sizeof(cpu_set_t), &set);
      if(result != 0)
      {
        FATAL_ERROR("pthread_setaffinity_np " << result);
      }
    }
    else
    {
      FATAL_ERROR("pthread undef ");
    }
  }

  void Thread::start()
  {
    /* creation du thread */
    const int result = pthread_create(&_thread, NULL, run_callback, this);
    switch (result)
    {
      case 0: /* success */                                   break;
      case EAGAIN:  FATAL_ERROR("pthread_create [EAGAIN]");   break;
      case EINVAL:  FATAL_ERROR("pthread_create [EINVAL]");   break;
      case ESRCH:   FATAL_ERROR("pthread_create [ESRCH");     break;
      default:      FATAL_ERROR("pthread_create " << result);  break;
    }

    /* definition de la priorite du thread */
    if(_priority != THREAD_PRIORITY_UNDEF)
    {
      struct sched_param param;
      param.sched_priority = _priority;

      const int value = pthread_setschedparam(_thread,SCHED_FIFO,&param);
      switch(value)
      {
        case 0:
          // Rien a faire
          break;
        case EPERM:
          /* Il n'est pas possible d'augmenter la priorite du thread
          On ne quitte pas l'application pour autant */
          LOGERR("no permission to set thread priority");
          break;
        case ESRCH:   FATAL_ERROR("pthread_setschedparam [ESRCH]");   break;
        case EINVAL:  FATAL_ERROR("pthread_setschedparam [EINVAL]");  break;
        case ENOTSUP: FATAL_ERROR("pthread_setschedparam [ENOTSUP]"); break;
        default:      FATAL_ERROR("pthread_setschedparam " << value); break;
      }
    }
  }

  void Thread::join() const
  {
    if(_thread != THREAD_UNDEF)
    {
      const int value = pthread_join(_thread, NULL);
      switch (value)
      {
        case 0: /* success */                                   break;
        case EDEADLK: FATAL_ERROR("pthread_join [EDEADLK]");    break;
        case EINVAL:  FATAL_ERROR("pthread_join [EINVAL]");     break;
        case ESRCH:   FATAL_ERROR("pthread_join [ESRCH]");      break;
        default:      FATAL_ERROR("pthread_join " << value);    break;
      }
    }
  }

  void Thread::stop()
  {
    if(_thread != THREAD_UNDEF)
    {
      // on positionne le boolean de demande d'arret du thread
      _stopRequested = true;
      /*
       * on envoi le signal SIGNAL_STOP_THREAD au thread
       * pour le cas ou le thread serait en attente bloquante sur un i/o
       */
      const int result = pthread_kill(_thread, SIGNAL_STOP_THREAD);
      switch(result)
      {
        case 0 :      /*success*/;                            break;
        case EINVAL:  FATAL_ERROR("pthread_kill [EINVAL]");   break;
        default:      FATAL_ERROR("pthread_kill " << result);  break;
      }
    }
  }


}

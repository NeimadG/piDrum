

#include "IOWatcher.h"

#include <errno.h>
#include <sys/time.h> 
#include "Error.h"

#include "Queue.h"
#include "StreamSocket.h"
#include "UdpSocket.h"

namespace FWK
{
  IOWatcher::SIoTimer::SIoTimer():
    isPeriodical(false),
    isEnabled(false),
    isImmediate(false)
  {value.tv_sec = 0 ; value.tv_usec = 0;}

  void IOWatcher::SIoTimer::activate(bool i_activate)
  {
    isEnabled = i_activate;
  }

  void IOWatcher::SIoTimer::reset()
  {
    isPeriodical  = false;
    isEnabled     = false;
    isImmediate   = false;
    value.tv_sec  = 0 ;
    value.tv_usec = 0;
  }

  bool IOWatcher::SIoTimer::hasTriggered(timeval_t& i_now)
  {
    bool triggered = false;
    if(isEnabled)
    {
    //si timer a declenchement immediat
    if(isImmediate)
    {
      triggered = true;

      if(isPeriodical == false)
      {
      isEnabled = false;
      }
    }
    else
    {
      if((i_now.tv_sec > triggerDate.tv_sec)       //si secondes depassees
       ||                                        //  OU
       (   i_now.tv_sec  == triggerDate.tv_sec   //si meme seconde...
        && i_now.tv_usec >= triggerDate.tv_usec) //...mais usec depassees
       )
      {
      triggered = true;

      //si periodique, mettre a jour sa date
      if(isPeriodical)
      {
        //incrementer la date cible de la periode
        triggerDate.tv_usec += value.tv_usec;
        triggerDate.tv_sec += value.tv_sec;

        //si on a atteint ou depasse 1000000us
        while(triggerDate.tv_usec >= 1000000)
        {
        triggerDate.tv_sec++;
        triggerDate.tv_usec -= 1000000;
        }
      }
      else
      {
        isEnabled = false;
      }
      }
    }
    }

    return triggered;
  }

  void IOWatcher::SIoTimer::configure(const timeval_t& i_timeout)
  {
    value        = i_timeout;
    isEnabled    = false;

    if(value.tv_sec == 0 && value.tv_usec == 0)
    {
    isImmediate = true;
    }
    else
    {
    isImmediate = false;
    }
  }

  void IOWatcher::SIoTimer::setTimeout(const timeval_t& i_timeout)
  {
    isPeriodical = false;
    configure(i_timeout);
  }

  void IOWatcher::SIoTimer::setPeriodical(const timeval_t& i_timeout)
  {
    isPeriodical = true;
    configure(i_timeout);
  }

  void IOWatcher::SIoTimer::start(const timeval_t& i_baseTime)
  {
    isEnabled = true;

    //on ne met a jour la date de declenchement que si le timer n'est pas immediat
    if(isImmediate == false)
    {
    //incrementer la date cible de la periode
    triggerDate.tv_usec = i_baseTime.tv_usec + value.tv_usec;
    triggerDate.tv_sec  = i_baseTime.tv_sec  + value.tv_sec;

    //si on a atteint ou depasse 1000000us
    while(triggerDate.tv_usec >= 1000000)
    {
      triggerDate.tv_sec++;
      triggerDate.tv_usec -= 1000000;
    }
    }
  }


  IOWatcher::IOWatcher() :
      _maxFd(0),
      _pTimeout(NULL),
      _nextAvailableTimerId(0)
  {
    FD_ZERO(&_readSet);
    FD_ZERO(&_writeSet);
    _maxFdRd = 0;
    _maxFdWr = 0;
    _maxFd = 0;

    _timeout.tv_sec     = 0;
    _timeout.tv_usec    = 0;
  }

  void IOWatcher::resetRead()
  {
    FD_ZERO(&_readSet);
    _maxFdRd = 0;
    _readMap.clear();

    updateMaxFd();
  }

  void IOWatcher::resetWrite()
  {
    FD_ZERO(&_writeSet);
    _maxFdWr = 0;
    _writeMap.clear();

    updateMaxFd();
  }

  void IOWatcher::reset()
  {
    resetWrite();
    resetRead();
  }

  void IOWatcher::addReadMonitoring(const int i_fileDescriptor, const void * i_ptr)
  {
    //ajouter le FD que s'il n'est pas deja existant
    if(FD_ISSET(i_fileDescriptor, &_readSet) == 0)
    {
      FD_SET(i_fileDescriptor,&_readSet);
      if(i_fileDescriptor > _maxFdRd)
      {
        _maxFdRd = i_fileDescriptor;
        updateMaxFd();
      }
      _readMap.insert(FileDescriptorPair(i_fileDescriptor,i_ptr));
    }
  }

  void IOWatcher::addReadMonitoring(const Queue * i_pQueue)
  {
    addReadMonitoring(i_pQueue->getId(), reinterpret_cast<const void*> (i_pQueue));
  }

  void IOWatcher::addReadMonitoring(const StreamSocket * i_pStreamSocket)
  {
    addReadMonitoring(i_pStreamSocket->getId(), reinterpret_cast<const void*> (i_pStreamSocket));
  }

  void IOWatcher::addReadMonitoring(const UdpSocket * i_pUdpSocket)
  {
    addReadMonitoring(i_pUdpSocket->getId(), reinterpret_cast<const void*> (i_pUdpSocket));
  }

  void IOWatcher::addReadMonitoring(const int * i_fd)
  {
    addReadMonitoring(*i_fd, reinterpret_cast<const void*> (i_fd));
  }


  void IOWatcher::removeReadMonitoring(const StreamSocket * i_pStreamSocket)
  {
    FileDescriptorIterNonConst iter = _readMap.find(i_pStreamSocket->getId());
    if(iter != _readMap.end())
    {
      FD_CLR(iter->first, &_readSet);
      _readMap.erase(iter);

      _maxFdRd = 0;
      for(FileDescriptorIter cIter = _readMap.begin() ; cIter != _readMap.end() ; ++cIter)
      {
        if(cIter->first > _maxFdRd)
        {
          _maxFdRd = cIter->first;
        }
      }
      updateMaxFd();
    }
  }

  void IOWatcher::addWriteMonitoring(const StreamSocket * i_pStreamSocket)
  {
    const int fd = i_pStreamSocket->getId();
    //ajouter le FD que s'il n'est pas deja existant
    if(FD_ISSET(fd, &_writeSet) == 0)
    {
      FD_SET(fd,&_writeSet);
      if(fd > _maxFdWr)
      {
        _maxFdWr = fd;
        updateMaxFd();
      }
      _writeMap.insert(FileDescriptorPair(fd,reinterpret_cast<const void*> (i_pStreamSocket)));
    }
  }

  void IOWatcher::removeWriteMonitoring(const StreamSocket * i_pStreamSocket)
  {
    FileDescriptorIterNonConst iter = _writeMap.find(i_pStreamSocket->getId());
    if(iter != _writeMap.end())
    {
      FD_CLR(iter->first, &_writeSet);
      _writeMap.erase(iter);

      _maxFdWr = 0;
      for(FileDescriptorIter cIter = _writeMap.begin() ; cIter != _writeMap.end() ; ++cIter)
      {
        if(cIter->first > _maxFdWr)
        {
          _maxFdWr = cIter->first;
        }
      }
      updateMaxFd();
    }
  }

  IoTimerId IOWatcher::createNewTimer()
  {
    IoTimerId id = _nextAvailableTimerId++;
    _timerMap.insert(TimerMapPair(id, SIoTimer()));
    return id;
  }

  void IOWatcher::setTimeout(IoTimerId i_id, const timeval_t &i_value, bool i_start /* = true */)
  {
    TimerMap::iterator it = _timerMap.find(i_id);
    if(it != _timerMap.end())
    {
      SIoTimer& curTimer = it->second;
      curTimer.setTimeout(i_value);

      if(i_start)
      {
        startTimer(curTimer);
      }
    }
    else
    {
      FATAL_ERROR("Unknown timer id " << i_id <<". Use \"createNewTimer\" before creating a timeout.");
    }
  }

  void IOWatcher::setPeriodical(IoTimerId i_id, const timeval_t &i_value, bool i_start /* = true */)
  {
    TimerMap::iterator it = _timerMap.find(i_id);
    if(it != _timerMap.end())
    {
      SIoTimer& curTimer = it->second;
      curTimer.setPeriodical(i_value);

      if(i_start)
      {
        startTimer(curTimer);
      }
    }
    else
    {
      FATAL_ERROR("Unknown timer id " << i_id <<". Use \"createNewTimer\" before creating a periodical timeout.");
    }
  }

  void IOWatcher::clearTimer(IoTimerId i_id)
  {
    _timerMap.erase(i_id);
  }

  void IOWatcher::stopTimer(IoTimerId i_id)
  {
    TimerMap::iterator it = _timerMap.find(i_id);
    if(it != _timerMap.end())
    {
      it->second.activate(false);
    }
    else
    {
      FATAL_ERROR("Unknown timer id " << i_id <<". Use \"createNewTimer\" before stopping a timer.");
    }
  }


  void IOWatcher::startTimer(SIoTimer& i_timer)
  {
    timeval_t now;
    gettimeofday(&now, NULL);
    i_timer.start(now);
  }

  void IOWatcher::startTimer(IoTimerId i_id)
  {
    TimerMap::iterator it = _timerMap.find(i_id);
    if(it != _timerMap.end())
    {
      startTimer(it->second);
    }
    else
    {
      FATAL_ERROR("Unknown timer id " << i_id <<". Use \"createNewTimer\" before starting a timer.");
    }
  }

  bool IOWatcher::isTimerRunning(IoTimerId i_id)
  {
    bool running = false;
    TimerMap::iterator it = _timerMap.find(i_id);
    if(it != _timerMap.end())
    {
      running = it->second.isEnabled;
    }
    else
    {
      FATAL_ERROR("Unknown timer id " << i_id <<". Use \"createNewTimer\" before getting a timer's state.");
    }
    return running;
  }


  void IOWatcher::updateTimeout()
  {
    //heure de maintenant

    _pTimeout = NULL;

    if(_timerMap.size() != 0)
    {
      timeval_t minTimeout;
      minTimeout.tv_sec  = 0;
      minTimeout.tv_usec = 0;

      //cherche la date la plus proche
      TimerMap::const_iterator iter = _timerMap.begin();
      bool foundImmediate = false;
      while(iter != _timerMap.end() && foundImmediate == false)
      {
        if(iter->second.isEnabled)
        {
          //si timer a declenchement immediat
          if(iter->second.isImmediate)
          {
            //timer immediat : timeout a 0
            foundImmediate = true;
            _timeout.tv_sec  = 0;
            _timeout.tv_usec = 0;
            _pTimeout = &_timeout;
          }
          else
          {
            if( _pTimeout == NULL)
            {
              _pTimeout = &_timeout;
              minTimeout  = iter->second.triggerDate;
            }
            else
            {
              if(( iter->second.triggerDate.tv_sec < minTimeout.tv_sec)
                  ||
                  (   (iter->second.triggerDate.tv_sec  == minTimeout.tv_sec)
                   && (iter->second.triggerDate.tv_usec <= minTimeout.tv_usec)))
              {
                minTimeout  = iter->second.triggerDate;
              }
            }
          }
        }
        ++iter;
      }

      //si un timer est trouve
      if(_pTimeout != NULL)
      {
        //calculer le delai que si on a trouve un timer qui n'est pas immediat
        if(foundImmediate != true)
        {
          timeval_t now;
          gettimeofday(&now, NULL);

          //si la date trouvee est anterieure a maintenant, la passer a 0 (select sortira immediatement)
          if((minTimeout.tv_sec < now.tv_sec)
              ||
              (   (minTimeout.tv_sec  == now.tv_sec)
               && (minTimeout.tv_usec <= now.tv_usec)))
          {
            _timeout.tv_sec  = 0;
            _timeout.tv_usec = 0;
          }
          else
          {
            //la date de declenchement est dans le futur, calculer le delai

            _timeout.tv_sec  = minTimeout.tv_sec - now.tv_sec;
            _timeout.tv_usec = minTimeout.tv_usec;

            if(now.tv_usec > minTimeout.tv_usec)
            {
              _timeout.tv_usec += 1000000;
              _timeout.tv_sec--;
            }

            _timeout.tv_usec -= now.tv_usec;
          }
        }
      }
    }
  }

  void IOWatcher::waitForIOReady(const bool i_updateList /*= true*/)
  {
    _selectedList.clear();
    if(!_readMap.empty() || !_writeMap.empty())
    {
      fd_set* pReadSet  = NULL;
      fd_set* pWriteSet = NULL;

      /* copie des fd_set car elles sont modifiees par le select */
      fd_set readSet;
      fd_set writeSet;
      if(!_readMap.empty())
      {
        readSet = _readSet;
        pReadSet = &readSet;
      }

      if(!_writeMap.empty())
      {
        writeSet = _writeSet;
        pWriteSet = &writeSet;
      }

      //mise a jour du timeout si timer definis
      updateTimeout();

      const int activity = select(_maxFd + 1,
                                  pReadSet,
                                  pWriteSet,
                                  NULL,     /* pas de "exception set" */
                                  _pTimeout );
      if(activity < 0)
      {
        switch (errno)
        {
          case EINTR:
            //L'appel a ete interrompu par un signal
            //On retourne une liste vide
            break;
          case EBADF:   FATAL_ERROR("select [EBADF]");    break;
          case EINVAL:  FATAL_ERROR("select [EINVAL]");   break;
          case ENOMEM:  FATAL_ERROR("select [ENOMEM]");   break;
          default:      FATAL_ERROR("select " << errno);  break;
        }
      }
      else
      {
        if(i_updateList == true)
        {
          SIoItem item;
          //si le select retourne pour autre chose qu'un timeout, mettre a jour
          if(activity != 0)
          {
            FileDescriptorIter iter;
            //ajout des FD en lecture
            item.type = IO_READ;
            for (iter = _readMap.begin(); iter != _readMap.end(); ++iter)
            {
              if(FD_ISSET(iter->first,&readSet) != 0)
              {
                item.ptr = iter->second;
                _selectedList.push_back(item);
              }
            }
            //ajout des FD en ecriture
            item.type = IO_WRITE;
            for (iter = _writeMap.begin(); iter != _writeMap.end(); ++iter)
            {
              if(FD_ISSET(iter->first,&writeSet) != 0)
              {
                item.ptr = iter->second;
                _selectedList.push_back(item);
              }
            }
          }

          //s'il y a des timers definis, les traiter
          if(_timerMap.size() != 0)
          {
            //heure de maintenant
            timeval_t now;
            gettimeofday(&now, NULL);

            //mettre a jour les timeouts
            item.type = IO_TIMEOUT;
            for(TimerMap::iterator iter = _timerMap.begin() ; iter != _timerMap.end() ; ++iter)
            {
              if(iter->second.hasTriggered(now))
              {
                item.timerId = iter->first;
                _selectedList.push_back(item);
              }
            }
          }
        }
      }
    }
  }
}

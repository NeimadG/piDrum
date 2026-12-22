

#ifndef __IOWatcher_h
#define __IOWatcher_h

/*-------------------------------INCLUDES--------------------------------*/
#include <stddef.h>
#include "sys/select.h"
#include "NonCopyable.h"

#include <map>
#include <vector>
#include <stdint.h>

/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  class Queue;
  class StreamSocket;
  class UdpSocket;

  enum EIOFlag
  {
    IO_READ,
    IO_WRITE,
    IO_TIMEOUT,
  };

  typedef uint32_t IoTimerId;
  typedef struct timeval timeval_t;

  struct SIoItem
  {
    union
    {
      const void* ptr;
      IoTimerId   timerId;
    };
    EIOFlag     type;

    SIoItem(const void* i_ptr, EIOFlag i_type):
      ptr(i_ptr),
      type(i_type) {}

    SIoItem(IoTimerId i_timerId, EIOFlag i_type):
      timerId(i_timerId),
      type(i_type) {}

    SIoItem():
      ptr(NULL),
      type(IO_READ){}
  };


  //////////////////////////////////////////////////////////////////////////
  /**
   * @class IOWatcher
   * @brief Classe d'abstraction pour l'utilisation des IOWatchers
   *        Permet le monitoring d'evenements sur differents type d'objets (sockets, file de messages)
   *
   */
  //////////////////////////////////////////////////////////////////////////
  class IOWatcher : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

    private:
      typedef std::map<int, const void *> FileDescriptorMap;
      typedef std::map<int, const void *>::const_iterator FileDescriptorIter;
      typedef std::map<int, const void *>::iterator FileDescriptorIterNonConst;
      typedef std::pair<int, const void *> FileDescriptorPair;
      typedef std::vector<SIoItem> IoList;

    public:
      typedef IoList::const_iterator  const_iterator;

    private:
      struct SIoTimer
      {
        bool      isPeriodical;
        bool      isEnabled;
        bool      isImmediate;
        timeval_t value;

        //pour test si timer expire
        timeval_t triggerDate;

        SIoTimer();
        void activate(bool i_activate = true);
        bool hasTriggered(timeval_t& i_now);
        void configure(const timeval_t& i_timeout);
        void setTimeout(const timeval_t& i_timeout);
        void setPeriodical(const timeval_t& i_timeout);
        void start(const timeval_t& i_baseTime);
        void reset();
      };

      struct STimerPair
      {
        IoTimerId id;
        SIoTimer  timer;
        STimerPair(IoTimerId i_timerId, SIoTimer& i_timer):
          id(i_timerId),
          timer(i_timer){}
        STimerPair():
          id(0){}
      };

      typedef std::map<IoTimerId, SIoTimer> TimerMap;
      typedef std::pair<IoTimerId, SIoTimer> TimerMapPair;

      /*-------------------------------- MEMBERS ---------------------------------*/
    private:
      fd_set                  _readSet;
      fd_set                  _writeSet;
      FileDescriptorMap       _readMap;
      FileDescriptorMap       _writeMap;
      int                     _maxFdRd;
      int                     _maxFdWr;
      int                     _maxFd;
      IoList                  _selectedList;
      timeval_t               _timeout;
      timeval_t*              _pTimeout;
      TimerMap                _timerMap;
      IoTimerId               _nextAvailableTimerId;

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    public:
      IOWatcher();

      /*------------------------------- METHODS ----------------------------------*/
    private:
      inline void updateMaxFd() { _maxFd = (_maxFdRd > _maxFdWr) ? _maxFdRd : _maxFdWr; }
      void resetRead();
      void resetWrite();

      void addReadMonitoring(const int i_fileDescriptor, const void * i_ptr);
      void updateTimeout();

    public:
      void addReadMonitoring(const Queue * i_pQueue);
      void addReadMonitoring(const StreamSocket * i_pStreamSocket);
      void addReadMonitoring(const UdpSocket * i_pUdpSocket);
      void addReadMonitoring(const int * i_fd);

      void addWriteMonitoring(const StreamSocket * i_pStreamSocket);

      void removeWriteMonitoring(const StreamSocket * i_pStreamSocket);

      void removeReadMonitoring(const StreamSocket * i_pStreamSocket);

      IoTimerId createNewTimer();
      void setTimeout(IoTimerId i_id, const timeval_t &i_value, bool i_start = true);
      void setPeriodical(IoTimerId i_id, const timeval_t &i_value, bool i_start = true);
      void clearTimer(IoTimerId i_id);
      void stopTimer(IoTimerId i_id);
      void startTimer(IoTimerId i_id);
      void startTimer(SIoTimer& i_timer);
      bool isTimerRunning(IoTimerId i_id);

      /*
       * Attente qu'un des IO soit pret en lecture ou en ecriture
       * @param i_updateList : vrai pour remplir la liste des IO pret, faux sinon
       */
      void waitForIOReady(const bool i_updateList = true);

      inline const_iterator begin() const {return _selectedList.begin();}

      inline const_iterator end() const {return _selectedList.end();}


      void reset();
  };
}

#endif //__IOWatcher_h

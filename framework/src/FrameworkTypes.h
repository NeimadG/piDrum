

#ifndef __FrameworkTypes_h
#define __FrameworkTypes_h

#include <stdint.h>
#include <cstddef>     //pour size_t

namespace FWK
{
  typedef uint8_t   OriginatorId;    //Si modification, modifier ORIGINATOR_ID_UNDEF en correspondance
  typedef uint8_t   MessageType;     //Si modification, modifier MESSAGE_TYPE_UNDEF en correspondance
  typedef uint16_t  MessageId;
  typedef int       SocketId;
  typedef int8_t    ThreadPriority;

  enum EBlockingType
  {
    NON_BLOCKING,
    BLOCKING
  };

  enum EOpenType
  {
    CREATE,
    OPEN_EXISTING
  };

  enum EAccessType
  {
    RETRIEVE_ONLY,
    SEND_ONLY,
    SEND_RETRIEVE
  };

  enum EMsgPrio
  {
    PRIO_MEDIUM = 0,
    PRIO_HIGH,
    PRIO_VERY_HIGH,
    PRIO_ULTRA_HIGH,
    PRIO_SUPER_HIGH,
    PRIO_EXTREMELY_HIGH
  };

  enum EMsgType
  {
    MSG_TYPE_UNDEF,
    INDICATION,
    COMMAND,
    COMMAND_RESULT,
    GET,
    GET_RESPONSE,
  };
}
#endif //__FrameworkTypes_h

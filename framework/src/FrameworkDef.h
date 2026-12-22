
#ifndef __FrameworkDef_h
#define __FrameworkDef_h

#include <stdint.h>

#define QUEUE_NAME_MAX_LENGTH    20     //For maximum portability, name  should  include no more than 14 characters,
                                        //but this limit is not enforced

#define QUEUE_MESSAGE_SIZE_MAX    sizeof(void *)   // taille maximale d'un message en octet

#define IP_ADDR_MAX_LENGTH       15     // '255.255.255.255'

#define ORIGINATOR_ID_UNDEF      255

#define STATE_ID_NOT_APPLICABLE  0xFFFF

#define PORT_NOT_APPLICABLE      0

#define MODULE_ID_UNDEF          0xFF
#define MODULE_ID_NOT_APPLICABLE 0xFE
#define MODULE_ID_FRAMEWORK      0xFD

#define SIGNAL_FATAL_ERROR       SIGUSR2
#define SIGNAL_STOP_THREAD       SIGUSR1
#define SIGNAL_TIMER             SIGRTMIN

#define THREAD_PRIORITY_UNDEF   -1

#define TRACEMODNAME_MAX_LEN               8
#define TRACE_MESSAGE_ID                   16000
#define TRACE_MSG_SET_MODULE_NAME_ID       16001
#define TRACE_MSG_SET_UDP_OUTPUT_ID        16002
#define TRACE_MSG_SET_CONSOLE_OUTPUT_ID    16003

#define UNIX_SOCKET_NAME_LEN    32

#endif //__FrameworkDef_h

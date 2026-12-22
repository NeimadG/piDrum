
#ifndef __FWK_Error_h
#define __FWK_Error_h

#ifdef TU
#include <iostream>
#include <exception>
#include <cassert>
#include <cstdlib>        // pour exit()

#define FATAL_ERROR_NO_LOG() {exit(0);}

#define FATAL_ERROR(message) {std::cout << message << std::endl; exit(0);}

#define ASSERT_TRUE(condition) { assert(condition);}

#define ASSERT_FALSE(condition) { assert(!condition);}

#define ASSERT_NOT_NULL(pointer) { assert(pointer != NULL);}

#define ASSERT_EQUAL(left,right) { assert(left == right);}

#define ASSERT_NOT_EQUAL(left,right) { assert(left != right);}

namespace FWK
{
  class FatalErrorException : public std::exception {};
}
#else //TU

#include <unistd.h>       // getpid()
#include <signal.h>       // kill()
#include <exception>
#include  <iostream>
#include "FrameworkDef.h"

namespace FWK
{
  void print_stacktrace();

  class FatalErrorException : public std::exception {};
}

//#ifdef TARGET_LINUX


#define FATAL_ERROR_NO_LOG() {\
                               kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                               throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                             }

#define ASSERT_TRUE(condition) {\
                                 if(!condition) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr << __FILE__ << ":"<<__LINE__<< ": " << #condition << " is FALSE";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define ASSERT_FALSE(condition) {\
                                 if(condition) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr <<__FILE__ << ":"<<__LINE__<< ": " << #condition << " is TRUE";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define ASSERT_NULL(pointer) {\
                                 if(pointer != NULL) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr <<__FILE__ << ":"<<__LINE__<< ": " << #pointer << " is NULL";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define ASSERT_NOT_NULL(pointer) {\
                                 if(pointer == NULL) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr <<__FILE__ << ":"<<__LINE__<< ": " << #pointer << " is NULL";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define ASSERT_EQUAL(left,right) {\
                                 if(left != right) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr <<__FILE__ << ":"<<__LINE__<< ": " << #left << "(" << left << ") != "<< #right <<"("<< right <<")";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define ASSERT_NOT_EQUAL(left,right) {\
                                 if(left == right) {\
                                   FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                                   std::cerr <<__FILE__ << ":"<<__LINE__<< ": " << #left << "(" << left << ") == "<< #right <<"("<< right <<")";  /* log CRITIC */\
                                   kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                                   throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                                 } \
                               }

#define FATAL_ERROR(message) {\
                               FWK::print_stacktrace();                               /* affichage de la stacktrace */\
                               std::cerr << __FILE__ << ":"<<__LINE__<< ": " << message;  /* log CRITIC */\
                               kill(getpid(), SIGNAL_FATAL_ERROR);                    /* emission du signal SIGNAL_FATAL_ERROR pour demander a l'application de se terminer */ \
                               throw FWK::FatalErrorException();                      /* levee d'une exception pour terminer le thread sur lequel le FATAL_ERROR a eu lieu */\
                             }
#define LOGERR(message) std::cerr << __FILE__ << ":"<<__LINE__<< ": " << message;

//#endif
#endif //TU
#endif //__FWK_Error_h

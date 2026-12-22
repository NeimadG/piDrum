
#ifndef __Queue_h
#define __Queue_h

/*-------------------------------INCLUDES--------------------------------*/
//#ifdef TARGET_LINUX
# include "mqueue.h"
//#else
//# include "mq.h"
//endif
#include "FrameworkTypes.h"   //pour EAccessType, EOpenType...
#include "FrameworkDef.h"     //pour QUEUE_NAME_MAX_LENGTH
#include "NonCopyable.h"
#include <memory>  //pour std::auto_ptr
/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  class Message;

  //////////////////////////////////////////////////////////////////////////
  /**
   * @class Queue
   * @brief Classe d'abstraction pour l'utilisation des queues
   *        On se base sur la bibliotheque POSIX (mq_open...)
   */
  //////////////////////////////////////////////////////////////////////////
  class Queue : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

      /*-------------------------------- MEMBERS ---------------------------------*/
    protected:
      mqd_t            _descriptor;                      // file descriptor
      mq_attr          _attributes;                      // attributs de la file de messages (taille max de messages, nombre max de messages...)
      EAccessType      _accessType;                      // lecture seule/ecriture seule
      EOpenType        _openType;                        // creation de la file de message ou ouverture d'une file de message existente
      EBlockingType    _blockingType;                    // bloquant/non bloquant
      char             _name[QUEUE_NAME_MAX_LENGTH + 1]; // nom de la file message

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    protected:
      Queue(const char *         i_pName,
            const EBlockingType  i_blockingType,
            const EAccessType    i_accessType,
            const EOpenType      i_openType,
            const uint32_t       i_maxMessage,
            const uint32_t       i_maxMessageSize);

    public:
      virtual ~Queue();

      /*------------------------------- METHODS ----------------------------------*/
    protected:
      size_t _retrieve(char * io_pBuffer, unsigned int i_bufferSize) const;
      void _open();

    public:
      /* recuperation d'un message sur la file (appel bloquant) */
      std::auto_ptr<Message> retrieve() const;

      /*
       * Envoi d'un message sur la file
       * @param i_pMessage, message a envoyer
       * @param i_priority, priorite du message
       *                    (le message de plus haute priorite sera le premier a etre depile)
       * @return vrai si le message a pu etre envoye, faux sinon (file pleine)
       * */
      bool send(const Message * i_pMessage, EMsgPrio i_priority = PRIO_MEDIUM) const;

      inline int getId() const {return static_cast<int> (_descriptor);}

      inline const char * getName() const {return _name;}
  };
}

#endif //__Queue_h

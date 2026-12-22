
#ifndef __StreamSocket_h
#define __StreamSocket_h

/*-------------------------------INCLUDES--------------------------------*/
#include "NonCopyable.h"
#include "FrameworkTypes.h"  //pour SocketId
/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  //////////////////////////////////////////////////////////////////////////
  /**
   * @class StreamSocket
   * @brief Classe d'abstraction pour l'utilisation des StreamSockets
   */
  //////////////////////////////////////////////////////////////////////////
  class StreamSocket : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/
  public:
      enum EBufferId
      {
        RCV_BUFFER,
        SND_BUFFER,
      };

      /*-------------------------------- MEMBERS ---------------------------------*/
    protected:
      SocketId    _id;      // id de la socket

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    protected:
      /* seules les classes meres sont autorisees a construire une StreamSocket */
      StreamSocket();
      StreamSocket(SocketId iId);

    public:
      virtual ~StreamSocket();

      /*------------------------------- METHODS ----------------------------------*/
    public:
      /* envoi de donnees sur la socket
       *
       * @param i_pBuffer     : pointeur vers le buffer a envoyer
       * @param i_len         : la longueur des donnees a envoyer
       * @param io_pWriteSize : pointeur vers un entier indiquant le nombre d'octets ecrits (utile en mode non bloquant)
       * @return vrai si les donnees ont pu etre envoyes faux sinon
       *
       * */
      bool send(const char * i_pBuffer, unsigned int i_len, unsigned int * io_pWriteSize = NULL) const;

      /* envoi de donnees sur la socket avec timeout
       *
       * @param i_pBuffer     : pointeur vers le buffer a envoyer
       * @param i_len         : la longueur des donnees a envoyer
       * @param io_pWriteSize : pointeur vers un entier indiquant le nombre d'octets ecrits (utile en mode non bloquant)
       * @return vrai si les donnees ont pu etre envoyes faux sinon
       *
       * */
      bool send(unsigned int i_timeout, const char * i_pBuffer, unsigned int i_len, unsigned int * io_pWriteSize = NULL) const;
      /*
       * recuperation de donnees sur la socket
       * @param  i_timeout en ms
       * @param  io_pBuffer    : pointeur vers le buffer de reception
       * @param  i_bufferSize  : taille du buffer de reception
       * @return  nombres d'octets recus
       * */
      int recv(char * io_pBuffer, unsigned int i_bufferSize) const;
      /* recuperation d'un nombre d'octets donne sur la socket (appel bloquant)
       * @param  io_pBuffer  : pointeur vers le buffer de reception
       * @param  i_len       : nombre d'octets a attendre
       * @return  true : tous les octets demandes ont etes recus, false sinon (deconnexion socket)
       */
      bool recvAll(char * io_pBuffer, unsigned int i_len) const ;

      /* verifie s'il y a des donnees en reception sur la socket*/
      unsigned int getDataLen() const;
      inline bool hasData() const { return getDataLen() != 0; }

      /* vide les donnees de la socket
       * @return le nombre de donnees supprimees de la socket
       * */
      unsigned int flush()const;

      void setBlockingMode(bool i_modeBlocking) const ;
      bool isBlockingMode() const ;

      int setBufferSize(EBufferId i_buffer, int i_size) const ;
      int getBufferSize(EBufferId i_buffer) const;

      inline SocketId getId()const {return _id;}
  };
}

#endif //__StreamSocket_h

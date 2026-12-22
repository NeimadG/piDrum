

#ifndef __UdpSocket_h
#define __UdpSocket_h

/*-------------------------------INCLUDES--------------------------------*/
#include "NonCopyable.h"
#include "FrameworkTypes.h"  //pour SocketId
#include "FrameworkDef.h"  //pour IP_ADDR_MAX_LENGTH
#include <arpa/inet.h>  //pour htonl(), hotns()...
/*-------------------------------DECLARATION--------------------------------*/

namespace FWK
{
  //////////////////////////////////////////////////////////////////////////
  /**
   * @class UdpSocket
   * @brief Classe d'abstraction pour l'utilisation des UdpSockets
   */
  //////////////////////////////////////////////////////////////////////////
  class UdpSocket : private NonCopyable
  {
      /*--------------------------------- TYPES ----------------------------------*/

      /*-------------------------------- MEMBERS ---------------------------------*/
    protected:
      SocketId           _id;      // id de la socket
      struct sockaddr_in _sockaddr_in;

      /*--------------------- CONSTRUCTORS/DESTRUCTORS ---------------------------*/
    public:
      UdpSocket();
      UdpSocket(const uint16_t i_bindPort);
      ~UdpSocket();

      /*------------------------------- METHODS ----------------------------------*/
    private:
      void _create();

    public:
      bool bind(const uint16_t i_port) const;
      bool connectTo(const char* i_pIp, const uint16_t i_port) const;

      void setBlockingMode(bool i_modeBlocking) const ;
      bool isBlockingMode() const ;

      //Fonctions en mode "connecte"
      bool send(const char * i_pBuffer, unsigned int i_bufferSize) const;
      uint32_t recv(char * io_pBuffer, unsigned int i_bufferSize) const;

      //Fonctions en mode "non-connecte"
      bool sendTo(const char * i_pBuffer, unsigned int i_bufferSize, const char* i_pIpAddr, uint16_t i_port);
      uint32_t recvFrom(char * io_pBuffer, unsigned int i_bufferSize, char* o_pIpAddr, uint16_t& o_port);

      inline SocketId getId()const {return _id;}
  };
}

#endif //__UdpSocket_h

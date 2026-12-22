

#include "UdpSocket.h"
#include "Error.h"
#include <stdint.h>

#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <string.h>

namespace FWK
{
  UdpSocket::UdpSocket():_id(-1)
  {
    memset((char *) &_sockaddr_in, 0, sizeof(_sockaddr_in));

    _create();
  }


  UdpSocket::UdpSocket(const uint16_t i_bindPort)
  {
    memset((char *) &_sockaddr_in, 0, sizeof(_sockaddr_in));

    _create();

    if(!bind(i_bindPort))
    {
      FATAL_ERROR("could not bind to port "<<i_bindPort);
    }
  }

  UdpSocket::~UdpSocket()
  {
    if(_id != -1)
    {
      close(_id);
      _id = -1;
    }
  }

  void UdpSocket::_create()
  {
    _id = static_cast<SocketId>(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));

    if(_id == -1)
    {
      switch(errno)
      {
        case EACCES:          FATAL_ERROR("socket [EACCES]");         break;
        case EAFNOSUPPORT:    FATAL_ERROR("socket [EAFNOSUPPORT]");   break;
        case EINVAL:          FATAL_ERROR("socket [EINVAL]");         break;
        case EMFILE:          FATAL_ERROR("socket [EMFILE]");         break;
        case ENOBUFS:         FATAL_ERROR("socket [ENOBUFS]");        break;
        case ENOMEM:          FATAL_ERROR("socket [ENOMEM]");         break;
        case EPROTONOSUPPORT: FATAL_ERROR("socket [EPROTONOSUPPORT]");break;
        default:              FATAL_ERROR("socket " << errno);        break;
      }
    }
  }
  bool UdpSocket::bind(const uint16_t i_port) const
  {
    bool success = false;

    struct sockaddr_in si;
    memset((char *) &si, 0, sizeof(si));
    si.sin_family = AF_INET;
    si.sin_port = htons(i_port);
    si.sin_addr.s_addr = htonl(INADDR_ANY);


    if(::bind(_id, (sockaddr *) &si, sizeof(si)) == -1)
    {
      switch(errno)
      {
        case EADDRINUSE:
          /* l'adresse est en cours d'utilisation, ce n'est pas une erreur fatale*/
          break;
        case EACCES:        FATAL_ERROR("bind [EACCES]");       break;
        case EADDRNOTAVAIL: FATAL_ERROR("bind [EADDRNOTAVAIL]");break;
        case EBADF:         FATAL_ERROR("bind [EBADF]");        break;
        case EINVAL:        FATAL_ERROR("bind [EINVAL]");       break;
        case ENOTSOCK:      FATAL_ERROR("bind [ENOTSOCK]");     break;
        case EFAULT:        FATAL_ERROR("bind [EFAULT]");       break;
        case ELOOP:         FATAL_ERROR("bind [ELOOP]");        break;
        case ENAMETOOLONG:  FATAL_ERROR("bind [ENAMETOOLONG]"); break;
        case ENOENT:        FATAL_ERROR("bind [ENOENT]");       break;
        case ENOMEM:        FATAL_ERROR("bind [ENOMEM]");       break;
        case ENOTDIR:       FATAL_ERROR("bind [ENOTDIR]");      break;
        case EROFS:         FATAL_ERROR("bind [EROFS]");        break;
        default:            FATAL_ERROR("bind " << errno);      break;
      }
    }
    else
    {
      success = true;
    }

    return success;
  }

  bool UdpSocket::connectTo(const char* i_pIp, const uint16_t i_port) const
  {
    bool success = false;

    if(strlen(i_pIp) > IP_ADDR_MAX_LENGTH)
    {
      FATAL_ERROR("Ip adress too long : " << i_pIp );
    }

    struct sockaddr_in si;
    memset((char *) &si, 0, sizeof(si));
    si.sin_family = AF_INET;
    si.sin_port = htons(i_port);
    inet_aton(i_pIp, &si.sin_addr);

    if(::connect(_id, (struct sockaddr*) &si, sizeof(si)) == -1)
    {
      switch(errno)
      {
        case ENETUNREACH:
        case ECONNREFUSED:
          /* pas de serveur en attente de connexion ou pas de connexion reseau */
        case ETIMEDOUT:
          //pas de reponse
          break;
        case EISCONN:
          //La socket est deja connectee
          success = true;
          break;
        case EACCES:        FATAL_ERROR("connect [EACCES]");       break;
        case EPERM:         FATAL_ERROR("connect [EPERM]");        break;
        case EADDRINUSE:    FATAL_ERROR("connect [EADDRINUSE]");   break;
        case EAFNOSUPPORT:  FATAL_ERROR("connect [EAFNOSUPPORT]"); break;
        case EAGAIN:        FATAL_ERROR("connect [EAGAIN]");       break;
        case EALREADY:      FATAL_ERROR("connect [EALREADY]");     break;
        case EBADF:         FATAL_ERROR("connect [EBADF]");        break;
        case EFAULT:        FATAL_ERROR("connect [EFAULT]");       break;
        case EINPROGRESS:   FATAL_ERROR("connect [EINPROGRESS]");  break;
        case ENOTSOCK:      FATAL_ERROR("connect [ENOTSOCK]");     break;
        default:            FATAL_ERROR("connect " << errno);      break;
      }
    }
    else
    {
      success = true;
    }

    return success;
  }

  void UdpSocket::setBlockingMode(bool i_modeBlocking) const
  {
    int flags;

    //recuperer les flags courants pour la socket
    flags = fcntl(_id, F_GETFL, 0);
    if (flags == -1)
    {
      switch(errno)
      {
        case EACCES  : FATAL_ERROR("fcntl : [EACCES]" ); break;
        case EBADF   : FATAL_ERROR("fcntl : [EBADF]"  ); break;
        case EAGAIN  : FATAL_ERROR("fcntl : [EAGAIN]" ); break;
        case EDEADLK : FATAL_ERROR("fcntl : [EDEADLK]"); break;
        case EFAULT  : FATAL_ERROR("fcntl : [EFAULT]" ); break;
        case EINTR   : FATAL_ERROR("fcntl : [EINTR]"  ); break;
        case EINVAL  : FATAL_ERROR("fcntl : [EINVAL]" ); break;
        case EMFILE  : FATAL_ERROR("fcntl : [EMFILE]" ); break;
        case ENOLCK  : FATAL_ERROR("fcntl : [ENOLCK]" ); break;
        case EPERM   : FATAL_ERROR("fcntl : [EPERM]"  ); break;
        default      : FATAL_ERROR("fcntl : " << errno); break;
      }
    }

    //retirer ou ajouter le flag O_NONBLOCK
    if(i_modeBlocking == true)
    {
      flags &= ~O_NONBLOCK;
    }
    else
    {
      flags |= O_NONBLOCK;
    }

    //appliquer le flag
    flags = fcntl(_id, F_SETFL, flags);

    if (flags == -1)
    {
      switch(errno)
      {
        case EACCES  : FATAL_ERROR("fcntl : [EACCES]" ); break;
        case EBADF   : FATAL_ERROR("fcntl : [EBADF]"  ); break;
        case EAGAIN  : FATAL_ERROR("fcntl : [EAGAIN]" ); break;
        case EDEADLK : FATAL_ERROR("fcntl : [EDEADLK]"); break;
        case EFAULT  : FATAL_ERROR("fcntl : [EFAULT]" ); break;
        case EINTR   : FATAL_ERROR("fcntl : [EINTR]"  ); break;
        case EINVAL  : FATAL_ERROR("fcntl : [EINVAL]" ); break;
        case EMFILE  : FATAL_ERROR("fcntl : [EMFILE]" ); break;
        case ENOLCK  : FATAL_ERROR("fcntl : [ENOLCK]" ); break;
        case EPERM   : FATAL_ERROR("fcntl : [EPERM]"  ); break;
        default      : FATAL_ERROR("fcntl : " << errno); break;
      }
    }
  }

  bool UdpSocket::isBlockingMode() const
  {
    return (fcntl(_id, F_GETFL, 0) & O_NONBLOCK) == 0;
  }

  bool UdpSocket::send(const char * i_pBuffer, unsigned int i_bufferSize) const
  {
    bool success = false;
    const int sentSize = ::send(_id, i_pBuffer, i_bufferSize, 0);
    if(sentSize == -1)
    {
      switch(errno)
      {
        case EINTR:
          // envoi interrompu, on re-eassaye
          success = send(i_pBuffer,i_bufferSize);
          break;
        case EPIPE:
        case EISCONN:
        case ENOTCONN:
        case ECONNRESET:
        case ECONNREFUSED:
        case EDESTADDRREQ:
          // rien a faire
          break;
        case EAGAIN:
          if(isBlockingMode() == true)
          {
            FATAL_ERROR("send [EAGAIN]");
          }
          break;
#if EWOULDBLOCK != EAGAIN
        case EWOULDBLOCK:
          if(isBlockingMode() == true)
          {
            FATAL_ERROR("send [EWOULDBLOCK]");
          }
          break;
#endif
        case EACCES:      FATAL_ERROR("send [EACCES]");     break;
        case EBADF:       FATAL_ERROR("send [EBADF]");      break;
        case EFAULT:      FATAL_ERROR("send [EFAULT]");     break;
        case EINVAL:      FATAL_ERROR("send [EINVAL]");     break;
        case EMSGSIZE:    FATAL_ERROR("send [EMSGSIZE]");   break;
        case ENOBUFS:     FATAL_ERROR("send [ENOBUFS]");    break;
        case ENOMEM:      FATAL_ERROR("send [ENOMEM]");     break;
        case ENOTSOCK:    FATAL_ERROR("send [ENOTSOCK]");   break;
        case EOPNOTSUPP:  FATAL_ERROR("send [EOPNOTSUPP]"); break;
        default:          FATAL_ERROR("send " << errno);    break;
      }
    }
    else if((unsigned int)sentSize == i_bufferSize)
    {
      success = true;
    }
    return success;
  }

  uint32_t UdpSocket::recv(char * io_pBuffer, unsigned int i_bufferSize) const
  {
    int bytesCount = ::recv(_id, io_pBuffer, i_bufferSize, 0);
    if(bytesCount < 0)
    {
      bytesCount = 0;
      switch(errno)
      {
        case EINTR:
          // envoi interrompu, on retourne 0
          break;
        case ECONNRESET:
        case ENOTCONN:
        case ECONNREFUSED:
          // la socket n'est pas/plus connectee, on retourne 0
          break;
        case EAGAIN:
          // la socket est non bloquante. pas de donnees
          break;
        case EBADF:       FATAL_ERROR("recv [EBADF]");        break;
        case EFAULT:      FATAL_ERROR("recv [EFAULT]");       break;
        case EINVAL:      FATAL_ERROR("recv [EINVAL]");       break;
        case ENOMEM:      FATAL_ERROR("recv [ENOMEM]");       break;
        case ENOTSOCK:    FATAL_ERROR("recv [ENOTSOCK]");     break;
        default:          FATAL_ERROR("recv " << errno);      break;
      }
    }
    return bytesCount;
  }

  bool UdpSocket::sendTo(const char * i_pBuffer, unsigned int i_bufferSize, const char* i_pIpAddr, uint16_t i_port)
  {
    bool sendOk = true;

    if(strlen(i_pIpAddr) > IP_ADDR_MAX_LENGTH)
    {
      FATAL_ERROR("Ip adress too long : " << i_pIpAddr );
    }

    memset((char *) &_sockaddr_in, 0, sizeof(_sockaddr_in));
    _sockaddr_in.sin_family = AF_INET;
    _sockaddr_in.sin_port = htons(i_port);
    inet_aton(i_pIpAddr, &_sockaddr_in.sin_addr);

    if(sendto(_id, i_pBuffer, i_bufferSize, 0, reinterpret_cast<const struct sockaddr*>(&_sockaddr_in), sizeof(_sockaddr_in)) == -1)
    {
      sendOk = false;
    }

    return sendOk;
  }

  uint32_t UdpSocket::recvFrom(char * io_pBuffer, unsigned int i_bufferSize, char* o_pIpAddr, uint16_t& o_port)
  {
    socklen_t slen = sizeof(_sockaddr_in);
    int32_t msgLen = recvfrom(_id, io_pBuffer, i_bufferSize, 0, reinterpret_cast<struct sockaddr*>(&_sockaddr_in), &slen);
    if( msgLen == -1)
    {
      msgLen = 0;
      o_pIpAddr[0] = '\0';
      o_port = 0;
    }
    else
    {
      strcpy(o_pIpAddr, inet_ntoa(_sockaddr_in.sin_addr));
      o_port = ntohs(_sockaddr_in.sin_port);
    }

    return static_cast<uint32_t>(msgLen);
  }
}

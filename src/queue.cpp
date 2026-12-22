
#include "queue.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define Q_DEFAULT_PRIORITY 5

mqd_t openQueue(const char* i_name, uint32_t i_maxMsg, uint32_t i_accessType, uint32_t i_maxMsgSize)
{
  mqd_t            _descriptor;
  mq_attr          _attributes;

  _attributes.mq_flags   = 0;
  _attributes.mq_maxmsg  = i_maxMsg;
  _attributes.mq_msgsize = i_maxMsgSize;
  _attributes.mq_curmsgs = 0;

  uint32_t flags = O_CREAT | i_accessType ;

  _descriptor = mq_open(i_name, flags,
                          (S_IRWXU | S_IRWXG | S_IRWXO), //(S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP),
                          &_attributes);

  if(_descriptor == ((mqd_t) -1))
  {
    switch (errno)
    {
      case EACCES:        printf("mq_open [EACCES]\n");          break;
      case EINVAL:        printf("mq_open [EINVAL] %s\n", i_name); break;
      case EMFILE:        printf("mq_open [EMFILE]\n");          break;
      case ENAMETOOLONG:  printf("mq_open [ENAMETOOLONG]\n");    break;
      case ENOENT:        printf("mq_open [ENOENT]\n");          break;
      case ENOMEM:        printf("mq_open [ENOMEM]\n");          break;
      case ENOSPC:        printf("mq_open [ENOSPC]\n");          break;
      case EEXIST:        printf("mq_open [EEXIST]\n");          break;
      default:
        perror("mq_open");
        break;
    }

    exit(1);
  }


  //si creation RDONLY, purger la file
  if(i_accessType == O_RDONLY)
  {
    bool done = false;
    while(!done)
    {
      struct mq_attr attr;
      int res = mq_getattr(_descriptor, &attr);
      if(res == -1)
      {
        exit(6);
      }
      else
      {
        if(attr.mq_curmsgs == 0)
        {
          done = true;
        }
        else
        {
          char buf[attr.mq_msgsize];
          mq_receive(_descriptor, buf, attr.mq_msgsize, NULL);
        }
      }
    }
  }
  return _descriptor;
}

bool isEmpty(mqd_t i_fd)
{
  struct mq_attr attr;
  bool isQueueEmpty = false;
  int res = mq_getattr(i_fd, &attr);
  if(res == -1)
  {
    exit(7);
  }
  else
  {
    if(attr.mq_curmsgs == 0)
    {
      isQueueEmpty = true;
    }
  }
  return isQueueEmpty;
}


bool qretrieve(mqd_t i_qDesc, char* i_pBuffer, size_t i_size)
{
  ssize_t size = mq_receive(i_qDesc, i_pBuffer, i_size, NULL);

  bool success = true;
  if(size == -1)
  {
    success   = false;
    bool quit = false;
    switch (errno)
    {
      case EINTR:
      case EAGAIN:
        /* l'appel a ete interrompu on retourne 0 */
        size = 0;
        break;
      case EBADF:     printf("mq_receive [EBADF]\n");     quit = true;  break;
      case EINVAL:    printf("mq_receive [EINVAL]\n");    quit = true;  break;
      case EMSGSIZE:  printf("mq_receive [EMSGSIZE]\n");  quit = true;  break;
      case ETIMEDOUT: printf("mq_receive [ETIMEDOUT]\n"); quit = true;  break;
      default:        printf("mq_receive %d\n", errno);   quit = true;  break;
    }
    if(quit) exit(2);
  }

  return success;
}

bool qretrieve(mqd_t i_qDesc, QMessage& o_message)
{
  return qretrieve(i_qDesc, reinterpret_cast<char*>(&o_message), Q_MAX_MSG_SIZE);
}

bool qsendSimple(mqd_t i_qDesc, uint32_t id)
{
  QMessage msg;
  memset(&msg, 0, sizeof(msg));
  msg.id = id;
  return qsend(i_qDesc, msg);
}


bool qsend(mqd_t i_qDesc, const char* i_pBuffer, size_t i_size)
{
  bool sent = false;

  if(mq_send(i_qDesc, i_pBuffer, i_size, Q_DEFAULT_PRIORITY) == -1)
  {
    bool quit = false;
    switch (errno)
    {
      case EINTR:
        //L'appel a ete interrompu par un signal
        //On essaye de renvoyer le buffer
        qsend(i_qDesc, i_pBuffer, i_size);
        break;
      case EAGAIN:
        //La file est pleine on ne fait rien
        break;
      case EBADF:     printf("mq_send [EBADF]\n");     quit = true; break;
      case EMSGSIZE:  printf("mq_send [EMSGSIZE]\n");  quit = true; break;
      case EINVAL:    printf("mq_send [EINVAL]\n");    quit = true; break;
      case ETIMEDOUT: printf("mq_send [ETIMEDOUT]\n"); quit = true; break;
      default:        printf("mq_send %d\n", errno);   quit = true; break;
    }

    if(quit) exit(3);
  }
  else
  {
    sent = true;
  }
  return sent;
}

bool qsend(mqd_t i_qDesc, const QMessage& i_message)
{
  return qsend(i_qDesc, reinterpret_cast<const char*>(&i_message), sizeof(QMessage));
}

int closeQueue(mqd_t i_qDesc)
{
  return mq_close(i_qDesc);
}

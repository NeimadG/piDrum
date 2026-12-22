#ifndef __QUEUE_H_
#define __QUEUE_H_

#include <stdint.h>
#include <mqueue.h>
#include "defs.h"

#define Q_MAX_MSG 9


union uType
{
    void*         pData;
    unsigned int  ui;
    unsigned long ul;
    int           i;
    long          l;
    float         f;
};

struct QMessage
{
    uint32_t id;
    uType u;
    uType u2;
    //uType u3;
};

#define Q_MAX_MSG_SIZE (sizeof(QMessage))

mqd_t openQueue(const char* i_name, uint32_t i_maxMsg, uint32_t i_accessType, uint32_t i_maxMsgSize);
bool qretrieve(mqd_t i_qDesc, QMessage& o_message);
bool qretrieve(mqd_t i_qDesc, char* i_pBuffer, size_t i_size);
bool qsend(mqd_t i_qDesc, const QMessage& i_message);
bool qsend(mqd_t i_qDesc, const char* i_pBuffer, size_t i_size);
bool qsendSimple(mqd_t i_qDesc, uint32_t id);
bool isEmpty(mqd_t i_fd);
int closeQueue(mqd_t i_fd);
#endif

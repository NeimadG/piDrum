
// midiprobe.cpp
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <iomanip>      // std::setfill, std::setw
#include <cstdlib>
#include "midi.h"
#include <sys/time.h>
#include <time.h>
#include "utils.h"
#include "defs.h"
#include "sndDefs.h"
#include <stdarg.h>
#include <string.h>
#include <fstream>
#include "recCfg.h"
#include <sstream>

#ifdef BUILD_SIMU
# include "UNO/clientTCP.hpp"
#include <memory> // Pour std::unique_ptr
std::unique_ptr<TcpClient> g_tcpClientMidi;



int openUartMidi(const char* i_portName, uint32_t i_bitrate)
{
  g_tcpClientMidi.reset(new TcpClient("127.0.0.1", 5001));
  return g_tcpClientMidi->getSerialFd();
}


int readUartMidiByte(int i_fd, unsigned char* o_byte)
{
  return g_tcpClientMidi->read(o_byte, 1);
}



#endif

#ifdef TIMESTAMP_SERIAL_BYTES
#define MQ_MIDI_MSG_SIZE (sizeof(char) + sizeof(struct timeval))
#else
#define MQ_MIDI_MSG_SIZE (sizeof(char))
#endif


///////////////////////////////////////////////////////////////////////////

#ifdef USE_USB_MIDI_IF
static snd_rawmidi_t* midiin = NULL;

int openUsbMidi()
{
  int status = snd_rawmidi_open(&midiin, NULL, "hw:1,0,0", SND_RAWMIDI_SYNC |  SND_RAWMIDI_NONBLOCK);
  if (status < 0)
  {
    errormessage("Problem opening MIDI input: %s", snd_strerror(status));
    midiin = NULL;
  }
  return status;
}

int readUsbMidiByte(unsigned char* o_byte)
{
  int status = -1;

  if(midiin != NULL)
  {
    status = snd_rawmidi_read(midiin, o_byte, 1);
    if(status == -EAGAIN)
    {
      //rien a faire
      status = -1;
    }
    else if(status < 0)
    {
      printf("ERREUR lecture MIDI : %d (%s)\n", status, snd_strerror(status));
      status = -1;
    }
    else
    {
      status = 0;
    }
  }

  return status;
}


#else


#ifndef BUILD_SIMU
//int midiUartFd    = -1;
//mqd_t midiRdQueue = -1;
int openUartMidi(const char* i_portName, uint32_t i_bitrate)
{
  //non bloquant
  int uartFd = open(i_portName, O_RDWR | O_NOCTTY | O_NONBLOCK | O_NDELAY );

  //bloquant
//  int uartFd = open(i_portName, O_RDWR | O_NOCTTY);

  if (uartFd == -1)
  {
    //ERROR - CAN'T OPEN SERIAL PORT
    printf("Error - Unable to open UART.  Ensure it is not in use by another application\n");
  }
  else
  {
    //CONFIGURE THE UART
    //The flags (defined in /usr/include/termios.h - see http://pubs.opengroup.org/onlinepubs/007908799/xsh/termios.h.html):
    //  Baud rate:- B1200, B2400, B4800, B9600, B19200, B38400, B57600, B115200, B230400, B460800, B500000, B576000, B921600, B1000000, B1152000, B1500000, B2000000, B2500000, B3000000, B3500000, B4000000
    //  CSIZE:- CS5, CS6, CS7, CS8
    //  CLOCAL - Ignore modem status lines
    //  CREAD - Enable receiver
    //  IGNPAR = Ignore characters with parity errors
    //  ICRNL - Map CR to NL on input (Use for ASCII comms where you want to auto correct end of line characters - don't use for bianry comms!)
    //  PARENB - Parity enable
    //  PARODD - Odd parity (else even)
    struct termios options;
    tcgetattr(uartFd, &options);
    //options.c_cflag = B38400 | CS8 | CLOCAL | CREAD;   //<Set baud rate
    options.c_cflag = i_bitrate | CS8 | CLOCAL | CREAD;   //<Set baud rate
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;

//    //lecture bloquante en attente d'un octet
//    options.c_cc[VMIN]     = 1;
//    options.c_cc[VTIME]    = 0;

    //lecture completement non bloquante
    options.c_cc[VMIN]     = 0;
    options.c_cc[VTIME]    = 0;

    tcflush(uartFd, TCIFLUSH);
    tcsetattr(uartFd, TCSANOW, &options);
//
//
//    midiRdQueue = openQueue(Q_UART_MIDI_NAME, Q_MIDI_MAX_MSG, O_RDONLY, MQ_MIDI_MSG_SIZE);
//    if(midiRdQueue == -1)
//    {
//      printf("ERREUR : impossible d'ouvrir la file MIDI en lecture\n");
//    }
  }

  return uartFd;
}


int readUartMidiByte(int i_fd, unsigned char* o_byte)
{
  int status = -1;

  if (i_fd != -1)
  {
    /*int bytesWaiting = 1;
    while(bytesWaiting != 0)
    {
      int rx_length = read(i_fd, o_byte, 1);
      if (rx_length < 0)
      {
        printf("Erreur lecture UART MIDI. Code : %d\n", rx_length);
        bytesWaiting = 0;
      }
      else if (rx_length != 0)
      {
        bytesWaiting -= rx_length;
        printf("Lu %d 0x%02X\n",rx_length, (int) *o_byte);
      }
    }
    status = 0;*/

    status = read(i_fd, o_byte, 1);
    if(status == -1)
    {
      status = 0;
    }
  }

  return status;
}

#endif


#endif
//
//ERawMidiStep rawMidiStep  = RM_WAITING_COMMAND;
//static SMidiBuffer midiBuffer;
//int remainingMidiBytes;
//
////donnees pour le mode RUNNING
//int remainingMidiBytesRUNNING;
//ERawMidiStep previousMidiStep  = rawMidiStep;
//unsigned int midiNBytesPrev = 0;


/*
unsigned char* rawMidiRead(int& o_byteCount)
{
  unsigned char* outBuffer = NULL;
  int status;
  unsigned char buffer[1];
  o_byteCount = 0;
  if(midiin != NULL)
  {
    status = snd_rawmidi_read(midiin, buffer, 1);
    if(status == -EAGAIN)
    {
      //rien a faire
    }
    else if(status < 0)
    {
      printf("ERREUR lecture MIDI : %d (%s)\n", status, snd_strerror(status));
    }
    else
    {
      switch(rawMidiStep)
      {
        case RM_WAITING_COMMAND:
          midiBuffer.bytes = 0;
          //si on a un octet de commande, attendre la fin du message
          if((buffer[0] & 0x80) != 0)
          {
            midiBuffer.bytes     = 1;
            midiBuffer.buffer[0] = buffer[0];

            if((midiBuffer.buffer[0] >= 0x80 && midiBuffer.buffer[0] < 0xC0) || (midiBuffer.buffer[0] & 0xF0) == 0xE0)
            {
              remainingMidiBytes = 2;
              rawMidiStep        = RM_RECEIVING;
            }
            else if(midiBuffer.buffer[0] >= 0xC0 && midiBuffer.buffer[0] < 0xE0)
            {
              remainingMidiBytes = 1;
              rawMidiStep        = RM_RECEIVING;
            }
            else
            {
              switch(midiBuffer.buffer[0])
              {
                case 0xF6:
                case 0xF8:
                case 0xFA:
                case 0xFB:
                case 0xFC:
                case 0xFE:
                case 0xFF:
                  remainingMidiBytes = 0;
                  o_byteCount        = 1;
                  outBuffer          = midiBuffer.buffer;
                  rawMidiStep        = RM_WAITING_COMMAND;
                  break;

                case 0xF1:
                case 0xF3:
                  remainingMidiBytes = 1;
                  rawMidiStep        = RM_RECEIVING;
                  break;

                case 0xF2:
                  remainingMidiBytes = 2;
                  rawMidiStep        = RM_RECEIVING;
                  break;

                case 0xF0:
                  remainingMidiBytes = 0;
                  rawMidiStep        = RM_WAITING_EOX;
                  break;

                default:
                  printf("ERREUR lecture MIDI : mot de commande inconnu : 0x%02X\n", buffer[0]);
                  rawMidiStep = RM_WAITING_COMMAND;
                  break;
              }
            }
          }
          //on aurait du avoir un octet de commande
          else
          {
            printf("ERREUR lecture MIDI : mot de commande attendu, recu 0x%02X\n", buffer[0]);
          }


          break;

        case RM_WAITING_EOX:
          //on s'attend a une commande 0xF7 (EOX) ou une donnee
          if((buffer[0] & 0x80) != 0)
          {
            //EOX
            if(buffer[0] == 0xF7)
            {
              if(midiBuffer.bytes < MAX_MIDI_BYTES)
              {
                midiBuffer.buffer[midiBuffer.bytes] = buffer[0];
                midiBuffer.bytes++;
              }
              o_byteCount = midiBuffer.bytes;
              outBuffer   = midiBuffer.buffer;
            }
            else
            {
              printf("ERREUR lecture MIDI : mot de commande EOX attendu, recu 0x%02X\n", buffer[0]);
            }
            remainingMidiBytes = 0;
            rawMidiStep        = RM_WAITING_COMMAND;
          }
          else
          {
            if(midiBuffer.bytes < MAX_MIDI_BYTES)
            {
              midiBuffer.buffer[midiBuffer.bytes] = buffer[0];
              midiBuffer.bytes++;
            }
          }
          break;

        case RM_RECEIVING:
          if(midiBuffer.bytes < MAX_MIDI_BYTES)
          {
            midiBuffer.buffer[midiBuffer.bytes] = buffer[0];
            midiBuffer.bytes++;
          }
          remainingMidiBytes--;
          if(remainingMidiBytes == 0)
          {
            rawMidiStep = RM_WAITING_COMMAND;
            o_byteCount = midiBuffer.bytes;
            outBuffer   = midiBuffer.buffer;
          }
          break;
      }
    }

  }
  return outBuffer;
}
*/

//void closeRawMidi()
//{
//#ifdef USE_USB_MIDI_IF
//  if(midiin != NULL)
//  {
//    snd_rawmidi_close(midiin);
//  }
//  midiin  = NULL;
//#else
//  close(midiUartFd);
//  midiUartFd = -1;
//#endif
//}
///////////////////////////////////////////////////////////////////////////


extern struct timeval lastRecord;


#ifdef RECORD_MIDI_BYTES
struct SMidiByteTs
{
    char   byte;
    struct timeval ts;
    bool   newMax;
    struct timeval maxDelay;
};
#endif


#ifdef PLAY_REC2
struct timeval timeRec2_base = {-1, -1};
struct timeval timeRec2_cur ;
struct timeval timeRec2_diff ;
int timeRec2_cmdIndex;



#define HIHAT_LOW 0
#define HIHAT_HIGH 0
#define HIHAT_MAX 128
#define HIHAT_NOTE_ID 0x1A
#define KICK_NOTE_ID  0x24
#define HH_PDL_NOTE_ID 0x2C
#define TOM3_NOTE_ID  0x29
//tom1 a la place
//#define KICK_NOTE_ID  0x30
#define SNARE_NOTE_ID 0x26
#define PLDLVL_NOTE_ID 0x04

#define ITEM_1NOTE SNARE_NOTE_ID
#define ITEM_2NOTE KICK_NOTE_ID
#define ITEM_3NOTE HIHAT_NOTE_ID
#define ITEM_4NOTE PLDLVL_NOTE_ID

#define HH_VEL_HARD 0x80
#define HH_VEL_LOW 0x20

SPlayRec2 rec2File[] = {
//#include "rec/rythme_base.rec2"
//#include "rec/tom3.rec2"
//#include "rec/pb_hh.rec2"
//#include "rec/ride.rec2"
//#include "rec/snare.rec2"
//#include "rec/snare_slow.rec2"
//#include "rec/kick.rec2"
//#include "rec/hh1.rec2"
//#include "rec/tom1.rec2"
//#include "rec/rythme_rapide.rec2"
    //#include "rec/session_crash_1.rec2"
#include "rec/capture_pb-hh+hh-pdl.rec2"
};
#define REC2_FILE_SIZE (sizeof(rec2File)/sizeof(SPlayRec2))

unsigned char rec2CmdBuffer[3];
bool manageMidiRec2(struct timeval& i_now, unsigned char*& o_pBuffer, int& o_nBytes)
{
  bool res = false;
  if(timeRec2_base.tv_sec == -1)
  {
    timeRec2_base     = i_now;
    timeRec2_cmdIndex = 0;

    timeRec2_cur.tv_sec  = rec2File[0].t / 1000;
    timeRec2_cur.tv_usec = (rec2File[0].t % 1000) * 1000;
  }
  else
  {
    if(timeRec2_cmdIndex >= (int) REC2_FILE_SIZE)
    {
      timeRec2_cmdIndex = 0;
      timeRec2_base     = i_now;

      timeRec2_cur.tv_sec  = rec2File[0].t / 1000;
      timeRec2_cur.tv_usec = (rec2File[0].t % 1000) * 1000;

//      LOGSTR("Reboucler =====================================================\n");
    }


    timeval_subtract (timeRec2_diff, i_now, timeRec2_base);

    //s'il faut jouer l'echantillon suivant
    if(timeRec2_diff.tv_sec > timeRec2_cur.tv_sec || (timeRec2_diff.tv_sec == timeRec2_cur.tv_sec && timeRec2_diff.tv_usec > timeRec2_cur.tv_usec) )
    {
      res = true;
      o_nBytes = 3;
      rec2CmdBuffer[0] = rec2File[timeRec2_cmdIndex].p1;
      rec2CmdBuffer[1] = rec2File[timeRec2_cmdIndex].p2;
      rec2CmdBuffer[2] = rec2File[timeRec2_cmdIndex].p3;
      o_pBuffer        = rec2CmdBuffer;
//      LOG("jouer %d 0x%02X, 0x%02X, 0x%02X\n", timeRec2_cmdIndex, rec2CmdBuffer[0], rec2CmdBuffer[1], rec2CmdBuffer[2]);

      timeRec2_base = i_now;
      timeRec2_cmdIndex++;


      if(timeRec2_cmdIndex < (int) REC2_FILE_SIZE)
      {
        timeRec2_cur.tv_sec  = rec2File[timeRec2_cmdIndex].t / 1000;
        timeRec2_cur.tv_usec = (rec2File[timeRec2_cmdIndex].t % 1000) * 1000;
      }
    }
  }

  //purger la file (qui est non lue dans ce mode)
  while(!isEmpty(midiRdQueue))
  {
    unsigned char byte;
    qretrieve(midiRdQueue, reinterpret_cast<char*>(&byte), 1);
  }

  return res;
}
#endif

//////////////////////////////
//
// error -- print error message
//

void errormessage(const char *format, ...)
{
  va_list ap;
  va_start(ap, format);
  vfprintf(stderr, format, ap);
  va_end(ap);
  putc('\n', stderr);
}


void flushMidiIn(int i_fd)
{
  unsigned char byte;
#ifdef USE_USB_MIDI_IF
  while(readUsbMidiByte(i_fd, &byte) >= 0);
#else
  while(readUartMidiByte(i_fd, &byte) > 0);
#endif
}

SerialReader::SerialReader(std::string i_uartPort, uint32_t i_bitrate):
  Thread(10),
  _midiWrQueue(-1),
  _midiRdQueue(-1),
  _uartFd(-1),
  _rawMidiStep(RM_WAITING_COMMAND),
  _remainingMidiBytes(0),
  _remainingMidiBytesRUNNING(0),
  _previousMidiStep(RM_WAITING_COMMAND),
  _midiNBytesPrev(0)
{
  std::ostringstream queueName;

  //ouvrir les files
  queueName << "/pDrm_" << i_uartPort;
  _midiWrQueue = openQueue(queueName.str().c_str(), Q_MIDI_MAX_MSG, O_WRONLY, MQ_MIDI_MSG_SIZE);
  _midiRdQueue = openQueue(queueName.str().c_str(), Q_MIDI_MAX_MSG, O_RDONLY, MQ_MIDI_MSG_SIZE);
  LOG("File %s\n", queueName.str().c_str());

  //ouvrir le tty
  std::string uart = "/dev/" + i_uartPort;
  LOG("Ouvrir %s\n", uart.c_str());
  _uartFd = openUartMidi(uart.c_str(), i_bitrate);
  if(_uartFd == -1)
  {
    printf("ERREUR : le port serie '%s' n'est pas ouvert !\n", i_uartPort.c_str());
  }
}

void SerialReader::onStart()
{
  _ioWatcher.addReadMonitoring(&_uartFd);
}


void SerialReader::onEnd()
{
  close(_uartFd);
  closeQueue(_midiWrQueue);
  closeQueue(_midiRdQueue);
}

void SerialReader::onExecute()
{
//  static struct timeval last, current, dummy;

  _ioWatcher.waitForIOReady();


  for(FWK::IOWatcher::const_iterator iter = _ioWatcher.begin() ; iter != _ioWatcher.end() ; ++iter)
  {
    //connexion d'un client
    if(iter->type == FWK::IO_READ && iter->ptr == (void*)&_uartFd)
    {
      unsigned char byte;

      if(read(_uartFd, &byte, 1) >= 0)
      {
//        gettimeofday(&current, NULL);
//        timeval_subtract (dummy, current, last);
//        printf("%02X %4ld.%06ld\n", byte, dummy.tv_sec, dummy.tv_usec);

//        last = current;


#ifndef TIMESTAMP_SERIAL_BYTES
        qsend(_midiWrQueue, reinterpret_cast<char*>(&byte), 1);
#else
        static struct timeval byteTs;
        static char message[MQ_MIDI_MSG_SIZE];
        message[0] = byte;
        memcpy(&message[1], &byteTs, sizeof(byteTs));
        qsend(_midiWrQueue, message, sizeof(message));
#endif

      }
    }
  }
}

unsigned char* SerialReader::handleMidiByte(unsigned char i_byte, int& o_byteCount)
{
  unsigned char* outBuffer = NULL;

  //sauvegarde etape precedente
//  previousMidiStep2 = previousMidiStep;
//  previousMidiStep = rawMidiStep;

//  printf("gestion midi %02X cmd=%d prev=%d\n", i_byte, rawMidiStep, previousMidiStep);
  switch(_rawMidiStep)
  {
    case RM_WAITING_COMMAND:
      _midiBuffer.bytes = 0;
      //si on a un octet de commande, attendre la fin du message
      if((i_byte & 0x80) != 0)
      {
        _midiBuffer.bytes     = 1;
        _midiBuffer.buffer[0] = i_byte;

        _previousMidiStep = RM_WAITING_COMMAND;

        if((_midiBuffer.buffer[0] >= 0x80 && _midiBuffer.buffer[0] < 0xC0) || (_midiBuffer.buffer[0] & 0xF0) == 0xE0)
        {
          _remainingMidiBytes = 2;
          _rawMidiStep        = RM_RECEIVING;
          _remainingMidiBytesRUNNING = _remainingMidiBytes;
        }
        else if(_midiBuffer.buffer[0] >= 0xC0 && _midiBuffer.buffer[0] < 0xE0)
        {
          _remainingMidiBytes = 1;
          _rawMidiStep        = RM_RECEIVING;
          _remainingMidiBytesRUNNING = _remainingMidiBytes;
        }
        else
        {
          switch(_midiBuffer.buffer[0])
          {
            case 0xF6:
            case 0xF8:
            case 0xFA:
            case 0xFB:
            case 0xFC:
            case 0xFE:
            case 0xFF:
              _remainingMidiBytes = 0;
              o_byteCount         = 1;
              outBuffer           = _midiBuffer.buffer;
              _rawMidiStep        = RM_WAITING_COMMAND;
              break;

            case 0xF1:
            case 0xF3:
              _remainingMidiBytes = 1;
              _rawMidiStep        = RM_RECEIVING;
              _remainingMidiBytesRUNNING = _remainingMidiBytes;
              break;

            case 0xF2:
              _remainingMidiBytes = 2;
              _rawMidiStep        = RM_RECEIVING;
              _remainingMidiBytesRUNNING = _remainingMidiBytes;
              break;

            case 0xF0:
              _remainingMidiBytes = 0;
              _rawMidiStep        = RM_WAITING_EOX;
              break;

            default:
              printf("ERREUR lecture MIDI : mot de commande inconnu : 0x%02X\n", i_byte);
              _rawMidiStep        = RM_WAITING_COMMAND;
              break;
          }
        }
      }
      //on aurait du avoir un octet de commande, sans doute MIDI mode RUNNING (meme mot de commande non repete)
      else
      {
//        printf(" ================= cas specifique MIDI %d %d\n", previousMidiStep, previousMidiStep == RM_RECEIVING);
        if(_previousMidiStep == RM_RECEIVING)
        {
//          printf("MIDI running apres : ");
//          for(unsigned int i = 0 ; i < midiNBytesPrev ; i++)
//          {
//            printf("%02X ", midiBuffer.buffer[i]);
//          }
//          printf("\ncontinuer avec %02X\n", i_byte);

          //reutiliser le mot de commande precedent
          _midiBuffer.bytes = 1;

          //reprendre le nombre d'octets qu'il fallait lire
          _remainingMidiBytes = _remainingMidiBytesRUNNING;

          //repositionner l'etape en cours
          _rawMidiStep = RM_RECEIVING;

          //traiter le mot courant
          outBuffer = handleMidiByte(i_byte, o_byteCount);
        }
        else
        {
          printf("ERREUR MIDI : attendu mot de commande ou RUNNING en reception, recu 0x%02X\n", i_byte);
          _previousMidiStep = RM_WAITING_COMMAND;
        }
      }


      break;

    case RM_WAITING_EOX:
      //on s'attend a une commande 0xF7 (EOX) ou une donnee
      if((i_byte & 0x80) != 0)
      {
        //EOX
        if(i_byte == 0xF7)
        {
          if(_midiBuffer.bytes < MAX_MIDI_BYTES)
          {
            _midiBuffer.buffer[_midiBuffer.bytes] = i_byte;
            _midiBuffer.bytes++;
          }
          o_byteCount = _midiBuffer.bytes;
          outBuffer   = _midiBuffer.buffer;
        }
        else
        {
          printf("ERREUR lecture MIDI : mot de commande EOX attendu, recu 0x%02X\n", i_byte);
        }
        _remainingMidiBytes = 0;
        _rawMidiStep        = RM_WAITING_COMMAND;
      }
      else
      {
        if(_midiBuffer.bytes < MAX_MIDI_BYTES)
        {
          _midiBuffer.buffer[_midiBuffer.bytes] = i_byte;
          _midiBuffer.bytes++;
        }
      }
      break;

    case RM_RECEIVING:
      if((i_byte & 0x80) != 0)
      {
        printf("ERREUR MIDI : recu 0x%02X (mot de commande) pendant une reception. Trame recue : ", i_byte);
        for(unsigned int i = 0 ; i < _midiBuffer.bytes ; i++)
        {
          printf("%02X ", _midiBuffer.buffer[i]);
        }
        printf("\nRejet de la trame courante\n");
        _rawMidiStep = RM_WAITING_COMMAND;
      }
      if(_midiBuffer.bytes < MAX_MIDI_BYTES)
      {
        _midiBuffer.buffer[_midiBuffer.bytes] = i_byte;
        _midiBuffer.bytes++;
      }
      _remainingMidiBytes--;
      if(_remainingMidiBytes == 0)
      {
        _previousMidiStep = _rawMidiStep;
        _rawMidiStep      = RM_WAITING_COMMAND;
        o_byteCount       = _midiBuffer.bytes;
        outBuffer         = _midiBuffer.buffer;
        _midiNBytesPrev   = _midiBuffer.bytes;

//        printf("MIDI valider reception de : ");
//        for(unsigned int i = 0 ; i < midiBuffer.bytes ; i++)
//        {
//          printf("%02X ", midiBuffer.buffer[i]);
//        }
//        printf("\n");
      }
      break;
  }


//  printf("FIn gestion midi cmd=%d prev=%d\n", rawMidiStep, previousMidiStep);

  return outBuffer;
}


bool SerialReader::traiterMidi(struct timeval& i_now, unsigned char*& o_pBuffer, int& o_nBytes)
{
  bool gotSomething = false;
  //polling midi

#ifdef TIMESTAMP_SERIAL_BYTES
  static struct timeval maxTs = {0, 0};
#endif
#ifdef RECORD_MIDI_BYTES
  static struct timeval lastByteDate = {0, 0};
  static struct timeval byteDateDummy = {0, 0};
  static struct timeval startRecDate = {0, 0};
  static std::vector<SMidiByteTs> _midiBuffer(RECORD_MIDI_BYTES_LEN);
#endif

  o_nBytes = 0;
#ifdef USE_USB_MIDI_IF
  unsigned char byte;
  if(readUsbMidiByte(&byte) >= 0)
  {
    gotSomething = true;
    o_pBuffer = handleMidiByte(byte, o_nBytes);
  }
#else

  if(!isEmpty(_midiRdQueue))
  {
    unsigned char byte;
#ifndef TIMESTAMP_SERIAL_BYTES
    if(qretrieve(_midiRdQueue, reinterpret_cast<char*>(&byte), 1))
    {
#else
    static struct timeval ts;
    static char message[MQ_MIDI_MSG_SIZE];
    if(qretrieve(_midiRdQueue, reinterpret_cast<char*>(message), sizeof(message)))
    {
      bool newMax = false;

      static struct timeval delay;
      memcpy(&ts, &message[1], sizeof(ts));
      timeval_subtract(delay, i_now, ts);
      if(delay > maxTs)
      {
        maxTs = delay;
        LOG("Delai MIDI max : %ld.%06ld\n", maxTs.tv_sec, maxTs.tv_usec);
        newMax = true;
      }

      byte = message[0];
#endif

#ifdef RECORD_MIDI_BYTES
      if(! (lastByteDate.tv_sec == 0 && lastByteDate.tv_usec == 0))
      {
        if(midiBuffer.size() < RECORD_MIDI_BYTES_LEN)
        {
          SMidiByteTs bmts;
          bmts.byte     = byte;
#ifdef TIMESTAMP_SERIAL_BYTES
          bmts.ts       = ts;
          bmts.newMax   = newMax;
          bmts.maxDelay = maxTs;
#else
          gettimeofday(&bmts.ts, NULL);
          bmts.newMax   = false;
          bmts.maxDelay = {0,0};
#endif

          _midiBuffer.push_back(bmts);
        }

        timeval_subtract(byteDateDummy, i_now, lastByteDate);

        if(byteDateDummy.tv_sec > 5)
        {
          std::ofstream file("midi_bytes.txt", std::ifstream::out);
          if ( file )
          {
            for(std::vector<SMidiByteTs>::iterator it = _midiBuffer.begin() ; it != _midiBuffer.end() ; ++it)
            {
              timeval_subtract(byteDateDummy, it->ts, startRecDate);
              uint32_t ms = byteDateDummy.tv_sec * 1000 + byteDateDummy.tv_usec / 1000;

              file << std::setw(4) << ms << " " << std::hex << std::setfill('0') << std::setw(2) << (int)it->byte << std::dec << std::setfill(' ') << std::setw(0);

              if(it->newMax)
              {
                file << " : " << it->newMax;
              }

              file << std::endl;
              startRecDate = it->ts;
            }
            startRecDate = i_now;
          }
          else
          {
            printf("Impossible d'ecrire le fichier de \"midi_bytes.txt\"\n");
          }
          _midiBuffer.clear();
        }

      }
      else
      {
        startRecDate = i_now;
      }
      lastByteDate = i_now;
#endif
      gotSomething = true;
      o_pBuffer = handleMidiByte(byte, o_nBytes);
    }
    else
    {
      printf("ERREUR : echec de lecture d'un octet depuis la file midi\n");
    }
  }
#endif


  /*# ifdef DO_RECORD_PATTERNS
    float stamp = i_pMidiIn->getMessage( &message );
# else
    i_pMidiIn->getMessage( &message );
# endif*/

  //nBytes = message.size();
  //if(nBytes != 0 && message[0] != 0xFE)
//
//  if(o_nBytes != 0)
//  {
//    for (int i = 0 ; i < o_nBytes ; i++)
//    {
//      printf("%02X\n", o_pBuffer[i]);
//    }
//  }

  if(o_nBytes != 0 && o_pBuffer[0] != 0xFE)
  {
    lastRecord = i_now;
//
//    printf("msg %d : ", o_nBytes);
//    for (int i = 0; i < o_nBytes; i++ )
//    {
//    printf("0x%02X ", (int)o_pBuffer[i]);
//    }
//    printf("\n");
#ifdef DO_RECORD_PATTERNS

    struct timeval dummy;
    SPatternRecord& midiRec = midiRecord[midiRecordCount];
    if(midiRecordCount < MAX_RECORD_ITEMS-1)
    {
      midiRecordCount++;
    }
    timeval_subtract (dummy, i_now, startDate);
    midiRec.timestamp = dummy.tv_sec * 1000 + dummy.tv_usec/1000;

    midiRec.nBytes    = nBytes;
    midiRec.stamp     = stamp;
    for (int i=0; i<nBytes; i++ )
    {
      midiRec.bytes[i] = message[i];
      //printf("0x%02X ", (int)message[i]);
    }
    //printf("stamp = %f\n", stamp);
#endif
  }
  return gotSomething;
}


void SerialReader::flushMidiIn()
{
#ifndef BUILD_SIMU
  char byte;
  while(read(_uartFd, &byte, 1) > 0);
#endif
}

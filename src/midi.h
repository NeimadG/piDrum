
#ifndef __MIDI_H_
#define __MIDI_H_


#include "sndDefs.h"
#include "recCfg.h"
#include <unistd.h>     //Used for UART
#include <fcntl.h>      //Used for UART
#include <termios.h>    //Used for UART

// function declarations:
void errormessage(const char *format, ...);


#ifdef USE_USB_MIDI_IF
#include <alsa/asoundlib.h>
#else

#include "Thread.h"
#include "queue.h"
#include "IOWatcher.h"


#define MAX_MIDI_BYTES 1024
enum ERawMidiStep
{
  RM_WAITING_COMMAND,
  RM_RECEIVING,
  RM_WAITING_EOX
};

struct SMidiBuffer
{
    unsigned char buffer[MAX_MIDI_BYTES];
    unsigned int  bytes;
};

class SerialReader : public FWK::Thread
{
  private:
    mqd_t     _midiWrQueue;
    mqd_t     _midiRdQueue;
    int       _uartFd;
    FWK::IOWatcher _ioWatcher;

    ERawMidiStep _rawMidiStep;
    SMidiBuffer  _midiBuffer;
    int          _remainingMidiBytes;

    //donnees pour le mode RUNNING
    int          _remainingMidiBytesRUNNING;
    ERawMidiStep _previousMidiStep;
    unsigned int _midiNBytesPrev;


  protected:
    virtual void onStart();
    virtual void onExecute();
    virtual void onEnd();

  public:
    SerialReader(std::string i_uartPort, uint32_t i_bitrate);

    bool traiterMidi(struct timeval& i_now, unsigned char*& o_pBuffer, int& o_nBytes);
    void flushMidiIn();

  private:
    unsigned char* handleMidiByte(unsigned char i_byte, int& o_byteCount);
};

struct SPlayRec2
{
    uint32_t t;
    uint32_t p1;
    uint32_t p2;
    uint32_t p3;
    uint32_t sndCycle;
};

#endif

int openRawMidi();
void closeRawMidi();
unsigned char* rawMidiRead(int& o_byteCount);
bool manageMidi(struct timeval& i_now, unsigned char*& o_pBuffer, int& o_nBytes);

void flushMidiIn();

#ifdef PLAY_REC2
bool manageMidiRec2(struct timeval& i_now, unsigned char*& o_pBuffer, int& o_nBytes);
#endif

#endif

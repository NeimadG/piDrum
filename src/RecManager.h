
#ifndef __RecManager_H_
#define __RecManager_H_

#include "Thread.h"
#include "pugixml.hpp"
#include "TcpServer.h"
#include "IOWatcher.h"
#include "queue.h"
#include "IhmStateMachine.h"
#include "Context.h"
#include "defs.h"


#define MAX_MESSAGE_SIZE (1024*1024)
#define ENDOFMESSAGE_SIZE (1 + sizeof(uint32_t))
#define MESSAGE_BUFFER_SIZE (MAX_MESSAGE_SIZE + ENDOFMESSAGE_SIZE)


class RecBuffer
{
  private:
    RecChunkList _bufferList;
    FWK::Mutex   _mutex;

    uint32_t     _nextReadFrame;
    uint32_t     _nChunksAvailable;
    uint32_t     _readChunkIndex;
    RecChunkList::iterator _readIt;
    bool         _isReading;
    float        _volume;

    uint32_t     _playRangeStart;
    uint32_t     _playRangeEnd;

  public:
    RecBuffer();

    SRecChunk* newBuffer();
    void validateWrite();
    void clear();

    bool isReading();

  public:
    void stopReading();
    void getFrames(float* i_pFloatBuffer, uint32_t i_frameCount);
    void startReading();
    void setVolume(float i_volume);
    void setPlayRange(uint32_t i_startFrame, uint32_t i_endFrame);

  private:
    void rewind_nomutex();
};

class RecManager : public FWK::Thread
{
  private:
    bool                             _isRecording;
    mqd_t                            _queueFd;
    static std::auto_ptr<RecManager> _instanceAPtr;

#ifndef BUILD_SIMU
    snd_pcm_t*                       _capture_handle;
    snd_pcm_format_t                 _pcm_format;
    snd_pcm_hw_params_t *            _hw_params;
#endif
    QMessage                         _msg;

    RecBuffer                        _recordBuffer;
    uint8_t                          _data[REC_CHUNK_SIZE];

  protected:
    virtual void onStart();
    virtual void onExecute();
    virtual void onEnd();

  public:
    static RecManager& createInstance();

    static void getFrames(float* i_pFloatBuffer, uint32_t i_frameCount);

  public:
    RecManager();

    //methodes statiques pour gestion/acces au buffer

  private:
    bool startRecord();
    void openCapture();
    void stopRecord();
    void handleMessage();

};


#endif


#include "RecManager.h"
#include <stdio.h>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include "StreamSocket.h"
#include "alias_cast.h"
#include <string.h>
#include <fstream>
#include <iostream>
#include "messages.h"
#include "serial.h"
#include "utils.h"
#include "ScopedMutex.h"
#include "queue.h"

std::auto_ptr<RecManager> RecManager::_instanceAPtr;

//temp
//std::ofstream recData;

RecChunks::~RecChunks()
{
  clear();
}


RecChunks::RecChunks()
{
  _totalFrames = 0;
}

void RecChunks::clear()
{
  _totalFrames = 0;

  for(RecChunkPtrList::iterator it = _list.begin() ; it != _list.end() ; ++it)
  {
    if(*it != NULL)
    {
      delete *it;
    }
  }
  _list.clear();
}

void RecChunks::push_back(SRecChunk* i_pChunk)
{
  _list.push_back(i_pChunk);
  _totalFrames += i_pChunk->nFrames;
}

void RecChunks::getFrames(float* i_pFBuffer, uint32_t i_nFrames, uint32_t i_firstFrame)
{
  if(_list.size() != 0 && i_firstFrame < _totalFrames)
  {
    RecChunkPtrList::iterator readIt = _list.begin();
    std::advance(readIt,    i_firstFrame / REC_FRAME_SIZE);

    uint32_t nFramesWritten = 0;
    uint32_t readInChunk    = i_firstFrame % REC_FRAME_SIZE;
    uint32_t nFramesLeft    = i_nFrames;
    while(nFramesLeft != 0)
    {
      //nombre de trames restant dans le segment courant
      uint32_t framesInSegment = REC_FRAME_SIZE - readInChunk;

      //prendre tout ce qu'il est possible de prendre
      uint32_t framesToRead = std::min(nFramesLeft, framesInSegment);
      uint32_t nSamples     = framesToRead * CHANNELS;
      uint32_t writeIndex   = nFramesWritten * CHANNELS;
      uint32_t readIndex    = readInChunk * CHANNELS;

      memcpy(&i_pFBuffer[writeIndex], &((*readIt)->data[readIndex]), nSamples * sizeof(float));

      nFramesLeft    -= framesToRead;
      nFramesWritten += framesToRead;

      //remettre a 0 le compteur de trame dans le segment, car
      // - si on a lu moins que ce qu'il reste dans la trame, c'est que la lecture est terminee
      // - si on a lu plus, c'est que la lecture va se poursuivre a la premiere trame
      readInChunk = 0;

      //gerer la lecture exactement du reste du segment
      if(framesToRead == framesInSegment)
      {
        //Avancer les pointeurs
        readIt++;

        //si on est rendu au bout, terminer
        if(readIt == _list.end())
        {
          nFramesLeft = 0;

          //effacer la fin du buffer
          writeIndex += nSamples;
          memset(&i_pFBuffer[writeIndex], 0, (i_nFrames - nFramesWritten) * sizeof(float) * CHANNELS);
        }
      }
    }
  }
  else
  {
    memset(i_pFBuffer, 0, i_nFrames * sizeof(float) * CHANNELS);
  }
}

void RecChunks::normalize()
{
  if(_totalFrames != 0)
  {
    float max = std::abs(_list.front()->data[0]);

    for(RecChunkPtrList::iterator it = _list.begin() ; it != _list.end() ; ++it)
    {
      if(*it != NULL)
      {
        for(uint32_t i = 0 ; i < (*it)->nFrames * CHANNELS ; i++)
        {
          max = std::max(std::abs((*it)->data[i]), max);
        }
      }
    }

    max = 1.0f / max;

    for(RecChunkPtrList::iterator it = _list.begin() ; it != _list.end() ; ++it)
    {
      if(*it != NULL)
      {
        for(uint32_t i = 0 ; i < (*it)->nFrames * CHANNELS ; i++)
        {
          (*it)->data[i] *= max;
        }
      }
    }
  }
}

SRecChunk::SRecChunk(const SRecChunk& i_other):
  nFrames(i_other.nFrames)
{
  if(nFrames != 0)
  {
    memcpy(data, i_other.data, nFrames * CHANNELS * REC_SAMPLE_WIDTH);
  }
}


RecBuffer::RecBuffer():
  _nextReadFrame(0),
  _nChunksAvailable(0),
  _readChunkIndex(0),
  _isReading(false),
  _volume(1.0f),
  _playRangeStart(0),
  _playRangeEnd(0)
{
  _readIt          = _bufferList.end();
}

bool RecBuffer::isReading()
{
  FWK::ScopedMutex scoped(_mutex);

  bool isReading = _isReading;

  return isReading;
}

void RecBuffer::stopReading()
{
  FWK::ScopedMutex scoped(_mutex);

  if(_isReading == true)
  {
    _isReading = false;
    rewind_nomutex();
  }
}

void RecBuffer::rewind_nomutex()
{
  _nextReadFrame  = 0;
  _readChunkIndex = 0;
  _readIt         = _bufferList.begin();

  //si une plage est define
  if(_playRangeEnd != _playRangeStart)
  {
    _nextReadFrame  = _playRangeStart;
    _readChunkIndex = _nextReadFrame / REC_FRAME_SIZE;
    std::advance(_readIt, _readChunkIndex);
  }
}

void RecBuffer::clear()
{
  FWK::ScopedMutex scoped(_mutex);

  _bufferList.clear();
  _nextReadFrame    = 0;
  _readIt           = _bufferList.end();
  _nChunksAvailable = 0;
  _readChunkIndex   = 0;
  _playRangeStart   = 0;
  _playRangeEnd     = 0;
}

void RecBuffer::validateWrite()
{
  if(_nChunksAvailable < _bufferList.size())
  {
    _nChunksAvailable++;
  }
}

SRecChunk* RecBuffer::newBuffer()
{
  FWK::ScopedMutex mutex(_mutex);

  SRecChunk* pChunck = NULL;

  //nouvel element
  try
  {
    _bufferList.push_back(SRecChunk());

    pChunck = &(*_bufferList.rbegin());
  }
  catch(std::bad_alloc& e)
  {
    //rien a faire
  }

  return pChunck;
}

void RecBuffer::startReading()
{
  FWK::ScopedMutex scoped(_mutex);

  rewind_nomutex();
  _isReading = true;
}

void RecBuffer::setVolume(float i_volume)
{
  FWK::ScopedMutex smutex(_mutex);
  _volume = i_volume;
}

void RecBuffer::setPlayRange(uint32_t i_startFrame, uint32_t i_endFrame)
{
  FWK::ScopedMutex scoped(_mutex);
  _playRangeStart = std::min(std::min(i_startFrame, i_endFrame), _nChunksAvailable * REC_FRAME_SIZE);
  _playRangeEnd   = std::min(std::max(i_startFrame, i_endFrame), _nChunksAvailable * REC_FRAME_SIZE);
}

void RecBuffer::getFrames(float* i_pFloatBuffer, uint32_t i_frameCount)
{
  FWK::ScopedMutex scoped(_mutex);


  if(_bufferList.size() != 0 && _nChunksAvailable != 0 && _isReading == true)
  {
    //si on est arrive au bout ou
    //rembobiner
    if(_readIt == _bufferList.end())
    {
      rewind_nomutex();
    }

    uint32_t nFramesWritten = 0;
    uint32_t readInChunk    = _nextReadFrame % REC_FRAME_SIZE;
    while(i_frameCount != 0)
    {
      //nombre de trames restant dans le segment courant
      uint32_t framesInSegment = REC_FRAME_SIZE - readInChunk;

      //prendre tout ce qu'il est possible de prendre
      uint32_t framesToRead = std::min(i_frameCount, framesInSegment);

      if(_playRangeStart != _playRangeEnd)
      {
        //gerer la lecture de la plage
        if(_nextReadFrame >= _playRangeEnd)
        {
          framesToRead = 0;
        }
        else
        {
          framesToRead = std::min(_playRangeEnd - _nextReadFrame, framesToRead);
        }
      }

      if(framesToRead == 0)
      {
        rewind_nomutex();
      }
      else
      {
        uint32_t nSamples     = framesToRead   * CHANNELS;
        uint32_t writeIndex   = nFramesWritten * CHANNELS;
        uint32_t readIndex    = readInChunk    * CHANNELS;

        for(uint32_t i = 0 ; i < nSamples ; i++)
        {
          i_pFloatBuffer[writeIndex] += _volume * _readIt->data[readIndex];
          writeIndex++;
          readIndex++;
        }

        i_frameCount   -= framesToRead;
        _nextReadFrame += framesToRead;
        nFramesWritten += framesToRead;

        //remettre a 0 le compteur de trame dans le segment, car
        // - si on a lu moins que ce qu'il reste dans la trame, c'est que la lecture est terminee
        // - si on a lu plus, c'est que la lecture va se poursuivre a la premiere trame
        readInChunk = 0;

        //gerer la lecture exactement du reste du segment
        if(framesToRead == framesInSegment)
        {
          //Avancer les pointeurs
          ++_readIt;
          ++_readChunkIndex;

          //si on est rendu au bout, rembobiner
          if(_readChunkIndex == _nChunksAvailable)
          {
            rewind_nomutex();
          }
        }
      }
    }
  }
}

RecManager::RecManager():
    Thread(80),
    _isRecording(false),
    _queueFd(0)
#ifndef BUILD_SIMU	
    ,_capture_handle(NULL),
    _pcm_format(SND_PCM_FORMAT_S32),
    _hw_params(NULL)
#endif
{
}

RecManager& RecManager::createInstance()
{
  if(_instanceAPtr.get() != NULL)
  {
    std::cerr << "Erreur lors de l'instanciation du RecManager" << std::endl;
  }
  else
  {
    _instanceAPtr.reset(new RecManager);
  }
  return *(_instanceAPtr.get());
}


void RecManager::onStart()
{
  int policy = 0;
  sched_param sp;
  memset(&sp, 0, sizeof(sp));
  int s_param = pthread_getschedparam(pthread_self(), &policy, &sp);

  if(s_param == -1 && errno != 0)
  {
    LOG("Erreur priorite\n");
    perror("Erreur priorite\n");
  }
  else
  {
    LOG("Scheduler : %d (%s)\n", policy, (policy == SCHED_OTHER ? "OTHER" :
                                     (policy == SCHED_BATCH ? "BATCH" :
                                     (policy == SCHED_IDLE  ? "IDLE"  :
                                     (policy == SCHED_FIFO  ? "FIFO"  :
                                     (policy == SCHED_RR    ? "RR"    : "??"))))) );
    LOG("Priorite : %d\n", sp.sched_priority);
  }

  //ouverture de la file en lecture
  _queueFd = openQueue(Q_REC_NAME, Q_MAX_MSG, O_RDONLY, Q_MAX_MSG_SIZE);
}

void RecManager::onExecute()
{
  if(_isRecording)
  {
    //gestion de l'enregistrement

    //nouveau segment
    SRecChunk* buffer = _recordBuffer.newBuffer();

    if(buffer != NULL)
    {
	  int err = REC_FRAME_SIZE;
#ifndef BUILD_SIMU
      err = snd_pcm_readi (_capture_handle, _data, REC_FRAME_SIZE);
#else
	  usleep(100000);
#endif

      if(err != REC_FRAME_SIZE)
      {
#ifndef BUILD_SIMU
        fprintf (stderr, "read from audio interface failed (%d - %s)\n",
                 err, snd_strerror (err));
#endif
        exit (1);
      }
      else
      {
        int32_t s32;

        buffer->nFrames = err;

        //convertir en float
        err *= CHANNELS;
        for(int i = 0 ; i < err ; i++)
        {
          memcpy(&s32, &_data[REC_SAMPLE_WIDTH * i], REC_SAMPLE_WIDTH);
          buffer->data[i] = SOUND_REC_TO_FLOAT((float)s32);
        }

//        recData.write((char*)buffer->data, sizeof(buffer->data));


        //creer une copie pour le gestionnaire et l'envoyer
        SRecChunk* bufferCfg = new SRecChunk(*buffer);
        QMessage msg;
        msg.id      = MID_RECORD_DATA_CHUNK;
        msg.u.pData = bufferCfg;

        if(!qsend(Context::getInstance()._cfgQueueFd, msg))
        {
          delete bufferCfg;
        }
      }

      _recordBuffer.validateWrite();
    }
    else
    {
      stopRecord();
    }

    while(!isEmpty(_queueFd))
    {
      //gestion des messages recus
      qretrieve(_queueFd, _msg);
      handleMessage();
    }
  }
  else
  {
    qretrieve(_queueFd, _msg);
    handleMessage();
  }
}

void RecManager::handleMessage()
{
  switch(_msg.id)
  {
    case MID_RECORD_START:
      startRecord();
      break;

    case MID_RECORD_STOP:
      //arreter tout
      stopRecord();
      _recordBuffer.stopReading();
      break;

    case MID_RECORD_START_READING:
      //arreter l'enregistrement de cas echeant
      stopRecord();

      //lancer la lecture
      _recordBuffer.startReading();
      break;

    case MID_RECORD_SET_VOLUME:
      _recordBuffer.setVolume(_msg.u.f);
      break;

    case MID_RECORD_SET_RANGE:
      _recordBuffer.setPlayRange(_msg.u.ui, _msg.u2.ui);
      break;
  }
}

void RecManager::openCapture()
{
#ifndef BUILD_SIMU
    int err;

    if ((err = snd_pcm_open (&_capture_handle, DEVICE_NAME, SND_PCM_STREAM_CAPTURE, 0)) < 0) {
      fprintf (stderr, "cannot open audio device %s (%s)\n",
               DEVICE_NAME,
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "audio interface opened\n");

    if ((err = snd_pcm_hw_params_malloc (&_hw_params)) < 0) {
      fprintf (stderr, "cannot allocate hardware parameter structure (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params allocated\n");

    if ((err = snd_pcm_hw_params_any (_capture_handle, _hw_params)) < 0) {
      fprintf (stderr, "cannot initialize hardware parameter structure (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params initialized\n");

    if ((err = snd_pcm_hw_params_set_access (_capture_handle, _hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
      fprintf (stderr, "cannot set access type (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params access setted\n");

    if ((err = snd_pcm_hw_params_set_format (_capture_handle, _hw_params, _pcm_format)) < 0) {
      fprintf (stderr, "cannot set sample format (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params format setted\n");
    unsigned int rate = RATE;
    if ((err = snd_pcm_hw_params_set_rate_near (_capture_handle, _hw_params, &rate, 0)) < 0) {
      fprintf (stderr, "cannot set sample rate (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params rate set\n");

    if ((err = snd_pcm_hw_params_set_channels (_capture_handle, _hw_params, CHANNELS)) < 0) {
      fprintf (stderr, "cannot set channel count (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params channels setted\n");

    if ((err = snd_pcm_hw_params (_capture_handle, _hw_params)) < 0) {
      fprintf (stderr, "cannot set parameters (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params setted\n");

    snd_pcm_hw_params_free (_hw_params);
    _hw_params = NULL;

    fprintf(stdout, "hw_params freed\n");

    if ((err = snd_pcm_prepare (_capture_handle)) < 0) {
      fprintf (stderr, "cannot prepare audio interface for use (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "audio interface prepared\n");

#endif
}

void RecManager::stopRecord()
{
  if(_isRecording == true)
  {
#ifndef BUILD_SIMU
    snd_pcm_close (_capture_handle);
#endif

    _isRecording = false;

    //avertir de la fin de l'enregistrement
    _msg.id = MID_RECORD_STOP;
    qsend(Context::getInstance()._cfgQueueFd, _msg);
//
//    //temp
//    recData.close();
//    recData.clear();
  }
}

bool RecManager::startRecord()
{
  bool success = true;

  //arreter la lecture le cas echeant
  _recordBuffer.stopReading();

  if(_isRecording == false)
  {
    _recordBuffer.clear();

    openCapture();

    _isRecording = true;
//
//    //temp
//    recData.open("recData.bin", std::ofstream::binary | std::ofstream::out);
  }

  return success;
}


void RecManager::getFrames(float* i_pFloatBuffer, uint32_t i_frameCount)
{
  RecManager* pInstance = _instanceAPtr.get();
  if(pInstance != NULL)
  {
    pInstance->_recordBuffer.getFrames(i_pFloatBuffer, i_frameCount);
  }
}

void RecManager::onEnd()
{
}


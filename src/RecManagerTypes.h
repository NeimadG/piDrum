
#ifndef __RecManagerTypes_H_
#define __RecManagerTypes_H_

#include "sndDefs.h"
#include <list>

//taille trame d'enregistrement
#define REC_FRAME_SIZE (128 * 50)

//4 octets par echantillon
#define REC_SAMPLE_WIDTH SAMPLE_DEPTH

#define REC_SAMPLE_COUNT (REC_FRAME_SIZE * CHANNELS)

//taille en octets
#define REC_CHUNK_SIZE (REC_SAMPLE_COUNT * REC_SAMPLE_WIDTH)

struct SRecChunk
{
    float      data[REC_SAMPLE_COUNT];
    uint32_t   nFrames;

    SRecChunk():
      nFrames(0){}


    SRecChunk(const SRecChunk& i_other);
};

typedef std::list<SRecChunk> RecChunkList;
typedef std::list<SRecChunk*> RecChunkPtrList;

class RecChunks
{
  private:
    RecChunkPtrList _list;
    uint32_t        _totalFrames;

  public:
    RecChunks();
    virtual ~RecChunks();
    void clear();
    void push_back(SRecChunk* i_pChunk);
    uint32_t size(){return _list.size();}
    uint32_t getTotalFrames() {return _totalFrames;}
    void getFrames(float* i_pFBuffer, uint32_t i_nFrames, uint32_t i_firstFrame);

    void normalize();
};

#endif

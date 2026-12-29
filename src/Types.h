#ifndef __DrumTypes__h_
#define __DrumTypes__h_

#include <map>
#include <string>
#include <stdint.h>
#include <unistd.h>
#include <memory>
#include <list>
#include <string.h>
#include <cmath>
#include <stdio.h>
#include <vector>


typedef std::vector<std::string> stringVector;

enum EStrategy
{
  e_strategy_tous = 0,
  e_strategy_alea = 1,
};

struct SAttackTablePoint
{
    uint32_t ms;
    float    gain_0;
    float    gain_128;
    SAttackTablePoint(uint32_t i_ms, float i_gain0, float i_gain128) :
      ms(i_ms),
      gain_0(i_gain0),
      gain_128(i_gain128){}

};

typedef std::vector<SAttackTablePoint> AttackTable;

//typedef std::map<uint8_t, float> VolumeLawMap;

//typedef std::pair<uint8_t, float> VolumeLawItemPair;

template<typename KEYTYPE>
struct VolumeLawGen
{
    typedef std::map<KEYTYPE, float> VolumeLawMap;
    typedef std::pair<KEYTYPE, float> VolumeLawItemPair;
    VolumeLawMap law;
    KEYTYPE min;
    KEYTYPE max;

    VolumeLawGen():
      min(0),
      max(0)
    {

    }

    void print()
    {
      printf("min max %f %f\n", min, max);
      for (typename VolumeLawMap::iterator it = law.begin() ; it != law.end() ; ++ it)
      {
        printf("%f %f\n", it->first, it->second);
      }
    }

    float getValue(KEYTYPE i_in, bool i_strictMax = true)
    {
      float res = 0.0f;
      if ((law.size() != 0) && (i_in >= min))
      {
        if ((i_strictMax == false) && (i_in >= max))
        {
          i_in = max;
        }

        if (i_in <= max)
        {
          if(law.size() == 1)
          {
            res = law.begin()->second;
          }
          else
          {
            if(i_in <= law.begin()->first)
            {
              res = law.begin()->second;
            }
            else
            {
              typename VolumeLawMap::iterator last = --(law.end());
              if(i_in >= last->first)
              {
                res = last->second;
              }
              else
              {
                typename VolumeLawMap::iterator i1 = law.begin();
                typename VolumeLawMap::iterator i2 = ++(law.begin());

                while(i_in > i2->first)
                {
                  i1 = i2;
                  ++i2;
                }

                float yDiff = i2->second - i1->second;
                if(std::fabs(yDiff) < 1.0e-6)
                {
                  res = i1->second;
                }
                else
                {
                  res = i1->second + (float)(i_in - i1->first) / (float)(i2->first - i1->first) * yDiff;
                }
              }
            }
          }
        }
      }
      return res;
    }
};

typedef VolumeLawGen<uint8_t> VolumeLaw;
typedef VolumeLawGen<float> VolumeLawF;

struct SVolumeLaw
{
    std::string name;
    VolumeLaw   law;
};

typedef std::pair<std::string, VolumeLaw>    VolumeLawPair;
typedef std::map<std::string, VolumeLaw>     VolumeLaws;
typedef VolumeLaws::iterator                 VolumeLawIterator;
typedef std::pair<VolumeLaws::iterator,bool> volumeLawInsertedPair;
typedef std::auto_ptr<VolumeLaws>            VolumeLawsAutoPtr;
typedef std::list<unsigned char>             NoteList;
typedef std::vector<float>                   VectorFloat;
typedef std::vector<int32_t>                 VectorInt;
typedef std::auto_ptr<VectorFloat>           VectorFloatAutoPtr;


enum EItcCommandType
{
  CT_SET_VOLUME_LAWS,
  CT_SET_DRUMKIT,

  CT_NONE
};


template <typename T>
struct STypedArray
{
    T*       buffer;
    uint32_t nElems;
    uint32_t nMaxElems;

    STypedArray():
      buffer(NULL),
      nElems(0),
      nMaxElems(0){}
    ~STypedArray()
    {
      reset();
    }

    void reset(uint32_t i_newSize = 0)
    {
      if(buffer != NULL)
      {
        delete[] buffer;
        buffer = NULL;
      }

      nMaxElems = i_newSize;
      if(i_newSize != 0)
      {
        buffer = new T[i_newSize];
      }
      nElems = 0;
    }

    void reserve(uint32_t i_newSize)
    {
      if(i_newSize != 0 && i_newSize > nMaxElems)
      {
        T* newBuffer = new T[i_newSize];

        if(nElems != 0)
        {
          memcpy(newBuffer, buffer, sizeof(T) * nElems);
        }

        if(buffer != NULL)
        {
          delete[] buffer;
        }

        nMaxElems = i_newSize;
        buffer    = newBuffer;
      }
    }

    void clear()
    {
      nElems = 0;
    }

    uint32_t size() const
    {
      return nElems;
    }

    T& operator[](size_t i_index)
    {
      return buffer[i_index];
    }

    const T& at(size_t i_index) const
    {
      return buffer[i_index];
    }
};



template <typename T, const size_t MAXSIZE>
class SimpleList
{
  public:
    SimpleList():_size(0){}

    SimpleList(SimpleList& i_otherList):_size(i_otherList._size)
    {
      if(_size != 0)
      {
        memcpy(&_values[0], &i_otherList._values[0], sizeof(T) * _size);
      }
    }

    void clear()
    {
      _size = 0;
    }

    bool push_back(const T i_other)
    {
      bool result = false;
      if(_size < MAXSIZE)
      {
        _values[_size] = i_other;
        _size++;
        result = true;
      }
      return result;
    }

    T pop_back()
    {
      T item;
      if(_size != 0)
      {
        item = _values[_size - 1];
        _size--;
      }
      return item;
    }

    T& operator[](int i_index)
    {
      return _values[i_index];
    }

    size_t size()
    {
      return _size;
    }

    size_t max_size()
    {
      return MAXSIZE;
    }

  private:
    T      _values[MAXSIZE];
    size_t _size;
};

class DrumKit;

/*
struct SItcCommand
{
  private:
    bool            _notified;
    bool            _acked;

  public:
    EItcCommandType _type;

    union
    {
        VolumeLaws* _pVolumeLaws;
        DrumKit*    _pDrumkit;
    };



    SItcCommand():
      _notified(false),
      _acked(false),
      _type(CT_NONE){}

    bool isNotified() {return _notified;}
    bool isAcked()    {return _acked;}
    void notify()     {_notified = true; _acked = false;}
    void ack()        {if(_notified) { _notified = false; _acked = true; }}
    void reset()      {_notified = false; _acked = false;}

    void waitAck(uint32_t i_pollPeriod = 200)
    {
      while(!isAcked())
      {
        usleep(i_pollPeriod * 1000);
      }
      reset();
    }

    void waitNotify(uint32_t i_pollPeriod = 200)
    {
      while(!isNotified())
      {
        usleep(i_pollPeriod * 1000);
      }
    }

};

extern SItcCommand globalCommand;*/

#endif

/*
 * SmartVector.h
 *
 *  Created on: 18 déc. 2016
 *      Author: NEi-PC7
 */

//les constructeurs et destructeurs doivent etre appeles par l'utilisateur

#ifndef SRC_SMARTVECTOR_H_
#define SRC_SMARTVECTOR_H_

#include <string.h>

template <typename T>
class SmartVector
{
  public:
    SmartVector():
      _pData(NULL),
      _nElems(0),
      _maxElems(0){}

    virtual ~SmartVector()
    {
      free(_pData);
      _pData    = NULL;
      _nElems   = 0;
      _maxElems = 0;
    }

  public:
    virtual void reserve(size_t i_capacity)
    {
      if(i_capacity > _maxElems)
      {
        //free/malloc pour ne pas appeler les (con/de)structeurs
        T* newData = (T*)malloc(sizeof(T) * i_capacity);
        if(_maxElems != 0)
        {
          memcpy(newData, _pData, sizeof(T) * _nElems);
          free(_pData);
        }
        _pData    = newData;
        _maxElems = i_capacity;
      }
    }

    T& new_elem()
    {
      if(_nElems >= _maxElems)
      {
        reserve(_maxElems + 1);
      }
      return _pData[_nElems++];
    }

    virtual void pop_back()
    {
      if(_nElems != 0)
      {
        _nElems--;
      }
    }

    T& operator[](size_t i_index)
    {
      return _pData[i_index];
    }

    const T& at(size_t i_index) const
    {
      return _pData[i_index];
    }

    void set_new_size(size_t i_newSize)
    {
      if(i_newSize > _maxElems)
      {
        reserve(i_newSize);
        _nElems = i_newSize;
      }
    }

    void clear()
    {
      _nElems = 0;
    }

    T& front()              { return _pData[0];         }
    T& back()               { return _pData[_nElems-1]; }
    size_t size()     const { return _nElems;           }
    size_t max_size() const { return _maxElems;         }
    T* data()               { return _pData;            }


  protected:
    T*     _pData;
    size_t _nElems;
    size_t _maxElems;
};


//ATTENTION : avec un SmartObjectVector, pas d'objet ayant des membres pointeurs pointants sur eux-memes ou sur d'autres elements du vecteur !
// la contrainte vient du fait que lorsqu'on bouge la memoire allouee pour le vecteur, les pointeurs ne sont pas modifies
// donc apres deplacement, le pointeurs deviennent incorrects
template <typename T>
class SmartObjectVector : public SmartVector<T>
{
  public:
    SmartObjectVector(){}
    virtual ~SmartObjectVector()
    {
      clear_dctor();
    }

    virtual void reserve(size_t i_capacity)
    {
      if(i_capacity > this->_maxElems)
      {
        size_t oldMax = this->_maxElems;

        //changer la taille du vecteur de base
        SmartVector<T>::reserve(i_capacity);

        //construire les nouveaux
        for(size_t i = oldMax ; i < i_capacity ; i++)
        {
          T& ne = SmartVector<T>::operator[](i);
          //constructeur sur l'element deja alloue
          new (&ne) T;
        }
      }
    }

    T& new_elem_ctor()
    {
      T& ne = SmartVector<T>::new_elem();
      ne.T();
      return ne;
    }

    virtual void pop_back()
    {
      if(this->_nElems != 0)
      {
        this->_nElems--;
        this->_pData[this->_nElems].~T();
      }
    }

    void clear_dctor()
    {
      //appeler les desctructeurs de tout le monde
      for(size_t i = 0 ; i < this->_maxElems ; i++)
      {
        this->_pData[i].~T();
      }
      this->_nElems = 0;
    }

};

#endif /* SRC_SMARTVECTOR_H_ */

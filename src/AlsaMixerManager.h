/*
 * AlsaMixerManager.h
 *
 *  Created on: 25 sept. 2016
 *      Author: NEi-PC7
 */
 


#ifndef SRC_ALSAMIXERMANAGER_H_
#define SRC_ALSAMIXERMANAGER_H_

#include <iostream>
#include <map>
#include <list>
#include <stdint.h>

#ifndef BUILD_SIMU

#include <alsa/asoundlib.h>
#include <alsa/mixer.h>


class AlsaMixerManager
{
  public:
    struct SAlsaElemInfo
    {
        bool                    valid;
        float                   value;
        snd_ctl_elem_info_t *   info;
        snd_ctl_elem_id_t *     id;
        snd_ctl_elem_value_t *  control;
        snd_ctl_elem_type_t     type;
        long                    dB_min;
        long                    dB_max;
        int                     n_items;

        SAlsaElemInfo():
        valid(false),
        value(0.0f),
        info(NULL),
        id(NULL),
        control(NULL),
        type(SND_CTL_ELEM_TYPE_NONE),
        dB_min(0),
        dB_max(0),
        n_items(0)
        {}
    };
    typedef std::map<std::string, SAlsaElemInfo>   ElemMap;
    typedef std::pair<std::string, SAlsaElemInfo>  ElemMapPair;
    typedef std::list<std::string>                 StringList;
    typedef std::map<std::string, StringList >     GroupMap;

  private:
    snd_mixer_t* _handle;
    ElemMap      _elemMap;
    GroupMap     _groupMap;
    snd_ctl_t *  _ctl_handle;

  public:
  AlsaMixerManager();
  virtual ~AlsaMixerManager();

  public:
  void setElemValue(std::string i_elem, float i_value);
  void setGroupValue(std::string i_groupName, float i_value);
  void reset();
  const ElemMap& getElems() { return _elemMap;}
  void registerElem(std::string i_elemName, std::string i_groupName);

  float getElemValue(std::string i_elemName);
  float getGroupValue(std::string i_groupName);

  uint32_t enumValue(std::string);
};

#else

class AlsaMixerManager
{

  public:
  std::map<std::string, float> _mapGrpValues;
  std::map<std::string, float> _mapElemValues;
  std::map<std::string, std::string> _mapRegister;
    AlsaMixerManager()
    {
    }

    ~AlsaMixerManager()
    {
    }

    void registerElem(std::string si, std::string sv)
    {
      printf("Register elem %s = %s\n", si.c_str(), sv.c_str());
      _mapRegister[si] = sv;
    }

    void reset()
    {
    }

    void setGroupValue(std::string s, float f)
    {
      _mapGrpValues[s] = f;
      printf("set grp %s = %f\n", s.c_str(), f);
    }

    void setElemValue(std::string s, float f)
    {
      _mapElemValues[s] = f;
      printf("set elem %s = %f\n", s.c_str(), f);
    }

    uint32_t enumValue(std::string)
    {
      return 0;
    }

    float getGroupValue(std::string s)
    {
      for (std::map<std::string, std::string>::iterator a = _mapRegister.begin() ; a != _mapRegister.end() ; ++a)
      {
        if (a->second == s)
        {
          printf("get grp %s : %s = %f\n", s.c_str(), a->first.c_str(), _mapElemValues[a->first]);
          return _mapElemValues[a->first];
        }
      }

      printf("get grp %s INCONNU\n", s.c_str());
      return 0;
    }
};
#endif

#endif /* SRC_ALSAMIXERMANAGER_H_ */

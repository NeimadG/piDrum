/*
 * AlsaMixerManager.h
 *
 *  Created on: 25 sept. 2016
 *      Author: NEi-PC7
 */
#include <iostream>
#include <alsa/asoundlib.h>
#include <alsa/mixer.h>
#include <map>
#include <list>
#include <stdint.h>


#ifndef SRC_ALSAMIXERMANAGER_H_
#define SRC_ALSAMIXERMANAGER_H_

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

#endif /* SRC_ALSAMIXERMANAGER_H_ */

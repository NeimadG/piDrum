/*
 * AlsaMixerManager.cpp
 *
 *  Created on: 25 sept. 2016
 *      Author: NEi-PC7
 */

#ifndef BUILD_SIMU
#include "AlsaMixerManager.h"
#include "utils.h"
#include <vector>
#include <sstream>
#include "defs.h"

AlsaMixerManager::AlsaMixerManager()
{
  snd_mixer_open(&_handle, 0);
  snd_mixer_attach(_handle, "default");
  snd_mixer_selem_register(_handle, NULL, NULL);
  snd_mixer_load(_handle);

  int err = snd_ctl_open(&_ctl_handle, AUDIO_CARD_NAME, 0);
  if (err < 0)
  {
     fprintf(stderr, "Control %s open error: %s\n", AUDIO_CARD_NAME, snd_strerror(err));
  }
  else
  {
    LOG("Handle ouvert\n");
  }
}

AlsaMixerManager::~AlsaMixerManager()
{
  reset();
  snd_ctl_close(_ctl_handle);
  snd_mixer_close(_handle);
}

void AlsaMixerManager::reset()
{
  for(ElemMap::iterator it = _elemMap.begin() ; it != _elemMap.end() ; ++it)
  {
    snd_ctl_elem_info_free(it->second.info);
    snd_ctl_elem_id_free(it->second.id);
    snd_ctl_elem_value_free(it->second.control);
  }

  _elemMap.clear();
}

void AlsaMixerManager::registerElem(std::string i_elemName, std::string i_groupName)
{
  //LOG("Enregistrer l'element \"%s\" group \"%s\"\n",i_elemName.c_str(), i_groupName.c_str());
  if(_elemMap.find(i_elemName) == _elemMap.end())
  {
    SAlsaElemInfo info;
    info.value     = 0.0f;

    snd_ctl_elem_info_malloc(&info.info);
    snd_ctl_elem_id_malloc(&info.id);
    snd_ctl_elem_value_malloc(&info.control);

    snd_ctl_elem_id_set_interface(info.id, SND_CTL_ELEM_IFACE_MIXER);
    snd_ctl_elem_id_set_name(info.id, i_elemName.c_str());

    snd_ctl_elem_info_set_id(info.info, info.id);
    int err = snd_ctl_elem_info(_ctl_handle, info.info);
    if (err < 0)
    {
      fprintf(stderr, "Cannot find the given element from control %s\n", AUDIO_CARD_NAME);
      return;
    }

    snd_ctl_elem_info_get_id(info.info, info.id);
    info.type    = snd_ctl_elem_info_get_type(info.info);
    info.n_items = snd_ctl_elem_info_get_count(info.info);
    snd_ctl_elem_value_set_id(info.control, info.id);

    //LOG("snd_ctl_elem_info_get_type %d \"%s\"\n", (int)info.type, snd_ctl_elem_type_name(info.type));
    //LOG("snd_ctl_elem_info_get_count %d\n", info.n_items);
    //snd_ctl_get_dB_range(_ctl_handle, info.id, &info.dB_min, &info.dB_max);

    //LOG("typename %s\n", snd_ctl_elem_type_name(info.type));

    if(info.type == SND_CTL_ELEM_TYPE_BOOLEAN)
    {
      info.dB_min = 0;
      info.dB_max = 1;
    }
    else if(info.type == SND_CTL_ELEM_TYPE_INTEGER)
    {
      info.dB_min = snd_ctl_elem_info_get_min(info.info);
      info.dB_max = snd_ctl_elem_info_get_max(info.info);
    }
    else if(info.type == SND_CTL_ELEM_TYPE_ENUMERATED)
    {
      info.dB_min = 0;
      info.dB_max = 0;

    }

    //LOG("min %ld max %ld\n", info.dB_min, info.dB_max);

    //LOG("elem name %s index %d %f (%ld;%ld) %p\n", i_elemName.c_str(), info.index, info.value, info.max, info.min, info.elem);
    _elemMap.insert(ElemMapPair(i_elemName, info));

    _groupMap[i_groupName].push_back(i_elemName);
  }
}

void AlsaMixerManager::setElemValue(std::string i_elem, float i_value)
{
  ElemMap::iterator elem = _elemMap.find(i_elem);
  LOG("Positionner \"%s\" = %f\n", i_elem.c_str(), i_value);
  if(elem != _elemMap.end())
  {
    if(elem->second.type == SND_CTL_ELEM_TYPE_BOOLEAN)
    {
      bool bvalue = i_value == 0.0f ? false : true;
      for(int i = 0 ; i < elem->second.n_items ; i++)
      {
        snd_ctl_elem_value_set_boolean(elem->second.control, i, bvalue);
      }

      int err = snd_ctl_elem_write(_ctl_handle, elem->second.control);
      if(err < 0)
      {
        LOG("ERREUR de positionnement \"%s\" a la valeur %d (erreur %d \"%s\")\n", i_elem.c_str(), bvalue, err, snd_strerror(err));
      }


      //float confirmValPc = 100.0f * float(feedback - elem->second.min)/(elem->second.max - elem->second.min);
      elem->second.value = i_value;

      //printf("Mise a jour de \"%s\" = %f (%d)\n", i_elem.c_str(), i_value, err);
    }
    else if(elem->second.type == SND_CTL_ELEM_TYPE_ENUMERATED)
    {
      uint32_t value = static_cast<uint32_t>(i_value);
      for(int i = 0 ; i < elem->second.n_items ; i++)
      {
        snd_ctl_elem_value_set_enumerated(elem->second.control, i, value);
      }

      int err = snd_ctl_elem_write(_ctl_handle, elem->second.control);
      if(err < 0)
      {
        LOG("ERREUR de positionnement \"%s\" a la valeur %d (erreur %d \"%s\")\n", i_elem.c_str(), value, err, snd_strerror(err));
      }

      elem->second.value = i_value;
    }
    else
    {
      float interpValue = elem->second.dB_min + static_cast<long>((elem->second.dB_max - elem->second.dB_min) * 0.01f * i_value);

      //LOG("Postionner a %ld (%d/%d) %p\n", (long)interpValue, (int)elem->second.dB_min, (int)elem->second.dB_max, _ctl_handle);

      for(int i = 0 ; i < elem->second.n_items ; i++)
      {
        snd_ctl_elem_value_set_integer(elem->second.control, i, (long)interpValue);
      }

      int err = snd_ctl_elem_write(_ctl_handle, elem->second.control);
      if(err < 0)
      {
        LOG("ERREUR de positionnement \"%s\" a la valeur %f (erreur %d \"%s\")\n", i_elem.c_str(), i_value, err, snd_strerror(err));
      }


      //float confirmValPc = 100.0f * float(feedback - elem->second.min)/(elem->second.max - elem->second.min);
      elem->second.value = i_value;

      //printf("Mise a jour de \"%s\" = %f (%f, conf:%ld, %f), err=%d\n", i_elem.c_str(), i_value, interpValue, feedback, confirmValPc, err);

    }
  }
  else
  {
    LOG("ERREUR : impossible de trouver l'element \"%s\" pour le positionner a %f\n", i_elem.c_str(), i_value);
  }
}


float AlsaMixerManager::getElemValue(std::string i_elemName)
{
  float res = 0.0f;
  ElemMap::iterator iter = _elemMap.find(i_elemName.c_str());
  if(iter != _elemMap.end())
  {
    res = iter->second.value;
  }
  return res;
}


float AlsaMixerManager::getGroupValue(std::string i_groupName)
{
  float res = 0.0f;
  GroupMap::iterator iter = _groupMap.find(i_groupName);
  if(iter != _groupMap.end() && iter->second.size() != 0)
  {
    res = getElemValue(iter->second.front());
  }
  return res;
}


void AlsaMixerManager::setGroupValue(std::string i_groupName, float i_value)
{
  GroupMap::iterator iter = _groupMap.find(i_groupName);

  if(iter == _groupMap.end())
  {
    LOG("Impossible de trouve \"%s\" pour le positionner a %f\n", i_groupName.c_str(),i_value);
  }

  if(iter != _groupMap.end() && iter->second.size() != 0)
  {
    for(StringList::iterator sIter = iter->second.begin() ; sIter != iter->second.end() ; ++sIter)
    {
      setElemValue(*sIter, i_value);
    }
  }
}


uint32_t AlsaMixerManager::enumValue(std::string i_elemName)
{
  SAlsaElemInfo& info = _elemMap[i_elemName];
  snd_ctl_elem_info_set_item (info.info, 0);
  snd_ctl_elem_read  (_ctl_handle, info.control);
  return snd_ctl_elem_value_get_enumerated (info.control, 0);
}


#endif

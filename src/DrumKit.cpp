
#include "DrumKit.h"
#include "utils.h"
#include <algorithm>

DrumKit::DrumKit()
{
}

DrumKit::~DrumKit()
{
  for (PlayerList::iterator it=_itemList.begin(); it != _itemList.end(); ++it)
  {
    delete *it;
  }
}

void DrumKit::add(PlayerBase* i_pItem, const NoteList& i_notelist)
{
  if(i_pItem != NULL && i_notelist.size() != 0)
  {
    _itemList.push_back(i_pItem);
    for(NoteList::const_iterator iter = i_notelist.begin() ; iter != i_notelist.end() ; ++iter)
    {
      _noteMap[*iter].push_back(i_pItem);
      printf("Ajout sur la note 0x%02X\n", *iter);
    }
  }
}


void DrumKit::command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity)
{
  //LOG("Drumkit c=%02X n=%02x v=%02x\n", i_command, i_note, i_velocity);
  if(_noteMap[i_note].size() != 0)
  {
    for(PlayerList::iterator iter = _noteMap[i_note].begin() ; iter != _noteMap[i_note].end() ; ++iter)
    {
      (*iter)->command(i_command, i_note, i_velocity);
    }
  }
  else
  {
    printf("Aucune commande disponible pour 0x%02X, 0x%02X, 0x%02X\n", i_command, i_note, i_velocity);
  }
}

void DrumKit::getFrames(float* o_buffer, unsigned int i_count)
{
  for(PlayerList::iterator iter = _itemList.begin() ; iter != _itemList.end() ; ++iter)
  {
    (*iter)->getFrames(o_buffer, i_count);
  }
}

void DrumKit::deleteNoteMapping(PlayerBase* i_pItemToUnmap, NoteList& i_notelist)
{
  if(i_pItemToUnmap != NULL)
  {
    for(NoteList::iterator it = i_notelist.begin() ; it != i_notelist.end() ; ++it)
    {
      PlayerList::iterator itFind = std::find(_noteMap[*it].begin(), _noteMap[*it].end(), i_pItemToUnmap);
      if(itFind != _noteMap[*it].end())
      {
        printf("Suppression de la note %d\n", *it);
        _noteMap[*it].erase(itFind);
      }
      else
      {
        printf("L'item %s n'est pas mappe sur la note %d\n", i_pItemToUnmap->getName().c_str(), *it);
      }
    }
  }
}

void DrumKit::addNoteMapping(PlayerBase* i_pItemToMap, NoteList& i_notelist)
{
  if(i_pItemToMap != NULL)
  {
    printf("tenter de mapper %s sur %d note(s) : ", i_pItemToMap->getName().c_str(), uint32_t(i_notelist.size()));

    for(NoteList::iterator it = i_notelist.begin() ; it != i_notelist.end() ; ++it)
    {
      printf("%02X ", *it);
      _noteMap[*it].push_back(i_pItemToMap);
    }
    printf("\n");
  }
}

void DrumKit::deleteInstrument(const PlayerList::iterator& i_itemIter)
{
  if(i_itemIter != _itemList.end())
  {
    for(uint32_t i = 0 ; i < NOTE_MAP_COUNT ; i++)
    {
      //supprimer l'item mappe sur les notes
      PlayerList::iterator it = _noteMap[i].begin();
      while(it != _noteMap[i].end())
      {
        if(*it == *i_itemIter)
        {
          PlayerList::iterator oldIt = it;
          ++it;
          _noteMap[i].erase(oldIt);
        }
        else
        {
          ++it;
        }
      }
    }

    //supprimer l'item dans la liste des items
    PlayerList::iterator it = _itemList.begin();
    while(it != _itemList.end())
    {
      if(*it == *i_itemIter)
      {
        PlayerList::iterator oldIt = it;
        ++it;

        LOG("Suppression de l'instrument %s\n", (*oldIt)->getName().c_str());
        delete *oldIt;
        _itemList.erase(oldIt);
      }
      else
      {
        ++it;
      }
    }
  }
}

void DrumKit::setHiHatsLock(bool i_lock)
{
  for(PlayerList::iterator it =  _itemList.begin() ; it != _itemList.end() ; ++it)
  {
    if((*it)->getType() == INST_HIHAT)
    {
      HihatPlayer& hihat = *static_cast<HihatPlayer*>((*it));
      hihat._cymbalSounds.lock(i_lock);
    }
  }
}

void DrumKit::printInstrumentList()
{
  printf("Instruments : \n");
  for(PlayerList::iterator it = _itemList.begin() ; it != _itemList.end() ; ++it)
  {
    printf(" %s\n", (*it)->getName().c_str());
  }
}


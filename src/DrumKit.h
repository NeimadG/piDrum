

#ifndef __DrumKit__H
#define __DrumKit__H


#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "Types.h"
#include "ItemPlayer.h"


#define NOTE_MAP_COUNT 256

class DrumKit
{
  public:
    std::string _name;
    PlayerList  _itemList;

  private:
    PlayerList _noteMap[NOTE_MAP_COUNT];

  public:
    DrumKit();
    ~DrumKit();

    void add(PlayerBase* i_item, const NoteList& i_notelist);

    void command(const unsigned char i_command, const unsigned char i_note, const unsigned char i_velocity);

    void getFrames(float* o_buffer, unsigned int i_count);

    void deleteNoteMapping(PlayerBase* i_pItemToUnmap, NoteList& i_notelist);
    void addNoteMapping(PlayerBase* i_pItemToMap, NoteList& i_notelist);
    void deleteInstrument(const PlayerList::iterator& i_itemIter);

    void setHiHatsLock(bool i_lock);

    void printInstrumentList();
};

typedef std::auto_ptr<DrumKit> DrumKitAutoPtr;

#endif


#ifndef __Config_H_
#define __Config_H_

#include <stdlib.h>
#include <string>
#include <map>
#include <set>
#include <time.h>
#include <list>
#include <memory>
#include "Mutex.h"
#include "DrumKit.h"
#include "Types.h"

enum EItemType
{
  IT_NORMAL,
  IT_HIHAT,
  IT_CYMBAL,

  IT_UNKNOWN
};

EItemType itemTypeStringToType(std::string i_typeString);

class ItemConfigBase
{
  public:
    std::string   _name;
    EItemType     _type;
    std::string   _volumeLawName;
};

class StandardItem : public ItemConfigBase
{
  public:
    unsigned char _note;
    std::string   _soundFile;
    VolumeLaw&    _volumeLaw;

    StandardItem(VolumeLaw& i_volumeLaw):
      _note(0),
      _volumeLaw(i_volumeLaw)
    {}
};
typedef std::auto_ptr<StandardItem>   ItemStdAutoPtr ;

class HihatItem : public ItemConfigBase
{
  public:
    unsigned char  _pedalLevelNote;
    std::string    _soundFile;
    ItemStdAutoPtr _pedalHit;
};
typedef std::auto_ptr<HihatItem> ItemHHAutoPtr ;

typedef std::list<ItemConfigBase*> ItemConfList;
class DrumKitConf
{
  public:
    std::string  name;
    ItemConfList items;
    ~DrumKitConf()
    {
      for(ItemConfList::iterator iter = items.begin() ; iter != items.end() ; ++iter)
      {
        if(*iter != NULL)
        {
          delete *iter;
          *iter = NULL;
        }
      }
      items.clear();
    }
};

typedef std::auto_ptr<DrumKitConf> DrumKitConfAutoPtr ;

typedef std::list<DrumKitConfAutoPtr> DrumKitConfList;

class Config
{
  public:
    VolumeLawsAutoPtr _volumeLaws;
    DrumKitAutoPtr    _activeDrumKit;
};

typedef std::auto_ptr<Config> ConfigAutoPtr;

#endif

/*
 * Context.cpp
 *
 *  Created on: 22 d�c. 2016
 *      Author: NEi-PC7
 */

#include <sstream>
#include "Context.h"
#include "utils.h"
#include <fstream>
#include <../sndDefs.h>

ConfigAutoPtr globalConfig;

void SClickConfig::toPeriod(struct timeval& o_period)
{
    int64_t beat = (tempo * 1000000LL) * subdiv;

    TV_SET_US(o_period, ((60000000LL * 1000000LL) / beat));
}

void SClickConfig::mapSounds(SndDefVector& o_mapping)
{
  int sndIndex = 0;
  for(int i = 0 ; i < barLen ; i++)
  {
    float volume = 1.0f;
    for(int j = 0 ; j < subdiv ; j++)
    {
      o_mapping.push_back(SSoundDef(sndIndex, volume));
      sndIndex = 1;
      volume   = 0.3f;
    }
  }
}

Context* Context::_instance = NULL;

Context::Context(const std::string i_configfile):
  _baseFilepath(i_configfile),
  _saveProbable(false),
  _itemEditNoteId(0),
  _itemEditFadeDuration(0),
  _itemEditIndex(0),
  _itemEditSubIndex(0),
  _itemEditSubIndex2(0),
  _sourcePageIndex(0),
  _soundPreview(false),
  _useSynth(true),
  _configManagerQueue(-1),
  _serialTimeout(0),
  _sndPreviewTimeout(0),
  _hihatLockTimeout(0),
  _epipeCnt(0),
  _hiHatLockReady(true),
  _pendingHihatLockStatus(E_NONE),
  _previousHihatLockStatus(E_NONE),
  _recordState(E_STATE_STOP),
  _useAmbiance(false),
  _timeout(0),
  _useTimeout(false),
  _clearTimeout(false),
  _saveCounter(0)
{
  globalConfig.reset();

  _timeout = 0;
}

Context::~Context()
{
}

/*
void Context::setNewTimeout(uint32_t i_ms)
{
  _useTimeout = true;
  _timeout    = i_ms;

  _clearTimeout = false;
}

void Context::disableTimeout()
{
  _useTimeout   = false;
  _clearTimeout = true;
}*/

const ConfigAutoPtr& Context::getConfig()
{
  return globalConfig;
}


void Context::updateTopSelection(int32_t i_newSel)
{
  if(_instance != NULL)
  {
    _instance->_itemSelStack.pop_back();
    _instance->_itemSelStack.push_back(i_newSel);
  }
}

void Context::pushSelection(int32_t i_newSel)
{
  if(_instance != NULL)
  {
    _instance->_itemSelStack.push_back(i_newSel);
  }
}

void Context::popSelection()
{
  if(_instance != NULL)
  {
    _instance->_itemSelStack.pop_back();
  }
}

void Context::printSelection(const char* i_prefix)
{
  if(_instance != NULL)
  {
    std::ostringstream ostr;
    ostr << i_prefix;
    ostr << " (" <<  _instance->_itemSelStack.size() << ") ";
    std::string s;
    for(unsigned int i = 0 ; i < _instance->_itemSelStack.size() ; i++)
    {
      ostr << _instance->_itemSelStack[i] << " ";
    }
    LOG("%s\n", ostr.str().c_str());
  }
}


uint32_t Context::countInstruments()
{
  uint32_t nInst = 0;
  pugi::xml_node instNode;
  if(_currentKitNode)
  {
    instNode = _currentKitNode.first_child();

    //si le premier noeud n'est pas connu, en chercher un autre
    while(instNode)
    {
      if(    strcmp(instNode.name(),  "hihat_instrument" ) == 0
          || strcmp(instNode.name(),  "simple_instrument") == 0
          || strcmp(instNode.name(),  "pedal_instrument" ) == 0
          || strcmp(instNode.name(),  "group_instrument" ) == 0)
      {
        nInst++;
      }

      instNode = instNode.next_sibling();
    }
  }
  return nInst;
}


pugi::xml_node Context::firstInstrument(bool i_fromEnd)
{
  pugi::xml_node firstInst;
  if(_currentKitNode)
  {
    //recherche du premier instrument
    if(i_fromEnd)
    {
      firstInst = _currentKitNode.last_child();
    }
    else
    {
      firstInst = _currentKitNode.first_child();
    }

    //si le premier noeud n'est pas connu, en chercher un autre
    bool done = false;
    while(firstInst && !done)
    {
      if(   strcmp(firstInst.name(), "hihat_instrument" ) == 0
         || strcmp(firstInst.name(), "simple_instrument") == 0
         || strcmp(firstInst.name(), "pedal_instrument" ) == 0
         || strcmp(firstInst.name(), "group_instrument" ) == 0)
      {
        done = true;
      }
      else
      {
        if(i_fromEnd)
        {
          firstInst = firstInst.previous_sibling();
        }
        else
        {
          firstInst = firstInst.next_sibling();
        }
      }
    }
  }
  return firstInst;
}


pugi::xml_node Context::nextInstrument(pugi::xml_node i_node, bool i_forward)
{
  pugi::xml_node nextInst;
  if(i_node)
  {
    bool done = false;
    if(i_forward)
    {
      nextInst = i_node.next_sibling();
    }
    else
    {
      nextInst = i_node.previous_sibling();
    }

    while(nextInst && !done)
    {
      if(   strcmp(nextInst.name(), "hihat_instrument" ) == 0
         || strcmp(nextInst.name(), "simple_instrument") == 0
         || strcmp(nextInst.name(), "pedal_instrument" ) == 0
         || strcmp(nextInst.name(), "group_instrument" ) == 0)
      {
        done = true;
      }
      else
      {
        if(i_forward)
        {
          nextInst = nextInst.next_sibling();
        }
        else
        {
          nextInst = nextInst.previous_sibling();
        }
      }
    }
  }
  return nextInst;
}


void Context::load()
{
  //charger la config par defaut
  _configAPtr.reset(new Config());
  loadConfig(_baseFilepath, *(_configAPtr.get()));

  //appliquer la configuration initiale

  //lois de volume
  QMessage msgConfig;
  msgConfig.id = MID_SET_LOADED_VOLUMLAW;
  msgConfig.u.pData = reinterpret_cast<void*>(Context::getInstance()._configAPtr->_volumeLaws.release());
  qsend(Context::getInstance()._configManagerQueue, msgConfig);

  //kit
  msgConfig.id = MID_SET_LOADED_DRUMKIT;
  msgConfig.u.pData = reinterpret_cast<void*>(Context::getInstance()._configAPtr->_activeDrumKit.release());
  qsend(Context::getInstance()._configManagerQueue, msgConfig);

  //ambiance/effet
  applyCurrentEffect();

  //metronome
  createNewMetronome();
}

void Context::loadVolumeLaw(pugi::xml_node& i_node, SVolumeLaw& o_law)
{
  o_law.law.law.clear();
  o_law.name.clear();
  if(i_node.attribute("name"))
  {
    o_law.name = i_node.attribute("name").value();
  }
  else
  {
    o_law.name = "unnamed_law_X";
  }

  for (pugi::xml_node point = i_node.child("point"); point; point = point.next_sibling("point"))
  {
    if(point.attribute("velocity") && point.attribute("factor"))
    {
      o_law.law.law.insert(VolumeLaw::VolumeLawItemPair(point.attribute("velocity").as_uint(), point.attribute("factor").as_float()));
    }
  }
  if(o_law.law.law.size() == 0)
  {
    printf("ATTENTION : loi %s invalide\n", o_law.name.c_str());
  }
}


pugi::xml_node Context::findNoteNode(std::string i_noteId)
{
  pugi::xml_node node;
  if(_notesNode)
  {
    pugi::xml_node note = _notesNode.child("note");
    bool done = false;
    while(!done && note)
    {
      if(note.attribute("id") && i_noteId == note.attribute("id").as_string())
      {
        node = note;
        done = true;
      }

      note = note.next_sibling("note");
    }
  }

  return node;
}

std::string Context::findNewName(pugi::xml_node& i_rootNode, std::string i_baseName)
{
  bool done = false;
  int32_t counter = 0;
  std::string retString = "noname";
  while(!done)
  {
    bool found = false;

    std::ostringstream ostr;
    ostr << i_baseName << "_" << counter;

    pugi::xml_node_iterator item = i_rootNode.children().begin();

    while(!found && item != i_rootNode.children().end())
    {
      if(item->attribute("name") && ostr.str() == item->attribute("name").as_string())
      {
        found = true;
      }

      ++item;
    }

    if(!found)
    {
      retString = ostr.str();
      done = true;
    }

    counter++;
  }

  return retString;
}

std::string Context::findNote(uint8_t i_id)
{
  std::string noteName;
  if(_notesNode)
  {
    pugi::xml_node note = _notesNode.child("note");
    bool done = false;
    while(!done && note)
    {
      if(note.attribute("id"))
      {
        if(note.attribute("code"))
        {
          if(note.attribute("code").as_uint() == i_id)
          {
            done = true;
            noteName = note.attribute("id").as_string();
          }
        }
        else
        {
          for (pugi::xml_node input = note.child("input"); input; input = input.next_sibling("input"))
          {
            if(input.attribute("code") && input.attribute("code").as_uint() == i_id)
            {
              done = true;
              noteName = note.attribute("id").as_string();
            }
          }
        }
      }

      note = note.next_sibling("note");
    }
  }
  return noteName;
}

void Context::findNote(std::string i_noteid, NoteList& o_notes)
{
  if(_notesNode)
  {
    for (pugi::xml_node note = _notesNode.child("note"); note; note = note.next_sibling("note"))
    {
      if(note.attribute("id") && std::string(note.attribute("id").as_string()) == i_noteid)
      {
        if(note.attribute("code"))
        {
          o_notes.push_back(note.attribute("code").as_uint());
        }
        else
        {
          for (pugi::xml_node input = note.child("input"); input; input = input.next_sibling("input"))
          {
            if(input.attribute("code"))
            {
              o_notes.push_back(input.attribute("code").as_uint());
            }
          }
        }
      }
    }
  }
}

void Context::loadVolumeLaw(pugi::xml_node i_node, VolumeLaw& o_volLaw)
{
  o_volLaw.law.clear();
  if(i_node)
  {
    for (pugi::xml_node it = i_node.child("p"); it; it = it.next_sibling("p"))
    {
      unsigned char velocity;
      float volume;
      if(it.attribute("velocity") && it.attribute("volume"))
      {
        velocity = it.attribute("velocity").as_uint();
        volume   = it.attribute("volume").as_float();

        o_volLaw.law.insert(VolumeLaw::VolumeLawItemPair(velocity, volume));
      }
    }
  }
}

std::list<SoundPlayer*> Context::loadHihatLevel(pugi::xml_node& i_node, float i_pan, EStrategy i_strategy)
{
  std::list<SoundPlayer*> listeSndPlayers;

  //iterer les sons
  int32_t sndIdx = 0;
  for (pugi::xml_node itsnd = i_node.child("sound"); itsnd; itsnd = itsnd.next_sibling("sound"))
  {
    std::string path;
    if(itsnd.attribute("file"))
    {
      path = itsnd.attribute("file").as_string();
    }

    //preparer le son
    SoundItemAutoPtr sndItem(new SoundItem());
    if(sndItem->load(path.c_str()))
    {
      std::ostringstream ostr;
      ostr << path << "_" << sndIdx;
      SoundPlayer* pSndPlayer = new SoundPlayer(ostr.str(), sndItem, T_NORMAL, 0.0f);
      pSndPlayer->_volume = 1.0f;

      if(itsnd.attribute("volume"))
      {
        pSndPlayer->_volume = itsnd.attribute("volume").as_float();
      }

      pSndPlayer->updatePan(i_pan);
      listeSndPlayers.push_back(pSndPlayer);
    }
    sndIdx++;
  }

  // si le but est de jouer tous les sons à la fin, les fusionner
  if ((i_strategy == e_strategy_tous) && (listeSndPlayers.size() > 0))
  {
    std::list<SoundPlayer*>::iterator first = listeSndPlayers.begin();
    std::list<SoundPlayer*>::iterator it = first;
    std::advance(it, 1);
    while(it != listeSndPlayers.end())
    {
      (*first)->mix(*it);
      delete *it;
      ++ it;
    }

    std::list<SoundPlayer*> listeSndPlayersMix;
    listeSndPlayersMix.push_back(*first);
    listeSndPlayers = listeSndPlayersMix;
  }

  for (std::list<SoundPlayer*>::iterator it = listeSndPlayers.begin() ; it != listeSndPlayers.end() ; ++it)
  {
    (*it)->applyDecPower(POWER_RESOLUTION_SAMPLE_COUNT);
  }

  return listeSndPlayers;
}

HihatPlayer* Context::loadHihatInstrument(pugi::xml_node& i_node, NoteList& o_noteList)
{
  HihatPlayer* pPlayer = new HihatPlayer();

  //des attributs par defaut
  pPlayer->_name         = "hihat_instrument";
  pPlayer->_pan          = 0.5f;
  pPlayer->_volume       = 1.0f;

  //on commence par les attributs
  if(i_node.attribute("name"))
  {
    pPlayer->_name = i_node.attribute("name").as_string();
  }

  if(i_node.attribute("pan"))
  {
    pPlayer->_pan = i_node.attribute("pan").as_float();
  }

  if(i_node.attribute("volume"))
  {
    pPlayer->_volume = i_node.attribute("volume").as_float();
  }

  //on poursuit par la loi de volume
  loadVolumeLaw(i_node.child("volume_law"), pPlayer->_volumeLaw);

  //si la loi de volume est trop courte, on en met une par defaut
  if(pPlayer->_volumeLaw.law.size() < 2)
  {
    setDefaultVolumeLaw(pPlayer->_volumeLaw);
  }

  pPlayer->_volumeLaw.min = pPlayer->_volumeLaw.law.begin()->first;
  pPlayer->_volumeLaw.max = pPlayer->_volumeLaw.law.rbegin()->first;


  //ensuite on charge les cymbales
  pugi::xml_node cymbalsNode = i_node.child("cymbals");
  if(cymbalsNode)
  {
    //gerer les notes sources
    //notes de frappe
    if(cymbalsNode.attribute("hitnoteid"))
    {
      findNote(cymbalsNode.attribute("hitnoteid").as_string(), pPlayer->_hitNotes);
    }
    o_noteList.insert(o_noteList.end(), pPlayer->_hitNotes.begin(), pPlayer->_hitNotes.end());

    //niveau pedale
    NoteList noteList;
    if(cymbalsNode.attribute("levelnoteid"))
    {
      findNote(cymbalsNode.attribute("levelnoteid").as_string(), noteList);
      if(noteList.size() != 0)
      {
        pPlayer->_pedalNote =  noteList.front();
      }
    }
    o_noteList.push_back(pPlayer->_pedalNote);

    //niveau autolevel
    int32_t autolevelIndex     = -1;
    uint8_t autolevelThreshold = 0;
    bool    autolevelEnabled   = false;
    if(cymbalsNode.attribute("autolevel"))
    {
      autolevelIndex = cymbalsNode.attribute("autolevel").as_int();
    }
    if(cymbalsNode.attribute("autolevelthreshold"))
    {
      autolevelThreshold = cymbalsNode.attribute("autolevelthreshold").as_uint();
    }
    if(cymbalsNode.attribute("autolevelenabled"))
    {
      autolevelEnabled = cymbalsNode.attribute("autolevelenabled").as_bool();
    }


    //iterer les levels
    for (pugi::xml_node itlvl = cymbalsNode.child("level"); itlvl; itlvl = itlvl.next_sibling("level"))
    {
      HiHatSoundPlayer* pHiHatSndPlayer = new HiHatSoundPlayer("");

      pHiHatSndPlayer->_maxLevel = HIHAT_DEFAULT_PDL_LEVEL;
      if(itlvl.attribute("maxlvl"))
      {
        pHiHatSndPlayer->_maxLevel = itlvl.attribute("maxlvl").as_uint();
      }

      pPlayer->_cymbalSounds.insert(pHiHatSndPlayer->_maxLevel, pHiHatSndPlayer);

      pHiHatSndPlayer->_volume = 1.0f;
      if(itlvl.attribute("volume"))
      {
        pHiHatSndPlayer->_volume = itlvl.attribute("volume").as_float();
      }

      pHiHatSndPlayer->setStrategy(0);
      if(itlvl.attribute("strategy") && std::string(itlvl.attribute("strategy").as_string()) == "alea")
      {
        pHiHatSndPlayer->setStrategy(1);
      }

      std::list<SoundPlayer*> listSons = loadHihatLevel(itlvl, pPlayer->_pan, static_cast<EStrategy>(pHiHatSndPlayer->getStrategy()));

      for (std::list<SoundPlayer*>::iterator it = listSons.begin() ; it != listSons.end() ; ++it)
      {
        pHiHatSndPlayer->_sounds.push_back(*it);
      }
    }

    //faire ca apres car la validite depend du nombre de niveaux
    pPlayer->_cymbalSounds.setAutolevelRef(autolevelIndex);
    pPlayer->_cymbalSounds._autolevelThreshold = autolevelThreshold;
    pPlayer->_cymbalSounds._autolevelEnable    = autolevelEnabled;
  }

  //on supprime tout si ce n'est pas valide
  if(o_noteList.size() == 0 || (pPlayer->_cymbalSounds.size() == 0))
  {
    delete pPlayer;
    pPlayer = NULL;
  }
  return pPlayer;
}

void Context::setDefaultVolumeLaw(VolumeLaw& o_volumeLaw)
{
  o_volumeLaw.law.clear();
  o_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair(  0, 0.0f));
  o_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 32, 0.0625f));
  o_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 64, 0.25f));
  o_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 96, 0.5625f));
  o_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair(128, 1.0f));
}


void Context::buildXmlVolumeLaw(VolumeLaw& i_volumeLaw, pugi::xml_node& o_parentNode)
{
  pugi::xml_node xmlNode = o_parentNode.append_child("volume_law");
  xmlNode.append_attribute("min").set_value(i_volumeLaw.min);
  xmlNode.append_attribute("max").set_value(i_volumeLaw.max);
  for(VolumeLaw::VolumeLawMap::iterator it = i_volumeLaw.law.begin() ; it !=  i_volumeLaw.law.end() ; ++it)
  {
    pugi::xml_node point = xmlNode.append_child("p");
    point.append_attribute("velocity").set_value(it->first);
    point.append_attribute("volume").set_value(it->second);
  }
}

void Context::printVolumeLaw(VolumeLaw& i_vl)
{
  LOG("Loi min/max %d/%d\n", i_vl.min, i_vl.max);
  for(VolumeLaw::VolumeLawMap::iterator it = i_vl.law.begin(); it != i_vl.law.end() ; ++it)
  {
    printf("%d %f\n", it->first, it->second);
  }
}


GroupInstrument*  Context::loadGroupInstrument(pugi::xml_node& i_node, NoteList& o_noteList)
{
  GroupInstrument* pPlayer = new GroupInstrument();

  //des attributs par defaut
  pPlayer->_name         = "group_instrument";
  pPlayer->_pan          = 0.5f;
  pPlayer->_volume       = 1.0f;

  float fadeDuration     = 0.0f;

  //on commence par les attributs
  if(i_node.attribute("name"))
  {
    pPlayer->_name = i_node.attribute("name").as_string();
  }

  if(i_node.attribute("noteid"))
  {
    findNote(i_node.attribute("noteid").as_string(), o_noteList);
  }

  if(i_node.attribute("pan"))
  {
    pPlayer->_pan = i_node.attribute("pan").as_float();
  }

  if(i_node.attribute("volume"))
  {
    pPlayer->_volume = i_node.attribute("volume").as_float();
  }

  if(i_node.attribute("fade_duration"))
  {
    fadeDuration = i_node.attribute("fade_duration").as_float();
  }

  //on itere sur les groupes
  uint32_t grpId = 0;
  for (pugi::xml_node grpIt = i_node.child("group"); grpIt; grpIt = grpIt.next_sibling("group"))
  {
    grpId++;

    //un nouveau groupe (composant instrument simple)
    SimpleInstComponent* pSimpleInst = new SimpleInstComponent();

    //les attributs
    uint8_t min          = 0;
    uint8_t max          = 0x7F;
    pSimpleInst->_name   = "grp" + grpId;
    pSimpleInst->_volume = 1.0f;

    if(grpIt.attribute("name"))
    {
      pSimpleInst->_name = grpIt.attribute("name").as_string();
    }

    if(grpIt.attribute("volume"))
    {
      pSimpleInst->_volume = grpIt.attribute("volume").as_float();
    }

    if(grpIt.attribute("min"))
    {
      min = grpIt.attribute("min").as_uint();
    }

    if(grpIt.attribute("max"))
    {
      max = grpIt.attribute("max").as_uint();
    }

    //la loi de volume du groupe
    pSimpleInst->_volumeLaw.max = max;
    pSimpleInst->_volumeLaw.min = min;
    pugi::xml_node volNode = grpIt.child("volume_law");
    if(volNode)
    {
      for (pugi::xml_node it = volNode.child("p"); it; it = it.next_sibling("p"))
      {
        unsigned char velocity;
        float volume;
        if(it.attribute("velocity") && it.attribute("volume"))
        {
          velocity = it.attribute("velocity").as_uint();
          volume   = it.attribute("volume").as_float();

          pSimpleInst->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair(velocity, volume));
        }
      }
    }

    //si la loi de volume est trop courte, on en met une par defaut
    if(pPlayer->_volumeLaw.law.size() < 2)
    {
      setDefaultVolumeLaw(pPlayer->_volumeLaw);
    }

    //les sons du groupe
    pugi::xml_node soundsNode = grpIt.child("sounds");
    if(soundsNode)
    {
      for (pugi::xml_node it = soundsNode.child("sound"); it; it = it.next_sibling("sound"))
      {
        float   volume = 1.0f;
        std::string path;
        if(it.attribute("file"))
        {
          path = it.attribute("file").as_string();
        }

        if(it.attribute("volume"))
        {
          volume = it.attribute("volume").as_float();
        }

        //preparer le son
        SoundItemAutoPtr sndItem(new SoundItem());
        if(sndItem->load(path.c_str()))
        {
          //s'il le faut, charger une configuration d'attaque
          AttackTable attTable;
          pugi::xml_node attNode = it.child("attack");
          if(attNode)
          {
            loadAttack(attNode, attTable);
          }
          else
          {
            it.append_child("attack");
          }

          SimpleSoundPlayer* pSndPlayer = new SimpleSoundPlayer("", sndItem, T_NORMAL, fadeDuration);
          pSndPlayer->_minVelocity = 0;
          pSndPlayer->_maxVelocity = 0x7F;
          pSndPlayer->_volume      = volume;
          pSndPlayer->updatePan(pPlayer->_pan);
          pSndPlayer->setAttackTable(attTable);
          pSimpleInst->_soundList.push_back(pSndPlayer);

        }
      }
    }

    if(pSimpleInst->_soundList.size() == 0)
    {
      printf("ATTENTION : un groupe possede une liste d'instruments vide (%s %s)\n", pPlayer->_name.c_str(), pSimpleInst->_name.c_str());
      delete pSimpleInst;
    }
    else
    {
      pPlayer->_instruments.push_back(pSimpleInst);
    }
  }

  //on supprime tout si ce n'est pas valide
  if(o_noteList.size() == 0 || pPlayer->_instruments.size() == 0)
  {
    delete pPlayer;
    pPlayer = NULL;
  }

  return pPlayer;
}

void Context::loadAttack(pugi::xml_node i_node, AttackTable& o_attackLaw)
{
  if(i_node)
  {
    for (pugi::xml_node p = i_node.child("p"); p; p = p.next_sibling("p"))
    {
      if(p.attribute("t") && p.attribute("g0") && p.attribute("g128"))
      {
        o_attackLaw.push_back(SAttackTablePoint(p.attribute("t"   ).as_float(),
                                                p.attribute("g0"  ).as_float(),
                                                p.attribute("g128").as_float()));
      }
    }

    //Trois points sinon rien
    if(o_attackLaw.size() != 3)
    {
      o_attackLaw.clear();
    }
  }
}

void Context::attackLawToNode(const AttackTable& i_attackLaw, pugi::xml_node o_node)
{
  for(AttackTable::const_iterator it = i_attackLaw.begin() ; it != i_attackLaw.end() ; ++it)
  {
    pugi::xml_node node = o_node.append_child("p");
    node.append_attribute("t").set_value(it->ms);
    node.append_attribute("g0").set_value(it->gain_0);
    node.append_attribute("g128").set_value(it->gain_128);
  }
}

SimpleInstrument* Context::loadSimpleInstrument(pugi::xml_node& i_node, NoteList& o_noteList)
{
  SimpleInstrument* pPlayer = new SimpleInstrument();

  //des attributs par defaut
  pPlayer->_name         = "simple_instrument";
  pPlayer->_pan          = 0.5f;
  pPlayer->_volume       = 1.0f;
  pPlayer->_fadeDuration = 0.0f;


  //on commence par les attributs
  if(i_node.attribute("name"))
  {
    pPlayer->_name = i_node.attribute("name").as_string();
  }

  if(i_node.attribute("noteid"))
  {
    findNote(i_node.attribute("noteid").as_string(), o_noteList);
  }

  if(i_node.attribute("pan"))
  {
    pPlayer->_pan = i_node.attribute("pan").as_float();
  }


  if(i_node.attribute("volume"))
  {
    pPlayer->_volume = i_node.attribute("volume").as_float();
  }

  if(i_node.attribute("fade_duration"))
  {
    pPlayer->_fadeDuration = i_node.attribute("fade_duration").as_float();
  }

  //on poursuit par la loi de volume
  loadVolumeLaw(i_node.child("volume_law"), pPlayer->_volumeLaw);

  //si la loi de volume est trop courte, on en met une par defaut
  if(pPlayer->_volumeLaw.law.size() < 2)
  {
    pPlayer->_volumeLaw.law.clear();
    pPlayer->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair(  0, 0.0f));
    pPlayer->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 32, 0.0625f));
    pPlayer->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 64, 0.25f));
    pPlayer->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair( 96, 0.5625f));
    pPlayer->_volumeLaw.law.insert(VolumeLaw::VolumeLawItemPair(128, 1.0f));
  }

  pPlayer->_volumeLaw.min = pPlayer->_volumeLaw.law.begin()->first;
  pPlayer->_volumeLaw.max = pPlayer->_volumeLaw.law.rbegin()->first;

  //ensuite on charge les sons
  pugi::xml_node soundsNode = i_node.child("sounds");
  if(soundsNode)
  {
    if(soundsNode.attribute("strategy") &&
       std::string(soundsNode.attribute("strategy").as_string()) == "alea")
    {
      pPlayer->setStrategy(e_strategy_alea);
    }

    for (pugi::xml_node it = soundsNode.child("sound"); it; it = it.next_sibling("sound"))
    {
      uint8_t min    = 0;
      uint8_t max    = 0;
      float   volume = 1.0f;
      std::string path;
      if(it.attribute("file"))
      {
        path = it.attribute("file").as_string();
      }

      if(it.attribute("min"))
      {
        min = it.attribute("min").as_uint();
      }

      if(it.attribute("max"))
      {
        max = it.attribute("max").as_uint();
      }

      if(it.attribute("volume"))
      {
        volume = it.attribute("volume").as_float();
      }

      //charger la configuration de l'attaque
      pugi::xml_node attackNode = it.child("attack");
      AttackTable attTable;
      if(attackNode)
      {
        loadAttack(attackNode, attTable);
      }
      else
      {
        attackNode = it.append_child("attack");
      }

      //preparer le son
      SoundItemAutoPtr sndItem(new SoundItem());
      if(sndItem->load(path.c_str()))
      {
        SimpleSoundPlayer* pSndPlayer = new SimpleSoundPlayer("", sndItem, T_NORMAL, pPlayer->_fadeDuration);
        pSndPlayer->_minVelocity = min;
        pSndPlayer->_maxVelocity = max;
        pSndPlayer->_volume      = volume;
        pSndPlayer->updatePan(pPlayer->_pan);
        pSndPlayer->setAttackTable(attTable);

        pPlayer->_soundList.push_back(pSndPlayer);
      }
    }
  }



  //on supprime tout si ce n'est pas valide
  if(o_noteList.size() == 0 || pPlayer->_soundList.size() == 0)
  {
    delete pPlayer;
    pPlayer = NULL;
  }


  return pPlayer;
}


HiHatPedal* Context::loadHiHatPedal(pugi::xml_node& i_node, NoteList& o_noteList)
{
  HiHatPedal* pPlayer = new HiHatPedal();

  //des attributs par defaut
  pPlayer->_name         = "pedal_instrument";
  pPlayer->_pan          = 0.5f;
  pPlayer->_volume       = 1.0f;
  pPlayer->_fadeDuration = 0.0f;

  pPlayer->_pdlLevelMngr._openThreshold  = 0;
  pPlayer->_pdlLevelMngr._closeThreshold = 0;


  //on commence par les attributs
  if(i_node.attribute("name"))
  {
    pPlayer->_name = i_node.attribute("name").as_string();
  }

  if(i_node.attribute("noteid"))
  {
    findNote(i_node.attribute("noteid").as_string(), o_noteList);
    if(o_noteList.size() != 0)
    {
      pPlayer->_pedalNote =  o_noteList.front();
    }
  }

  if(i_node.attribute("pan"))
  {
    pPlayer->_pan = i_node.attribute("pan").as_float();
  }

  if(i_node.attribute("volume"))
  {
    pPlayer->_volume = i_node.attribute("volume").as_float();
  }

  //poursuivre avec la loi de declenchement
  pugi::xml_node mapNode = i_node.child("pedalMap");
  if(mapNode)
  {
    if(mapNode.attribute("close"))
    {
      pPlayer->_pdlLevelMngr._closeThreshold = mapNode.attribute("close").as_uint();
    }

    if(mapNode.attribute("open"))
    {
      pPlayer->_pdlLevelMngr._openThreshold = mapNode.attribute("open").as_uint();
    }

    for (pugi::xml_node it = mapNode.child("p"); it; it = it.next_sibling("p"))
    {
      float velocity;
      float volume;
      if(it.attribute("velocity") && it.attribute("volume"))
      {
        velocity = it.attribute("velocity").as_float();
        volume   = it.attribute("volume").as_float();

        pPlayer->_pdlLevelMngr._volumeLawf.law.insert(VolumeLawF::VolumeLawItemPair(velocity, volume));
      }
    }
  }

  pPlayer->_pdlLevelMngr._volumeLawf.min = 0;
  pPlayer->_pdlLevelMngr._volumeLawf.max = 1;

  //si la loi de declenchement est trop courte, desactiver
  if(pPlayer->_pdlLevelMngr._volumeLawf.law.size() < 2)
  {
    pPlayer->_pdlLevelMngr._openThreshold  = 0;
    pPlayer->_pdlLevelMngr._closeThreshold = 0;
  }
  else
  {
    pPlayer->_pdlLevelMngr._volumeLawf.min = pPlayer->_pdlLevelMngr._volumeLawf.law.begin()->first;
    pPlayer->_pdlLevelMngr._volumeLawf.max = pPlayer->_pdlLevelMngr._volumeLawf.law.rbegin()->first;
  }



  //ensuite charger les sons
  pugi::xml_node soundsNode = i_node.child("sounds");
  if(soundsNode)
  {
    for (pugi::xml_node it = soundsNode.child("sound"); it; it = it.next_sibling("sound"))
    {
      float   volume = 1.0f;
      std::string path;
      if(it.attribute("file"))
      {
        path = it.attribute("file").as_string();
      }

      if(it.attribute("volume"))
      {
        volume = it.attribute("volume").as_float();
      }

      //charger la configuration de l'attaque
      pugi::xml_node attackNode = it.child("attack");
      AttackTable attTable;
      if(!attackNode)
      {
        attackNode = it.append_child("attack");
      }

      //preparer le son
      SoundItemAutoPtr sndItem(new SoundItem());
      if(sndItem->load(path.c_str()))
      {
        SimpleSoundPlayer* pSndPlayer = new SimpleSoundPlayer("", sndItem, T_NORMAL, pPlayer->_fadeDuration);
        pSndPlayer->_minVelocity = 0;
        pSndPlayer->_maxVelocity = 0;
        pSndPlayer->_volume      = volume;
        pSndPlayer->updatePan(pPlayer->_pan);
        pSndPlayer->setAttackTable(attTable);

        pPlayer->_soundList.push_back(pSndPlayer);
      }
    }
  }



  //on supprime tout si ce n'est pas valide
  if(o_noteList.size() == 0 || pPlayer->_soundList.size() == 0)
  {
    delete pPlayer;
    pPlayer = NULL;
  }


  return pPlayer;
}

bool Context::setNewDrumkit(pugi::xml_node& i_node)
{
  bool success = false;
  DrumKitAutoPtr drumKitAPtr;
  loadDrumKit(i_node, drumKitAPtr);

  Context::getInstance()._currentKitName = i_node.attribute("name").as_string();

  if(drumKitAPtr.get())
  {
    QMessage msgConfig;
    msgConfig.id = MID_SET_LOADED_DRUMKIT;
    msgConfig.u.pData = reinterpret_cast<void*>(drumKitAPtr.release());
    success = qsend(Context::getInstance()._configManagerQueue, msgConfig);

    if(!success)
    {
      printf("Echec du chargement du nouveau kit %s\n", i_node.attribute("name").as_string());
      delete reinterpret_cast<DrumKit*>(msgConfig.u.pData);
    }
    else
    {
      _currentKitNode = i_node;
    }

    _kitsNode.attribute("default").set_value(i_node.attribute("name").as_string());

    //lorsque le kit est charge et envoye, MAJ effet
    checkCurrentEffect();
    applyCurrentEffect();
  }

  return success;
}


void Context::loadDrumKit(pugi::xml_node& i_node, DrumKitAutoPtr& o_kit)
{
  if(i_node)
  {
    o_kit.reset(new DrumKit());
    DrumKit& kit = *(o_kit.get());

    if(i_node.attribute("name"))
    {
      kit._name = i_node.attribute("name").value();
    }
    else
    {
      kit._name = "unnamed_kit";
    }

    for (pugi::xml_node_iterator item = i_node.children().begin(); item != i_node.children().end(); ++item)
    {
      NoteList noteList;
      if(strcmp(item->name(), "simple_instrument") == 0)
      {
        printf("Charger un simple_instrument\n");

        o_kit->add(loadSimpleInstrument(*item, noteList), noteList);
      }
      else if(strcmp(item->name(), "hihat_instrument") == 0)
      {
        printf("Charger un hihat_instrument\n");

        o_kit->add(loadHihatInstrument(*item, noteList), noteList);
      }
      else if(strcmp(item->name(), "group_instrument") == 0)
      {
        printf("Charger un group_instrument\n");

        o_kit->add(loadGroupInstrument(*item, noteList), noteList);
      }
      else if(strcmp(item->name(), "pedal_instrument") == 0)
      {
        printf("Charger un pedal_instrument\n");

        o_kit->add(loadHiHatPedal(*item, noteList), noteList);
      }
    }

    if(kit._itemList.size() == 0)
    {
      printf("ATTENTION : pas d'elment defini pour le kit %s\n", kit._name.c_str());
    }
  }
  else
  {
    printf("ATTENTION : noeud drumkits invalide.\n");
  }
}

void Context::loadVolumeLaws(pugi::xml_node i_node, Config& o_config)
{
  if(i_node)
  {
    o_config._volumeLaws.reset(new VolumeLaws);

    SVolumeLaw tempLaw;
    for (pugi::xml_node law = i_node.child("law"); law; law = law.next_sibling("law"))
    {
      loadVolumeLaw(law, tempLaw);

      o_config._volumeLaws->insert(VolumeLawPair(tempLaw.name, tempLaw.law));
    }

    if(o_config._volumeLaws->size() == 0)
    {
      printf("ATTENTION : pas de loi valide definie. Loi par defaut (x�)\n");
    }

    if(o_config._volumeLaws->find("default") == o_config._volumeLaws->end())
    {
      volumeLawInsertedPair p = o_config._volumeLaws->insert(VolumeLawPair("default", VolumeLaw()));
      VolumeLaw& defLaw = p.first->second;

      for(unsigned char i = 0 ; i <= 128 ; i += 16)
      {
        defLaw.law.insert(VolumeLaw::VolumeLawItemPair(i, ((float)i * (float)i) / 16384.0f));
      }
    }
  }
}


void Context::loadEqChannelConfig(pugi::xml_node i_equalizersNode, SEqContext& i_eqContext, std::string i_definitionNodeName, std::string i_paramNodeName)
{
  if(i_equalizersNode)
  {
    //charger la config
    pugi::xml_node definitionsNode = i_equalizersNode.child("config");
    if(definitionsNode)
    {
      i_eqContext.definitionNode = definitionsNode.child(i_definitionNodeName.c_str());

      //printf("Traitement %s\n", i_eqContext.definitionNode.name());
      for(pugi::xml_node eqChanNode = i_eqContext.definitionNode.child("channel") ; eqChanNode ; eqChanNode = eqChanNode.next_sibling("channel"))
      {
        for(pugi::xml_node chanNode = eqChanNode.child("chan") ; chanNode ; chanNode = chanNode.next_sibling("chan"))
        {
          if(chanNode.attribute("name"))
          {
            _alsaMixer.registerElem(chanNode.attribute("name").as_string(), eqChanNode.attribute("name").as_string());
          }
        }
      }

      //charger la config d'egalisation
      pugi::xml_node equsNode = i_equalizersNode.child("equalizers");

      i_eqContext.paramsNode = equsNode.child(i_paramNodeName.c_str());

      if(!i_eqContext.paramsNode.attribute("default"))
      {
        printf("ATTENTION : pas de config d'egalisation par defaut definie\n");
        i_eqContext.paramsNode.append_attribute("default").set_value("flat");
      }

      for(pugi::xml_node eqNode = i_eqContext.paramsNode.child("eq") ; eqNode ; eqNode = eqNode.next_sibling("eq"))
      {
        if(eqNode.attribute("name") && strlen(i_eqContext.paramsNode.attribute("default").as_string()) != 0 && std::string(eqNode.attribute("name").as_string()) == i_eqContext.paramsNode.attribute("default").as_string())
        {
          i_eqContext.currentNode = eqNode;
          //printf("Application de l'egalisation par defaut %s\n", i_eqContext.currentNode.attribute("name").as_string());
          handleEqSet(i_eqContext);
        }
      }
    }
  }
}

void Context::loadEqConfig(pugi::xml_node i_node)
{
  if(i_node)
  {
    _alsaMixer.reset();

    //charger la config
    _eqDefNode = i_node.child("config");

    if(!_eqDefNode)
    {
      _eqDefNode = i_node.append_child("config");
    }

    if(!_eqDefNode.child("equalizer_headset"))
    {
      _eqDefNode.append_child("equalizer_headset");
    }

    if(!_eqDefNode.child("equalizer_lineout"))
    {
      _eqDefNode.append_child("equalizer_lineout");
    }

    _eqParamsNode = i_node.child("equalizers");
    _eqParamsNode.print(std::cout);
    if(!_eqParamsNode)
    {
      _eqParamsNode = i_node.append_child("equalizers");
    }

    if(!_eqParamsNode.child("equalizers_lineout"))
    {
      _eqParamsNode.append_child("equalizers_lineout");
    }

    if(!_eqParamsNode.child("equalizers_headset"))
    {
      _eqParamsNode.append_child("equalizers_headset");
    }

    //les bandes communes (volumes, ...)
    //definitions
    _eqMixerLevel.definitionNode  = _eqDefNode.child("mixer_levels");
    _eqMixerLevel.currentNode     = _eqParamsNode.child("mixer_levels");
    for(pugi::xml_node eqChanNode = _eqMixerLevel.definitionNode.child("channel") ; eqChanNode ; eqChanNode = eqChanNode.next_sibling("channel"))
    {
      for(pugi::xml_node chanNode = eqChanNode.child("chan") ; chanNode ; chanNode = chanNode.next_sibling("chan"))
      {
        if(chanNode.attribute("name"))
        {
          _alsaMixer.registerElem(chanNode.attribute("name").as_string(), eqChanNode.attribute("name").as_string());
        }
      }

      //chercher un eventuel noeud switch
      pugi::xml_node s_node = eqChanNode.child("switch");
      if(s_node && s_node.attribute("name"))
      {
        std::string switchname = eqChanNode.attribute("name").as_string();
        switchname += "_switch";
        _alsaMixer.registerElem(std::string(s_node.attribute("name").as_string()), switchname.c_str());

        if(s_node.attribute("default"))
        {
          _alsaMixer.setGroupValue(switchname.c_str(), s_node.attribute("default").as_bool() ? 1.0f : 0.0f);
        }
      }
    }
    handleEqSet(_eqMixerLevel);

    _lineInConfNode = _eqDefNode.child("line_in");
    _listeConfLineIn.clear();

    std::list<std::string> listeGaucheDroite;
    listeGaucheDroite.push_back("L");
    listeGaucheDroite.push_back("R");
    for(pugi::xml_node chanNode = _lineInConfNode.child("chan") ; chanNode ; chanNode = chanNode.next_sibling("chan"))
    {
      if(chanNode.attribute("name"))
      {
        _alsaMixer.registerElem(chanNode.attribute("name").as_string(), _lineInConfNode.name());

        _listeConfLineIn.push_back(chanNode.attribute("name").as_string());

        // Au démarrage, l'entrée ligne (L/R) va sur LHPF1/2 (entrée 1)
        // Du fait du script de conf initial
        // Mémoriser les valeurs de configuration pour les réutiliser ensuite
        // TODO : pas réussi à sélectionner les entrées pour LHPF1/2 avec les noms de canaux (d'ou la méthode choisie)

        if (listeGaucheDroite.size() != 0)
        {
          _associationLRLineIn[listeGaucheDroite.front()] = _alsaMixer.enumValue(chanNode.attribute("name").as_string());
          listeGaucheDroite.pop_front();
        }
      }
    }

    //sauvegarder le noeud indiquant la configuration de l'entrée
    _lineInDefNode  = _eqParamsNode.child("line_in");

    // Appliquer la configuration
    std::string routageLineIn = _lineInDefNode.attribute("value").as_string();
    uint32_t c1, c2;
    if (routageLineIn == "RR")
    {
      c1 = _associationLRLineIn["R"];
      c2 = _associationLRLineIn["R"];
    }
    else if (routageLineIn == "LL")
    {
      c1 = _associationLRLineIn["L"];
      c2 = _associationLRLineIn["L"];
    }
    else
    {
      c1 = _associationLRLineIn["L"];
      c2 = _associationLRLineIn["R"];
    }

    _alsaMixer.setElemValue(_listeConfLineIn[0], c1);
    _alsaMixer.setElemValue(_listeConfLineIn[1], c2);


    //configuration

    //les bandes specifiques (definitions et configurations)
    _eqHeadsetContext.bandSuffix = "_hs";
    _eqLineoutContext.bandSuffix = "_lo";
    loadEqChannelConfig(i_node, _eqHeadsetContext, "equalizer_headset", "equalizers_headset");
    loadEqChannelConfig(i_node, _eqLineoutContext, "equalizer_lineout", "equalizers_lineout");
  }
}

void Context::changeEffect(bool i_next)
{
  if(_effectNode)
  {
    if(!_currentEffectNode)
    {
      _currentEffectNode = _effectNode.child("effect");
      if(!_currentEffectNode)
      {
        _currentEffectNode = _effectNode.append_child("effect");
        _currentEffectNode.append_attribute("name").set_value(findNewName(_effectNode, "effet_").c_str());
      }
    }
    else if(i_next)
    {
      _currentEffectNode = _currentEffectNode.next_sibling("effect");
    }
    else
    {
      _currentEffectNode = _currentEffectNode.previous_sibling("effect");
    }

    if(!_currentEffectNode)
    {
      _currentEffectNode = _effectNode.child("effect");
    }

    checkCurrentEffect();
    applyCurrentEffect();
  }
}

void Context::checkCurrentEffect()
{
  if(_currentEffectNode)
  {
    if(!_currentEffectNode.attribute("roomsize"))
    {
      _currentEffectNode.append_attribute("roomsize").set_value(0);
    }

    if(!_currentEffectNode.attribute("damping"))
    {
      _currentEffectNode.append_attribute("damping").set_value(0);
    }

    if(!_currentEffectNode.attribute("width"))
    {
      _currentEffectNode.append_attribute("width").set_value(0);
    }

    if(!_currentEffectNode.attribute("mix"))
    {
      _currentEffectNode.append_attribute("mix").set_value(0);
    }

    if(!_currentEffectNode.attribute("attack_gain"))
    {
      _currentEffectNode.append_attribute("attack_gain").set_value(0);
    }

    if(!_currentEffectNode.attribute("attack_duration"))
    {
      _currentEffectNode.append_attribute("attack_duration").set_value(0);
    }

    //verifier les formats des effets des instruments
    if(_currentKitNode)
    {
//      LOG("Charger les effets pour %s\n", _currentEffectNode.attribute("name").as_string());
      for(pugi::xml_node_iterator node = _currentKitNode.children().begin() ; node != _currentKitNode.children().end() ; ++node)
      {
//        LOG("Verification de %s\n", node->name());
        pugi::xml_node effectsNode = node->child("effects");
        if(!effectsNode)
        {
          effectsNode = node->append_child("effects");
        }

        pugi::xml_node effNode = findNodeByName(effectsNode, "effect", _currentEffectNode.attribute("name").as_string());

        if(!effNode)
        {
          effNode = effectsNode.append_child("effect");
          effNode.append_attribute("name").set_value(_currentEffectNode.attribute("name").as_string());
//          LOG("Nouveau nom : %s\n", _currentEffectNode.attribute("name").as_string());
        }
        else
        {
          LOG("Effet trouve : %s\n", effNode.attribute("name").as_string());
        }

        if(!effNode.attribute("attack_gain"))
        {
          effNode.append_attribute("attack_gain").set_value(0.0f);
        }

        if(!effNode.attribute("attack_duration"))
        {
          effNode.append_attribute("attack_duration").set_value(0);
        }

        if(!effNode.attribute("use"))
        {
          effNode.append_attribute("use").set_value(false);
        }

        if(!effNode.attribute("use_eq"))
        {
          effNode.append_attribute("use_eq").set_value(false);
        }

        if(!effNode.attribute("eq_b1"))
        {
          effNode.append_attribute("eq_b1").set_value(1.0f);
        }

        if(!effNode.attribute("eq_b2"))
        {
          effNode.append_attribute("eq_b2").set_value(1.0f);
        }

        if(!effNode.attribute("eq_b3"))
        {
          effNode.append_attribute("eq_b3").set_value(1.0f);
        }
      }
    }
    else
    {
      LOG("Le kit n'est pas charge\n");
    }
  }
  else
  {
    _effectNode.attribute("useeffect").set_value(false);
  }
}

void Context::applyInstrumentsEffect()
{
  uint32_t instrumentIndex = 0;
  uint32_t msgCnt          = 0;
  for(pugi::xml_node_iterator instNode = _currentKitNode.children().begin() ; instNode != _currentKitNode.children().end() ; ++instNode)
  {
    if(   strcmp("hihat_instrument",  instNode->name()) == 0
       || strcmp("group_instrument",  instNode->name()) == 0
       || strcmp("pedal_instrument",  instNode->name()) == 0
       || strcmp("simple_instrument", instNode->name()) == 0)
    {
      if(instNode->child("effects"))
      {
        pugi::xml_node effectNode = findNodeByName(instNode->child("effects"), "effect", _currentEffectNode.attribute("name").as_string());
        if(effectNode)
        {
          //MAJ attaque
          updateInstrumentAttackFactor(instrumentIndex,
                                       effectNode.attribute("use").as_bool(),
                                       effectNode.attribute("attack_gain").as_float(),
                                       effectNode.attribute("attack_duration").as_uint());

          //MAJ eq
          applyInstEq(instrumentIndex,
                      effectNode.attribute("use_eq").as_bool(),
                      effectNode.attribute("eq_b1").as_float(),
                      effectNode.attribute("eq_b2").as_float(),
                      effectNode.attribute("eq_b3").as_float());


          //repartir les messages dans le temps (pas plus de 3 messages a la fois)
          if(msgCnt % 3 == 0 && msgCnt != 0)
          {
            usleep(15000);
          }
          msgCnt++;
        }
        else
        {
          LOG("impossible de trouver l'effet associe %s dans\n", _currentEffectNode.attribute("name").as_string());
          instNode->child("effects").print(std::cout);
        }
      }

      instrumentIndex++;
    }
  }
}


void Context::applyInstEq(uint32_t i_instOffset, bool i_use, float i_b1, float i_b2, float i_b3)
{
  QMessage msg;

  msg.id  = MID_SET_INST_EQ;

  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->u1.i32 = i_use ? 1 : 0;
  pUpdtMsg->floatVect.push_back(i_b1);
  pUpdtMsg->floatVect.push_back(i_b2);
  pUpdtMsg->floatVect.push_back(i_b3);
  pUpdtMsg->indexList.push_back(i_instOffset);
  pUpdtMsg->indexList.push_back(0);
  pUpdtMsg->indexList.push_back(0);
  msg.u.pData = pUpdtMsg;

  if(!qsend(Context::getInstance()._configManagerQueue, msg))
  {
    delete pUpdtMsg;
  }
}

void Context::applyCurrentEffect()
{
  QMessage msg;
  if(_currentEffectNode)
  {
    msg.id  = MID_SET_FREEVERB_DAMPING;
    msg.u.f = _currentEffectNode.attribute("damping").as_float();
    qsend(Context::getInstance()._configManagerQueue, msg);

    msg.id  = MID_SET_FREEVERB_SIZE;
    msg.u.f = _currentEffectNode.attribute("roomsize").as_float();
    qsend(Context::getInstance()._configManagerQueue, msg);

    msg.id  = MID_SET_FREEVERB_WIDTH;
    msg.u.f = _currentEffectNode.attribute("width").as_float();
    qsend(Context::getInstance()._configManagerQueue, msg);

    msg.id  = MID_SET_FREEVERB_MIX;
    msg.u.f = _currentEffectNode.attribute("mix").as_float();
    qsend(Context::getInstance()._configManagerQueue, msg);

    setDefaultAttackFactors();

    //mettre a jour les attaques instruments
    applyInstrumentsEffect();
  }
  else
  {
    _effectNode.attribute("useeffect").set_value(false);
  }

  msg.id  = MID_ENABLE_AMBIANCE;
  _useAmbiance = _effectNode.attribute("useeffect").as_bool();
  msg.u.i = _useAmbiance ? 1 : 0;
  qsend(Context::getInstance()._configManagerQueue, msg);
}

void Context::loadClick(pugi::xml_node& i_node)
{
  _clickNode = i_node.child("metronome");

  if(!_clickNode)
  {
    _clickNode = i_node.append_child("metronome");
  }

  if(!_clickNode.attribute("vol"))
  {
    _clickNode.append_attribute("vol").set_value(100);
  }
  else
  {
    _clickConfig.volume = _clickNode.attribute("vol").as_int();
  }

  if(!_clickNode.attribute("tempo"))
  {
    _clickNode.append_attribute("tempo").set_value(_clickConfig.tempo);
  }
  else
  {
    _clickConfig.tempo = _clickNode.attribute("tempo").as_int();
  }

  if(!_clickNode.attribute("subdiv"))
  {
    _clickNode.append_attribute("subdiv").set_value(_clickConfig.subdiv);
  }
  else
  {
    _clickConfig.subdiv = _clickNode.attribute("subdiv").as_int();
  }

  if(!_clickNode.attribute("bar_length"))
  {
    _clickNode.append_attribute("bar_length").set_value(_clickConfig.barLen);
  }
  else
  {
    _clickConfig.barLen = _clickNode.attribute("bar_length").as_int();
  }

  if(!_clickNode.attribute("profile"))
  {
    _clickNode.append_attribute("profile").set_value((int)_clickConfig.profile);
  }
  else
  {
    _clickConfig.profile = (SClickConfig::EClickProfile)_clickNode.attribute("profile").as_int();
    if(_clickNode.attribute("profile").as_int() > (int)SClickConfig::E_CLICK_NUM)
    {
      _clickConfig.profile = (SClickConfig::EClickProfile)((int)SClickConfig::E_CLICK_NUM - 1);
    }
  }

  _clickConfig.activated = false;
}


void Context::toggleMetronome()
{
  _clickConfig.activated = !_clickConfig.activated;

  QMessage msg;
  msg.id = MID_SET_CLICK_ACTIVATE;
  msg.u.i = _clickConfig.activated ? 1 : 0;
  qsend(Context::getInstance()._configManagerQueue, msg);
}

void Context::createNewMetronome()
{
  Click* pClick = new Click();

  switch(_clickConfig.profile)
  {
    default:
    case SClickConfig::E_CLICK:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click2H.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));

        sndAutoPtr.reset(new SoundItem);
        sndAutoPtr->load("snds/clicks/click2.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;

    case SClickConfig::E_CLICK2:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click1.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;

    case SClickConfig::E_CLICK3:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click3H.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));

        sndAutoPtr.reset(new SoundItem);
        sndAutoPtr->load("snds/clicks/click3.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;


    case SClickConfig::E_CLICK4:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click4.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;

    case SClickConfig::E_CLICK5:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click5.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;


    case SClickConfig::E_CLICK6:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click6H.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));

        sndAutoPtr.reset(new SoundItem);
        sndAutoPtr->load("snds/clicks/click6.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;

    case SClickConfig::E_CLICK7:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click7.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;


    case SClickConfig::E_CLICK8:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click8.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;


    case SClickConfig::E_CLICK9:
      {
        SoundItemAutoPtr sndAutoPtr(new SoundItem);
        sndAutoPtr->load("snds/clicks/click9.wav", SoundItem::E_CP_NONE, 0);
        pClick->addSound(new SoundPlayer("", sndAutoPtr, T_NORMAL, 300));
      }
      break;
  }

  SndDefVector soundMapping;
  _clickConfig.mapSounds(soundMapping);
  pClick->setSoundMapping(soundMapping);
  struct timeval period;
  _clickConfig.toPeriod(period);
  pClick->setBeatPeriod(period);
  pClick->_clickVolume = (float)_clickConfig.volume / 100.0f;

  pClick->activate(_clickConfig.activated);

  QMessage msg;
  msg.id = MID_SET_CLICK;
  msg.u.pData = pClick;
  if(!qsend(Context::getInstance()._configManagerQueue, msg))
  {
    delete pClick;
  }
}

void Context::loadEffect(pugi::xml_node& i_node)
{
  LOG("Chargement des effets\n");
  _effectNode = i_node.child("effects");

  //un noeud invalide
  _currentEffectNode = pugi::xml_node();

  if(!_effectNode)
  {
    _effectNode = i_node.append_child("effects");
    _effectNode.append_attribute("useeffect").set_value(false);
    _effectNode.append_attribute("active").set_value("");
  }
  else
  {
    if(!_effectNode.attribute("useeffect"))
    {
      _effectNode.append_attribute("useeffect").set_value(false);
    }

    if(!_effectNode.attribute("active"))
    {
      //tenter de selectionner le premier
      pugi::xml_node firstEffect = _effectNode.child("effect");
      if(firstEffect && firstEffect.attribute("name") && strlen(firstEffect.attribute("name").as_string()) != 0)
      {
        _effectNode.append_attribute("active").set_value(firstEffect.attribute("name"));
      }
      else
      {
        _effectNode.append_attribute("active").set_value("");
        _effectNode.attribute("useeffect").set_value(false);
      }
    }

    //s'il y a un effet selectionne, le chercher
    if(strlen(_effectNode.attribute("active").as_string()) != 0)
    {

      LOG("Effet actif : %s\n", _effectNode.attribute("active").as_string());
      _currentEffectNode = findNodeByName(_effectNode, "effect", _effectNode.attribute("active").as_string());

      if(!_currentEffectNode)
      {
        LOG("Effet actif non trouve\n");
        _effectNode.attribute("useeffect").set_value(false);

        _currentEffectNode = _effectNode.child("effect");
      }

      checkCurrentEffect();
    }
  }

  _useAmbiance = _effectNode.attribute("useeffect").as_bool();
}


void Context::renameEffect(std::string i_newName)
{
  std::string oldName = Context::getInstance()._currentEffectNode.attribute("name").as_string();
  Context::getInstance()._currentEffectNode.attribute("name").set_value(i_newName.c_str());

  if(_kitsNode)
  {
    for(pugi::xml_node_iterator kitNode = _kitsNode.children().begin() ; kitNode != _kitsNode.children().end() ; ++kitNode)
    {
      for(pugi::xml_node_iterator instNode = kitNode->children().begin() ; instNode != kitNode->children().end() ; ++instNode)
      {
        pugi::xml_node effectsNode = instNode->child("effects");
        if(effectsNode)
        {
          pugi::xml_node effNode = findNodeByName(effectsNode, "effect", oldName);
          effNode.attribute("name").set_value(i_newName.c_str());
        }
      }
    }
  }
}

void Context::loadConfig(std::string i_filePath, Config& o_config)
{
  if(_xmlDocument.load_file(i_filePath.c_str()))
  {
    //noeud config
    pugi::xml_node confNode = _xmlDocument.child("config");
    if(confNode)
    {
      //parser les lois de volume
      _volumeLawNode = confNode.child("volumelaws");
      loadVolumeLaws(_volumeLawNode, o_config);

      //sauver la definition des notes
      _notesNode = confNode.child("notes");
      if(!_notesNode)
      {
        printf("ERREUR : aucune note definie\n");
      }

      //chercher le kit par defaut
      _currentKitName.clear();
      _kitsNode = confNode.child("drumkits");
      if(_kitsNode)
      {
        //active-t-on la synthese ? oui par defaut
        Context::getInstance()._useSynth = true;
        if(_kitsNode.attribute("enable_kit"))
        {
          Context::getInstance()._useSynth = _kitsNode.attribute("enable_kit").as_bool();
        }

        //le premier kit
        pugi::xml_node firstKit   = _kitsNode.child("drumkit");
        pugi::xml_node currentKit = firstKit;
        pugi::xml_node selectedKit;

        if(_kitsNode.attribute("default"))
        {
          std::string defaultName = _kitsNode.attribute("default").as_string();

          while(currentKit && !selectedKit)
          {
            if(currentKit.attribute("name") && currentKit.attribute("name").as_string() == defaultName)
            {
              selectedKit = currentKit;
            }
            else
            {
              currentKit = currentKit.next_sibling("drumkit");
            }
          }

          if(!selectedKit)
          {
            selectedKit = firstKit;
          }
        }
        else
        {
          printf("ATTENTION : pas de kit par defaut defini\n");
          selectedKit = firstKit;
        }

        loadDrumKit(selectedKit, o_config._activeDrumKit);

        _currentKitName = selectedKit.attribute("name").as_string();
        _currentKitNode = selectedKit;
      }
      else
      {
        printf("ERREUR : aucun kit trouve dans %s\n", i_filePath.c_str());
      }

      //charger l'effet
      loadEffect(confNode);

      //charger la configuration metronome
      loadClick(confNode);

      //pointer les infos pour l'enregistrement
      _recordNode = confNode.child("record");
      if(!_recordNode)
      {
        _recordNode = confNode.append_child("record");
        _recordNode.append_attribute("vol").set_value(1.0f);
      }

      //charger la config d'egalisation
      pugi::xml_node eqsNode = confNode.child("equalizers");
      loadEqConfig(eqsNode);
    }
    else
    {
      printf("ERREUR : impossible de trouver le noeud config dans %s\n", i_filePath.c_str());
    }
  }
  else
  {
    printf("ERREUR : impossible de charger %s\n", i_filePath.c_str());
  }
}

void Context::handleEqSet(SEqContext& i_context)
{
  //printf("Application de l'egaliseur %s\n", i_context.currentNode.attribute("name").as_string());

  //verifier que toutes les bandes de la config sont presentes dans l'egaliseur
  for(pugi::xml_node confBand = i_context.definitionNode.child("channel") ; confBand ; confBand = confBand.next_sibling("channel"))
  {
    pugi::xml_node n = findNodeByName(i_context.currentNode, "band", confBand.attribute("name").as_string());

    if(!n && confBand.attribute("name") && strlen(confBand.attribute("name").as_string()) != 0)
    {
      n = i_context.currentNode.append_child("band");
      n.append_attribute("name").set_value(confBand.attribute("name").as_string());
      n.append_attribute("value").set_value(0);
    }
  }

  for(pugi::xml_node band = i_context.currentNode.child("band") ; band ; band = band.next_sibling("band"))
  {
    if(band.attribute("name") && band.attribute("value"))
    {
      //rechercher la bande dans la config
      for(pugi::xml_node confBand = i_context.definitionNode.child("channel") ; confBand ; confBand = confBand.next_sibling("channel"))
      {
        if(confBand.attribute("name") && std::string(confBand.attribute("name").as_string()) == band.attribute("name").as_string())
        {
          for(pugi::xml_node confChan = confBand.child("chan") ; confChan ; confChan = confChan.next_sibling("chan"))
          {
            if(confChan.attribute("name"))
            {
              _alsaMixer.setElemValue(confChan.attribute("name").as_string(), band.attribute("value").as_float());
            }
          }
        }
      }
    }
    else
    {
      printf("Manque des attributs dans le noeud\n");
    }
  }
}


void Context::selectKit(pugi::xml_node& i_node)
{
  if(i_node)
  {
    _currentKitNode = i_node;
    _currentKitName = _currentKitNode.attribute("name").as_string();

    _configAPtr.reset(new Config());
    loadVolumeLaws(_volumeLawNode, *(_configAPtr.get()));

    loadDrumKit(Context::getInstance()._currentKitNode,  _configAPtr->_activeDrumKit);
  }
}

void Context::saveConfigFile()
{
  std::fstream cfgFile(Context::getInstance()._baseFilepath.c_str(), std::fstream::out);
  if(cfgFile.is_open())
  {
    _xmlDocument.print(cfgFile);
  }
}


void Context::handleSaveBtnEvt()
{
  _saveCounter  = 0;
  _saveProbable = true;
}

void Context::updateEffect(bool i_useAmbiance)
{
  _useAmbiance = i_useAmbiance;

  QMessage msg;
  msg.id = MID_ENABLE_AMBIANCE;
  msg.u.i = _useAmbiance ? 1 : 0;

  qsend(_configManagerQueue, msg);

  //mettre a jour l'XML
  _effectNode.attribute("useeffect").set_value(_useAmbiance);

  //mettre a jour les facteurs d'attaque
  setDefaultAttackFactors();

  //mettre a jour les attaques des instruments
  applyInstrumentsEffect();
}

void Context::computeAttackFactors(float i_gain, uint32_t i_duration, VectorFloat& o_factors)
{
  //nombre de facteur
  uint32_t nItems = (RATE * i_duration) / 1000;
  o_factors.clear();
  o_factors.resize(2 * nItems, 0.0f);

  for(uint32_t i = 0 ; i < nItems ; i++)
  {
    float f = pow(10.0f, i_gain * 0.1f * (1.0f - (float(i)/float(nItems))));
    o_factors[2*i    ] = f;
    o_factors[2*i + 1] = f;
  }
}

void Context::setDefaultAttackFactors()
{
  if(_currentEffectNode)
  {
    QMessage msg;
    msg.id           = MID_SET_ATTACK_FACTORS;
    msg.u.pData      = NULL;
    VectorFloat* att = NULL;
    float gain  = _currentEffectNode.attribute("attack_gain").as_float();
    uint32_t ms = _currentEffectNode.attribute("attack_duration").as_uint();

    LOG("Attack %f dB, %d ms, use  %d\n", gain, ms, _useAmbiance);
    if(gain != 0.0f && ms != 0 && _useAmbiance == true)
    {
      att = new VectorFloat;
      computeAttackFactors(gain, ms, *att);
    }

    msg.u.pData = att;
    if(qsend(_configManagerQueue, msg) == false && att != NULL)
    {
      delete att;
    }
  }
}

void Context::updateInstrumentAttackFactor(uint32_t i_instIndex, bool i_use, float i_gain, uint32_t i_duration)
{
  QMessage msg;
  msg.id       = MID_UPDATE_INSTRUMENT_ATTACK;
  msg.u.ui     = i_instIndex;
  msg.u2.pData = NULL;
  VectorFloat* att = NULL;

  if(i_use && getInstance()._useAmbiance)
  {
    att = new VectorFloat;
    computeAttackFactors(i_gain, i_duration, *att);
    msg.u2.pData = att;
  }

  if(! qsend(getInstance()._configManagerQueue, msg) && att != NULL)
  {
    delete att;
  }
}

void Context::handleSaveConfig()
{
  _saveCounter++;
  //sauvgarde toutes les 10 secondes au plus
  if(_saveCounter == 10)
  {
    _saveCounter = 0;

    if(_saveProbable && _xmlSavedDocument != _xmlDocument)
    {
      saveConfigFile();

      //effacer le document de sauvegarde copier la config dedans
      for (pugi::xml_node child = _xmlSavedDocument.child("Node").first_child(); child; )
      {
        pugi::xml_node next = child.next_sibling();

        child.parent().remove_child(child);

        child = next;
      }
      _xmlSavedDocument.append_copy(_xmlDocument.child("config"));
    }

    _saveProbable = false;
  }
}


pugi::xml_node Context::findNodeByName(pugi::xml_node i_parent, std::string i_nodeName, std::string i_name)
{
  for(pugi::xml_node itNode = i_parent.child(i_nodeName.c_str()) ; itNode ; itNode =  itNode.next_sibling(i_nodeName.c_str()))
  {
    if(i_name == itNode.attribute("name").as_string())
    {
      return itNode;
    }
  }

  pugi::xml_node defNode;
  return defNode;
}

bool Context::sendUpdtMsgInt(int32_t i_messageID, int32_t i_ivalue, int32_t i_index1, int32_t i_index2, int32_t i_index3)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->u1.i32     = i_ivalue;
  msg.u.pData          = (void*)pUpdtMsg;
  pUpdtMsg->indexList.push_back(i_index1);
  pUpdtMsg->indexList.push_back(i_index2);
  pUpdtMsg->indexList.push_back(i_index3);

  if(! qsend(_configManagerQueue, msg))
  {
    delete pUpdtMsg;
    success = false;
  }

  return success;
}

bool Context::sendUpdtMsgFloat(int32_t i_messageID, float i_fvalue, int32_t i_index1, int32_t i_index2, int32_t i_index3)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->indexList.push_back(i_index1);
  pUpdtMsg->indexList.push_back(i_index2);
  pUpdtMsg->indexList.push_back(i_index3);
  pUpdtMsg->u1.f       = i_fvalue;
  msg.u.pData = (void*)pUpdtMsg;

  if(! qsend(_configManagerQueue, msg))
  {
    delete pUpdtMsg;
    success = false;
  }

  return success;
}

bool Context::sendUpdtMsgPtr(int32_t i_messageID, void* i_pData, IndexList& i_indexList)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->indexList  = i_indexList;

  while(pUpdtMsg->indexList.size() != pUpdtMsg->indexList.max_size())
  {
    pUpdtMsg->indexList.push_back(0);
  }

  pUpdtMsg->u1.pData   = i_pData;
  msg.u.pData = (void*)pUpdtMsg;

  if(! qsend(_configManagerQueue, msg))
  {
    delete pUpdtMsg;
    success = false;
  }

  return success;
}

bool Context::sendUpdtMsgPtr(int32_t i_messageID, void* i_pData, int32_t i_index1, int32_t i_index2, int32_t i_index3)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->indexList.push_back(i_index1);
  pUpdtMsg->indexList.push_back(i_index2);
  pUpdtMsg->indexList.push_back(i_index3);
  pUpdtMsg->u1.pData   = i_pData;
  msg.u.pData = (void*)pUpdtMsg;

  if(! qsend(_configManagerQueue, msg))
  {
    delete pUpdtMsg;
    success = false;
  }

  return success;
}

bool Context::sendUpdtMsgStr(int32_t i_messageID, std::string i_str, int32_t i_index1, int32_t i_index2, int32_t i_index3)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  SUpdateMsg* pUpdtMsg = new SUpdateMsg;
  pUpdtMsg->indexList.push_back(i_index1);
  pUpdtMsg->indexList.push_back(i_index2);
  pUpdtMsg->indexList.push_back(i_index3);
  pUpdtMsg->str        = i_str;
  msg.u.pData = (void*)pUpdtMsg;

  if(! qsend(_configManagerQueue, msg))
  {
    delete pUpdtMsg;
    success = false;
  }

  return success;
}

bool Context::sendSimpleIntMsg(int32_t i_messageID, int i_i)
{
  bool success = true;
  QMessage msg;
  msg.id               = i_messageID;
  msg.u.i              = i_i;

  if(! qsend(_configManagerQueue, msg))
  {
    success = false;
  }

  return success;
}

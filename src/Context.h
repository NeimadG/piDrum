/*
 * Context.h
 *
 *  Created on: 22 d�c. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_CONTEXT_H_
#define SRC_CONTEXT_H_

#include "pugixml.hpp"
#include <IOWatcher.h>
#include "Config.h"
#include "AlsaMixerManager.h"
#include "messages.h"
#include <stack>
#include "UNO/UnoBaseState.h"
#include "Click.h"
#include "RecManagerTypes.h"

#define SOUNDS_BASE_DIR "snds/"

typedef std::stack<pugi::xml_node> XmlNodeStack;

//pour le metronome
#define CLICK_MAX_TEMPO 400
struct SClickConfig
{
    enum EClickProfile
    {
      E_CLICK,
      E_CLICK2,
      E_CLICK3,
      E_CLICK4,
      E_CLICK5,
      E_CLICK6,
      E_CLICK7,
      E_CLICK8,
      E_CLICK9,

      E_CLICK_NUM //en dernier
    };

    int32_t       tempo;
    int32_t       subdiv;
    int32_t       barLen;
    EClickProfile profile;
    int32_t       volume;
    bool          activated;

    SClickConfig():
      tempo(60),
      subdiv(1),
      barLen(1),
      profile(E_CLICK),
      volume(100),
      activated(false)
    {
    }

    void toPeriod(struct timeval& o_period);
    void mapSounds(SndDefVector& o_mapping);
};

struct SEqContext
{
    pugi::xml_node definitionNode;
    pugi::xml_node paramsNode;
    pugi::xml_node currentNode;
    std::string    bandSuffix;
};

class Context
{
  public:
    enum ETimerCmd
    {
      TC_CREATE_TIMEOUT,
      TC_START_TIMEOUT,
      TC_START_PERIODICAL,
      TC_RESTART,
      TC_STOP,
      TC_DELETE,
    };


    enum EState
    {
      E_STATE_STOP,
      E_STATE_RECORDING,
      E_STATE_PLAYING,
    };

    struct STimerCmd
    {
      ETimerCmd      cmd;
      FWK::IoTimerId id;
      uint32_t       ms;

      STimerCmd(FWK::IoTimerId i_id, ETimerCmd i_cmd, uint32_t i_ms):
        cmd(i_cmd),
        id(i_id),
        ms(i_ms){}

      STimerCmd(FWK::IoTimerId i_id, ETimerCmd i_cmd):
        cmd(i_cmd),
        id(i_id),
        ms(0){}
    };
    typedef std::list<STimerCmd> TimerCmdList;

  public:
    std::string              _baseFilepath;
    std::string              _currentKitName;

    ConfigAutoPtr            _configAPtr;
    pugi::xml_document       _xmlDocument;
    bool                     _saveProbable;
    pugi::xml_node           _notesNode;
    pugi::xml_node           _kitsNode;
    pugi::xml_node           _currentKitNode;
    pugi::xml_node           _eqDefNode;
    pugi::xml_node           _eqParamsNode;
    SEqContext               _eqHeadsetContext;
    SEqContext               _eqLineoutContext;
    SEqContext               _eqMixerLevel;
    pugi::xml_node           _effectNode;
    pugi::xml_node           _currentEffectNode;
    pugi::xml_node           _lineInConfNode;
    pugi::xml_node           _lineInDefNode;

    std::vector<std::string> _listeConfLineIn;

    std::map<std::string, uint32_t> _associationLRLineIn;

    pugi::xml_node           _itemEditNode;
    uint8_t                  _itemEditNoteId;
    std::string              _itemEditNoteStrId;
    float                    _itemEditFadeDuration;
    int32_t                  _itemEditIndex;
    pugi::xml_node           _itemEditSubNode;
    int32_t                  _itemEditSubIndex;
    int32_t                  _itemEditSubIndex2;

    //prevu a terme pour remplacer
    // - _itemEditIndex
    // - _itemEditSubIndex
    // - _itemEditSubIndex2
    //permettant de pointer un item concerne par un message de modification
    IndexList                _itemSelStack;

    XmlNodeStack             _xmlNodeStack;
    std::string              _browsePath;
    std::string              _selectedFile;
    int32_t                  _sourcePageIndex;
    bool                     _soundPreview;

    pugi::xml_node           _volumeLawNode;

    std::string              _renameString;
    pugi::xml_attribute      _renamedAttribute;


    AlsaMixerManager         _alsaMixer;
    bool                     _useSynth;

    mqd_t                    _configManagerQueue; //messages vers la tache de son
    mqd_t                    _cfgQueueFd;         //file vers la tache ConfigManager
    mqd_t                    _recQueueFd;         //file vers la tache RecManager

    TimerCmdList             _timeCmds;
    FWK::IoTimerId           _serialTimeout;
    FWK::IoTimerId           _sndPreviewTimeout;
    FWK::IoTimerId           _hihatLockTimeout;
    uint32_t                 _epipeCnt;
    bool                     _hiHatLockReady;
    EButtonActivity          _pendingHihatLockStatus;
    EButtonActivity          _previousHihatLockStatus;

    SClickConfig             _clickConfig;
    pugi::xml_node           _clickNode;

    pugi::xml_node           _recordNode;

    EState                   _recordState;

    RecChunks                _recordChunks;


  public:
    Context(const std::string i_configfile);
    virtual ~Context();

    const ConfigAutoPtr& getConfig();
    void load();

    static Context& getInstance(){return *_instance;}

    static Context& instance(const std::string i_configfile)
    {
      if (!_instance)
      {
        _instance = new Context(i_configfile);
      }

      return *_instance;
    }

    void selectKit(pugi::xml_node& i_node);
    void handleEqSet(SEqContext& i_context);
    void findNote(std::string i_noteid, NoteList& o_notes);
    std::string findNote(uint8_t i_id);
    pugi::xml_node findNoteNode(std::string i_noteName);

    static std::string findNewName(pugi::xml_node& i_rootNode, std::string i_baseName);

    static void setDefaultVolumeLaw(VolumeLaw& o_volumeLaw);
    static void buildXmlVolumeLaw(VolumeLaw& i_volumeLaw, pugi::xml_node& o_parentNode);
    static void printVolumeLaw(VolumeLaw& i_vl);
    void saveConfigFile();

    static pugi::xml_node findNodeByName(pugi::xml_node i_parent, std::string i_nodeName, std::string i_name);

  private:
    bool               _useAmbiance;
    static Context*    _instance;

    uint32_t           _timeout;
    bool               _useTimeout;
    bool               _clearTimeout;
    pugi::xml_document _xmlSavedDocument;
    uint32_t           _saveCounter;

  public:
    void loadDrumKit(pugi::xml_node& i_node, DrumKitAutoPtr& o_kit);
    bool setNewDrumkit(pugi::xml_node& i_node);
    static void loadVolumeLaw(pugi::xml_node i_node, VolumeLaw& o_volLaw);
    static void loadAttack(pugi::xml_node i_node, AttackTable& o_attackLaw);
    static void attackLawToNode(const AttackTable& i_attackLaw, pugi::xml_node o_node);
    static void updateTopSelection(int32_t i_newSel);
    static void pushSelection(int32_t i_newSel);
    static void popSelection();
    static void printSelection(const char* i_prefix);

    pugi::xml_node        firstInstrument(bool i_fromEnd = false);
    static pugi::xml_node nextInstrument(pugi::xml_node i_node, bool i_forward = true);
    uint32_t              countInstruments();

    void handleSaveConfig();
    void handleSaveBtnEvt();

    void setDefaultAttackFactors();
    static void updateInstrumentAttackFactor(uint32_t i_instIndex, bool i_use, float i_gain, uint32_t i_duration);
    static void computeAttackFactors(float i_gain, uint32_t i_duration, VectorFloat& o_factors);
    void updateEffect(bool i_useAmbiance);
    void renameEffect(std::string i_newName);
    void checkCurrentEffect();
    void changeEffect(bool i_next);
    void applyCurrentEffect();
    void applyInstEq(uint32_t i_instOffset, bool i_use, float i_b1, float i_b2, float i_b3);
    void createNewMetronome();
    void toggleMetronome();
    bool isAmbianceUsed()const {return _useAmbiance;}

    //fonctions pour faciliter l'envoi de messages vers la tache de son
    bool sendUpdtMsgFloat(int32_t i_messageID,  float i_fvalue, int32_t i_index1, int32_t i_index2 = 0, int32_t i_index3 = 0);
    bool sendUpdtMsgInt(int32_t i_messageID,  int32_t i_ivalue, int32_t i_index1, int32_t i_index2 = 0, int32_t i_index3 = 0);
    bool sendUpdtMsgPtr(int32_t i_messageID,     void* i_pData, int32_t i_index1, int32_t i_index2 = 0, int32_t i_index3 = 0);
    bool sendUpdtMsgPtr(int32_t i_messageID,     void* i_pData, IndexList& i_indexList);
    bool sendUpdtMsgStr(int32_t i_messageID, std::string i_str, int32_t i_index1, int32_t i_index2 = 0, int32_t i_index3 = 0);
    bool sendSimpleIntMsg(int32_t i_messageID, int i_i);


    static std::list<SoundPlayer*> loadHihatLevel(pugi::xml_node& i_node, float i_pan, EStrategy i_strategy);

  private:
    SimpleInstrument* loadSimpleInstrument(pugi::xml_node& i_node, NoteList& o_noteList);
    HiHatPedal*       loadHiHatPedal(pugi::xml_node& i_node, NoteList& o_noteList);
    HihatPlayer*      loadHihatInstrument(pugi::xml_node& i_node, NoteList& o_noteList);
    GroupInstrument*  loadGroupInstrument(pugi::xml_node& i_node, NoteList& o_noteList);

    void loadConfig(std::string i_filePath, Config& o_config);
    void loadVolumeLaws(pugi::xml_node i_node, Config& o_config);
    void loadVolumeLaw(pugi::xml_node& i_node, SVolumeLaw& o_law);
    void loadEqConfig(pugi::xml_node i_node);
    void loadEqChannelConfig(pugi::xml_node i_equalizersNode, SEqContext& i_eqContext, std::string i_definitionNodeName, std::string i_paramNodeName);
    void loadEffect(pugi::xml_node& i_node);
    void loadClick(pugi::xml_node& i_node);
    void applyInstrumentsEffect();

};

#endif /* SRC_CONTEXT_H_ */

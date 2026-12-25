/*
 * AudioPageState.cpp
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#include <ostream>
#include <../IhmStateMachine.h>
#include "AudioPageState.h"
#include "../../Context.h"
#include <iomanip>

#include <sstream>

#define BG_HEIGHT    58
#define BG_TOP       67
#define BG_LABEL_TOP 55

namespace ISM
{
  namespace AUDIO
  {
    AudioPageState::AudioPageState(StateMachine* i_parentState):
          UnoBaseState("AudioPageState", i_parentState),
          _pEqCtx(&Context::getInstance()._eqHeadsetContext)
    {
      _commonItemsSelection.push_back(CI_HEADER);

      addItem(P_TITLE,   new Text( 17,  2,  60, 16, false,  "audio", 2, 0, 0, 0));
      addItem(P_KITNAME, new Text( 20, 25, 120, 16,  true,       "", 2, 0, 0, 0));
      addItem(P_EFFECT,  new Text( 20, 44,  60,  7,  true,    "---", 1, 0, 0, 0));
      addItem(P_NEWKIT,  new Text(145, 24,   8,  7,  true,      "+", 1, 0, 0, 0));
      addItem(P_COPYKIT, new Text(145, 35,  11,  7,  true,     "+c", 1, 0, 0, 0));
      addItem(P_EQNAME,  new Text( 45, BG_LABEL_TOP,  70, 10,  true, "", 1, 0, 0, 0));
      addItem(P_TEMPO,   new Text( 85,  3,  34, 14,  true,      " 60", 2, 200, 120, 0));

      addItem(P_PAGE_RIGHT, new Text(151, 4,  7, 13,  true,      "", 1, 0, 0, 0));

      //gains analogique et numerique
      addItem(P_ROUTE_ENTREE, new Text(  17, BG_LABEL_TOP+10,  0, 0,  false,      "LR", 1, 200, 200, 200));

      addBargraphItem( P_ANALOGGAIN, new Bargraph(10, BG_TOP+8, 10, BG_HEIGHT-8, true, 0, 0, 0, 0, 255, 0), "gainlinein");
      addBargraphItem(P_DIGITALGAIN, new Bargraph(25, BG_TOP+8, 10, BG_HEIGHT-8, true, 0, 0, 0, 0, 255, 0), "gainlineinnum");

      //bandes de l'egaliseur
      #define SPACING 5
      for(int i = 0 ; i < 5 ; i++)
      {
        std::ostringstream ostr;
        ostr << "band" << (i+1);
        addBargraphItem(P_EQBAND1 + i, new Bargraph(45 + i*(10+SPACING), BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, 0, 190, 0), ostr.str());
      }

      //volume
      addBargraphItem(P_INMIX,          new Bargraph(143, BG_TOP,  5, BG_HEIGHT, true, 0, 0, 0, 210, 0, 0       ), "inmix");
      addBargraphItem(P_VOLUME,         new Bargraph(149, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, HEADSET_BG_COLOR), "vol");
      addBargraphItem(P_INMIX_LINEOUT,  new Bargraph(122, BG_TOP,  5, BG_HEIGHT, true, 0, 0, 0, 210, 0, 0       ), "inmix_lineout");
      addBargraphItem(P_VOLUME_LINEOUT, new Bargraph(128, BG_TOP, 10, BG_HEIGHT, true, 0, 0, 0, LINEOUT_BG_COLOR), "vol_lineout");


      addItem(P_CHECKBOX_KIT, new Checkbox(5, 28, 10, false, false,
                                       0, 0, 0,   0, 0, 255));
      addItem(P_CHECKBOX_AMB, new Checkbox(5, 41, 10, false, false,
                                       0, 0, 0,   0, 0, 255));

      addItem(P_PIPE_CNT, new Text(125,  8, 0, 0, false, "---", 1, 0, 0, 0));

      _specItems.push_back( new Text(  5, BG_LABEL_TOP, 0, 0, false, "Entree", 1, 200, 200, 200));
      _specItems.push_back( new Text(140, BG_LABEL_TOP, 0, 0, false, "Vol",    1, 200, 200, 200));

      //creation de la liste de selection
      _selectionList.clear();
      _selectionList.push_back(P_TEMPO);
      _selectionList.push_back(P_PAGE_RIGHT);
      _selectionList.push_back(P_CHECKBOX_KIT);
      _selectionList.push_back(P_KITNAME);
      _selectionList.push_back(P_NEWKIT);
      _selectionList.push_back(P_COPYKIT);
      _selectionList.push_back(P_CHECKBOX_AMB);
      _selectionList.push_back(P_EFFECT);
      _selectionList.push_back(P_EQNAME);
      _selectionList.push_back(P_ANALOGGAIN);
      _selectionList.push_back(P_DIGITALGAIN);
      _selectionList.push_back(P_INMIX_LINEOUT);
      _selectionList.push_back(P_VOLUME_LINEOUT);
      _selectionList.push_back(P_INMIX);
      _selectionList.push_back(P_VOLUME);
    }

    AudioPageState::~AudioPageState()
    {
      // TODO Auto-generated destructor stub
    }

    void AudioPageState::handleData(const ParamValue& i_field)
    {
      if(i_field.type == SC_BTN_STATUS)
      {
        int32_t prevItem = _selectedItemID;

        if(manageSelection(i_field) == false)
        {
          switch(_selectedItemID)
          {
            case P_ANALOGGAIN:
            case P_DIGITALGAIN:
            case P_INMIX:
            case P_VOLUME:
            case P_INMIX_LINEOUT:
            case P_VOLUME_LINEOUT:
            case P_EQBAND1:
            case P_EQBAND2:
            case P_EQBAND3:
            case P_EQBAND4:
            case P_EQBAND5:
              {
                if((_selectedItemID == P_VOLUME || _selectedItemID == P_INMIX  || _selectedItemID == P_INMIX_LINEOUT || _selectedItemID == P_VOLUME_LINEOUT ) && i_field.index == BTN_ENTER)
                {
                  if(i_field.u8 == BTN_LONG_PRESSED)
                  {
                    uint8_t bgColor[3];

                    int32_t selItem = P_VOLUME;
                    //basculer l'activation de la sortie
                    if(_selectedItemID == P_VOLUME || _selectedItemID == P_INMIX)
                    {
                      selItem = P_VOLUME;
                      std::string channelName = _bargraphCtxMap[P_VOLUME].groupName;
                      channelName += "_switch";

                      float val = Context::getInstance()._alsaMixer.getGroupValue(channelName.c_str());

                      Context::getInstance()._alsaMixer.setGroupValue(channelName.c_str(), val == 0 ? 1.0f : 0.0f);


                      //changer la couleur
                      if(val != 0.0f)
                      {
                        bgColor[0] = HEADSET_BG_SEL_COLOR_R;
                        bgColor[1] = HEADSET_BG_SEL_COLOR_G;
                        bgColor[2] = HEADSET_BG_SEL_COLOR_B;
                      }
                      else
                      {
                        bgColor[0] = HEADSET_BG_COLOR_R;
                        bgColor[1] = HEADSET_BG_COLOR_G;
                        bgColor[2] = HEADSET_BG_COLOR_B;
                      }
                    }
                    else
                    {
                      selItem = P_VOLUME_LINEOUT;
                      std::string channelName = _bargraphCtxMap[P_VOLUME_LINEOUT].groupName;
                      channelName += "_switch";

                      float val = Context::getInstance()._alsaMixer.getGroupValue(channelName.c_str());

                      Context::getInstance()._alsaMixer.setGroupValue(channelName.c_str(), val == 0 ? 1.0f : 0.0f);

                      //changer la couleur
                      if(val != 0.0f)
                      {
                        bgColor[0] = LINEOUT_BG_SEL_COLOR_R;
                        bgColor[1] = LINEOUT_BG_SEL_COLOR_G;
                        bgColor[2] = LINEOUT_BG_SEL_COLOR_B;
                      }
                      else
                      {
                        bgColor[0] = LINEOUT_BG_COLOR_R;
                        bgColor[1] = LINEOUT_BG_COLOR_G;
                        bgColor[2] = LINEOUT_BG_COLOR_B;
                      }
                    }

                    //RAZ des BG existants
                    updateBarGraph(selItem, 0.0f);

                    //changer la couleur
                    changeBargraphFillColor(selItem, bgColor);

                    //redessiner
                    updateBarGraph(selItem, _itemAttribute[selItem].as_float());

                    launchComm();
                  }
                  else if(i_field.u8 == BTN_PRESSED)
                  {
                    SEqContext* pNewCtx = NULL;
                    uint8_t bgColor[3];
                    if(_selectedItemID == P_VOLUME || _selectedItemID == P_INMIX)
                    {
                      pNewCtx = &Context::getInstance()._eqHeadsetContext;
                      bgColor[0] = HEADSET_BG_COLOR_R;
                      bgColor[1] = HEADSET_BG_COLOR_G;
                      bgColor[2] = HEADSET_BG_COLOR_B;
                    }
                    else
                    {
                      pNewCtx = &Context::getInstance()._eqLineoutContext;
                      bgColor[0] = LINEOUT_BG_COLOR_R;
                      bgColor[1] = LINEOUT_BG_COLOR_G;
                      bgColor[2] = LINEOUT_BG_COLOR_B;
                    }

                    //si nouvelle selection
                    if(pNewCtx != _pEqCtx)
                    {
                      _pEqCtx = pNewCtx;

                      updateText(P_EQNAME, _pEqCtx->currentNode.attribute("name").as_string());

                      refreshXmlBinding();

                      for(int i = 0 ; i < 5 ; i++)
                      {
                        std::ostringstream ostr;

                        //RAZ des BG existants
                        updateBarGraph(P_EQBAND1 + i, 0.0f);

                        //changer la couleur
                        changeBargraphFillColor(P_EQBAND1 + i, bgColor);

                        //MAJ des noms des bandes
                        ostr << "band" << (i+1) << _pEqCtx->bandSuffix;
                        _bargraphCtxMap[P_EQBAND1 + i].groupName = ostr.str();

                        //redessiner
                        updateBarGraph(P_EQBAND1 + i, _itemAttribute[P_EQBAND1 + i].as_float());
                      }

                      launchComm();
                    }
                  }
                }
                else
                {
                  SBargraphCtx& ctx = _bargraphCtxMap[_selectedItemID];
                  if(ctx.pBg != NULL)
                  {
                    if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
                    {
                      float sign = 1.0f;
                      if(i_field.index == BTN_MINUS)
                      {
                        sign = -1.0f;
                      }

                      if(i_field.u8 == BTN_MID_REPEAT)
                      {
                        sign *= 2.0f;
                      }
                      else if(i_field.u8 == BTN_LONG_REPEAT)
                      {
                        sign *= 4.0f;
                      }

                      float newValue = ctx.pBg->getValue() * 100.0f + sign;
                      if(newValue > 100.0f)
                      {
                        newValue = 100.0f;
                      }
                      else if(newValue < 0.0f)
                      {
                        newValue = 0.0f;
                      }

                      //printf("mise a jour bargraph %s %f -> %f\n", ctx.groupName.c_str(), (ctx.pBg->getValue()) * 100.0f, newValue);

                      updateBarGraph(*ctx.pBg, newValue);
                      launchComm();

                      Context::getInstance()._alsaMixer.setGroupValue(ctx.groupName, newValue);

                      _itemAttribute[_selectedItemID].set_value(newValue);
                    }
                    else
                    {
                      if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                      {
                        switch(_selectedItemID)
                        {
                          case P_EQBAND1:
                          case P_EQBAND2:
                          case P_EQBAND3:
                          case P_EQBAND4:
                          case P_EQBAND5:
                              selectItem(NO_SELECTION);

                              //mise a jour de la liste de selection
                              _selectionList.clear();
                              _selectionList.push_back(P_TEMPO);
                              _selectionList.push_back(P_PAGE_RIGHT);
                              _selectionList.push_back(P_CHECKBOX_KIT);
                              _selectionList.push_back(P_KITNAME);
                              _selectionList.push_back(P_NEWKIT);
                              _selectionList.push_back(P_COPYKIT);
                              _selectionList.push_back(P_CHECKBOX_AMB);
                              _selectionList.push_back(P_EFFECT);
                              _selectionList.push_back(P_EQNAME);
                              _selectionList.push_back(P_ANALOGGAIN);
                              _selectionList.push_back(P_DIGITALGAIN);
                              _selectionList.push_back(P_INMIX_LINEOUT);
                              _selectionList.push_back(P_VOLUME_LINEOUT);
                              _selectionList.push_back(P_INMIX);
                              _selectionList.push_back(P_VOLUME);

                              selectItem(P_EQNAME);
                              launchComm();
                            break;


                          case P_ANALOGGAIN:
                          case P_DIGITALGAIN:
                            Context::getInstance()._lineInDefNode.print(std::cout);
                            std::string routageLineIn = Context::getInstance()._lineInDefNode.attribute("value").as_string();

                            uint32_t c1, c2;

                            if (routageLineIn == "LR")
                            {
                              routageLineIn = "LL";
                              c1 = Context::getInstance()._associationLRLineIn["L"];
                              c2 = c1;
                            }
                            else if (routageLineIn == "LL")
                            {
                              routageLineIn = "RR";
                              c1 = Context::getInstance()._associationLRLineIn["R"];
                              c2 = c1;
                            }
                            else
                            {
                              routageLineIn = "LR";
                              c1 = Context::getInstance()._associationLRLineIn["L"];
                              c2 = Context::getInstance()._associationLRLineIn["R"];
                            }

                            Context::getInstance()._alsaMixer.setElemValue(Context::getInstance()._listeConfLineIn[0], c1);
                            Context::getInstance()._alsaMixer.setElemValue(Context::getInstance()._listeConfLineIn[1], c2);

                            Context::getInstance()._lineInDefNode.attribute("value").set_value(routageLineIn.c_str());

                            updateText(P_ROUTE_ENTREE, routageLineIn.c_str());
                            launchComm();



                            break;
                        }
                      }
                    }
                  }
                }
              }
              break;

            case P_CHECKBOX_KIT:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                Context::getInstance()._useSynth = !Context::getInstance()._useSynth;

                //mettre a jour la valeur sur l'interface
                updateCheckBox(P_CHECKBOX_KIT, Context::getInstance()._useSynth);
                launchComm();

                //XML
                Context::getInstance()._kitsNode.attribute("enable_kit").set_value(Context::getInstance()._useSynth);

                QMessage msgConfig;
                //envoyer l'info au synthetiseur
                if(Context::getInstance()._useSynth == true)
                {
                  msgConfig.id = MID_ENABLE_SYNTH;
                }
                else
                {
                  msgConfig.id = MID_DISABLE_SYNTH;
                }
                qsend(Context::getInstance()._configManagerQueue, msgConfig);
              }
              break;


            case P_CHECKBOX_AMB:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                Context::getInstance().updateEffect(!Context::getInstance().isAmbianceUsed());

                //mettre a jour la valeur sur l'interface
                updateCheckBox(P_CHECKBOX_AMB, Context::getInstance().isAmbianceUsed());
                launchComm();
              }
              break;

            case P_KITNAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //il faut effacer les elements
                clearAllItems();

                setParentState(IhmStateMachine::ISM_KIT_PAGE);
              }
              else if(i_field.index == BTN_ENTER && i_field.u8 == BTN_LONG_PRESSED)
              {
                printf("Enregistrement fichier de config\n");
                Context::getInstance().saveConfigFile();
              }
              else if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS ) && i_field.u8 == BTN_PRESSED)
              {
                pugi::xml_node newNode;
                if(!Context::getInstance()._currentKitNode)
                {
                  newNode = Context::getInstance()._kitsNode.child("drumkit");
                }
                else
                {
                  if(i_field.index == BTN_PLUS)
                  {
                    newNode = Context::getInstance()._currentKitNode.next_sibling("drumkit");
                    if(!newNode)
                    {
                      newNode = Context::getInstance()._kitsNode.child("drumkit");
                    }
                  }
                  else
                  {
                    newNode = Context::getInstance()._currentKitNode.previous_sibling("drumkit");
                    if(!newNode)
                    {
                      newNode = *(--(Context::getInstance()._kitsNode.children().end()));
                      if(std::string("drumkit") != newNode.name())
                      {
                        newNode = newNode.previous_sibling("drumkit");
                      }
                    }
                  }
                }

                if(newNode && newNode != Context::getInstance()._currentKitNode)
                {
                  //MAJ 2 fois P_KITNAME : une fois pour afficher vite, l'autre au cas ou ca n'a pas fonctionne
                  updateText(P_KITNAME, newNode.attribute("name").as_string());
                  launchComm();

                  printf("Changement de %s en %s\n", Context::getInstance()._currentKitNode.attribute("name").as_string(), newNode.attribute("name").as_string());
                  printf("application : %d\n", Context::getInstance().setNewDrumkit(newNode));
                  updateText(P_KITNAME, Context::getInstance()._currentKitName.c_str());
                  launchComm();
                  printf("Nouveau noeud %s\n", Context::getInstance()._currentKitNode.attribute("name").as_string());
                }
              }
              break;

            case P_NEWKIT:
              {
                pugi::xml_node confNode = Context::getInstance()._xmlDocument.child("config");
                if(confNode && confNode.child("drumkits") )
                {
                  pugi::xml_node drumkitsNode = confNode.child("drumkits");
                  if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
                  {
                    //ajouter un nouveau kit vide
                    std::string newkitName = Context::getInstance().findNewName(drumkitsNode, "kit_");

                    pugi::xml_node newKit = drumkitsNode.append_child("drumkit");

                    newKit.append_attribute("name").set_value(newkitName.c_str());

                    Context::getInstance()._currentKitNode = newKit;

                    //demander la creation d'un nouveau kit
                    Context::getInstance().sendUpdtMsgStr(MID_CREATE_NEW_KIT, newkitName, 0);

                    clearAllItems();
                    setParentState(IhmStateMachine::ISM_KIT_PAGE);
                  }
                  else if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
                  {
                    //arreter le kit courant
                    Context::getInstance().sendSimpleIntMsg(MID_STOP_CURRENT_KIT, 0);

                    //supprimer le kit
                    drumkitsNode.remove_child(Context::getInstance()._currentKitNode);

                    //recharger le premier kit
                    bool found = false;
                    pugi::xml_node_iterator item = drumkitsNode.children().begin();
                    std::string newKitName = "kit";
                    while (!found && item != drumkitsNode.children().end())
                    {
                      if(item->attribute("name"))
                      {
                        found = true;
                        newKitName = item->attribute("name").as_string();

                        Context::getInstance().setNewDrumkit(*item);
                      }
                      else
                      {
                        ++item;
                      }
                    }
                    if(!found)
                    {
                      //demander la creation d'un nouveau kit vide
                      Context::getInstance().sendUpdtMsgStr(MID_CREATE_NEW_KIT, newKitName, 0);

                      //preparer le noeud XML
                      pugi::xml_node newKit = drumkitsNode.append_child("drumkit");
                      newKit.append_attribute("name").set_value(newKitName.c_str());
                    }

                    updateText(P_KITNAME, newKitName);
                  }
                }
              }
              break;


            case P_COPYKIT:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //copier le kit cournat
                pugi::xml_node confNode = Context::getInstance()._xmlDocument.child("config");
                if(confNode && confNode.child("drumkits") )
                {
                  pugi::xml_node drumkitsNode = confNode.child("drumkits");
                  std::string newkitName = Context::getInstance().findNewName(drumkitsNode, Context::getInstance()._currentKitNode.attribute("name").as_string());

                  pugi::xml_node newKit = drumkitsNode.append_copy(Context::getInstance()._currentKitNode);

                  if(newKit.attribute("name"))
                  {
                    newKit.attribute("name").set_value(newkitName.c_str());
                  }
                  else
                  {
                    newKit.append_attribute("name").set_value(newkitName.c_str());
                  }

                  Context::getInstance()._currentKitNode = newKit;

                  //pour le synthetiseur, rien a faire puisqu'on est sur un kit identique
                  clearAllItems();
                  setParentState(IhmStateMachine::ISM_KIT_PAGE);
                }
              }
              break;

            case P_EFFECT:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                //si aucun effet, en chercher un ou en generer un par defaut
                if(!Context::getInstance()._currentEffectNode)
                {
                  pugi::xml_node firstEffect = Context::getInstance()._effectNode.child("effect");
                  if(firstEffect && firstEffect.attribute("name") && strlen(firstEffect.attribute("name").as_string()) != 0)
                  {
                    //on en a trouve un
                    Context::getInstance()._currentEffectNode = firstEffect;
                  }
                  else
                  {
                    Context::getInstance()._currentEffectNode = Context::getInstance()._effectNode.append_child("effect");
                    Context::getInstance()._currentEffectNode.append_attribute("name").set_value(Context::findNewName(Context::getInstance()._effectNode, "effect").c_str());
                  }

                  Context::getInstance().checkCurrentEffect();
                  Context::getInstance().applyCurrentEffect();

                  //le rendre actif
                  Context::getInstance()._effectNode.attribute("active").set_value(Context::getInstance()._currentEffectNode.attribute("name").as_string());
                }

                //il faut effacer les elements
                clearAllItems();

                setParentState(IhmStateMachine::ISM_EFFECT_PAGE);
              }
              else if(i_field.u8 == BTN_PRESSED && (i_field.index == BTN_PLUS || i_field.index == BTN_MINUS))
              {
                Context::getInstance().changeEffect(i_field.index == BTN_PLUS);
                updateText(P_EFFECT, Context::getInstance()._currentEffectNode.attribute("name").as_string());
                launchComm();
              }
              break;

            case P_EQNAME:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                selectItem(NO_SELECTION);

                //mise a jour de la liste de selection
                _selectionList.clear();
                _selectionList.push_back(P_EQBAND1);
                _selectionList.push_back(P_EQBAND2);
                _selectionList.push_back(P_EQBAND3);
                _selectionList.push_back(P_EQBAND4);
                _selectionList.push_back(P_EQBAND5);

                selectItem(P_EQBAND1);
                launchComm();
              }
              else if((i_field.index == BTN_PLUS || i_field.index == BTN_MINUS) && i_field.u8 == BTN_PRESSED)
              {
                pugi::xml_node nextNode;
                if(i_field.index == BTN_PLUS)
                {
                  nextNode = _pEqCtx->currentNode.next_sibling("eq");
                  if(!nextNode)
                  {
                    nextNode = _pEqCtx->paramsNode.child("eq");
                  }
                }
                else if(i_field.index == BTN_MINUS)
                {
                  nextNode = _pEqCtx->currentNode.previous_sibling("eq");
                  if(!nextNode)
                  {
                    pugi::xml_node prevSibl = _pEqCtx->paramsNode.child("eq");

                    if(prevSibl)
                    {
                      pugi::xml_node curSibl  = prevSibl.next_sibling("eq");

                      while(curSibl)
                      {
                        prevSibl = curSibl;
                        curSibl  = curSibl.next_sibling("eq");
                      }
                      nextNode = prevSibl;
                    }
                  }
                }

                if(nextNode)
                {
                  _pEqCtx->currentNode = nextNode;
                  Context::getInstance().handleEqSet(*_pEqCtx);

                  updateText(P_EQNAME, _pEqCtx->currentNode.attribute("name").as_string());
                  _pEqCtx->paramsNode.attribute("default").set_value(_pEqCtx->currentNode.attribute("name").as_string());


                  updateBarGraph(P_INMIX,          Context::getInstance()._alsaMixer.getGroupValue("inmix"));
                  updateBarGraph(P_VOLUME,         Context::getInstance()._alsaMixer.getGroupValue("vol"));
                  updateBarGraph(P_INMIX_LINEOUT,  Context::getInstance()._alsaMixer.getGroupValue("inmix_lineout"));
                  updateBarGraph(P_VOLUME_LINEOUT, Context::getInstance()._alsaMixer.getGroupValue("vol_lineout"));
                  updateBarGraph(P_ANALOGGAIN,     Context::getInstance()._alsaMixer.getGroupValue("gainlinein"));
                  updateBarGraph(P_DIGITALGAIN,    Context::getInstance()._alsaMixer.getGroupValue("gainlineinnum"));
                  updateBarGraph(P_EQBAND1,        Context::getInstance()._alsaMixer.getGroupValue("band1" + _pEqCtx->bandSuffix));
                  updateBarGraph(P_EQBAND2,        Context::getInstance()._alsaMixer.getGroupValue("band2" + _pEqCtx->bandSuffix));
                  updateBarGraph(P_EQBAND3,        Context::getInstance()._alsaMixer.getGroupValue("band3" + _pEqCtx->bandSuffix));
                  updateBarGraph(P_EQBAND4,        Context::getInstance()._alsaMixer.getGroupValue("band4" + _pEqCtx->bandSuffix));
                  updateBarGraph(P_EQBAND5,        Context::getInstance()._alsaMixer.getGroupValue("band5" + _pEqCtx->bandSuffix));

                  refreshXmlBinding();


                  launchComm();
                }
              }
              break;

            case P_PAGE_RIGHT:
              if(i_field.index == BTN_ENTER && i_field.u8 == BTN_PRESSED)
              {
                clearAllItems();

                setParentState(IhmStateMachine::ISM_RECORD_PAGE);
              }
              break;


            case P_TEMPO:
              if(i_field.index == BTN_PLUS || i_field.index == BTN_MINUS)
              {
                QMessage msg;
                msg.id = MID_SET_CLICK_TEMPO;

                int modifier = 0;
                if(i_field.u8 == BTN_PUSH)
                {
                  modifier = 1;
                }
                else if(i_field.u8 == BTN_MID_REPEAT)
                {
                  modifier = 2;
                }
                else if(i_field.u8 == BTN_LONG_REPEAT)
                {
                  modifier = 5;
                }

                if(i_field.index == BTN_MINUS)
                {
                  modifier *= -1;
                }


                Context::getInstance()._clickConfig.tempo += modifier;
                if(Context::getInstance()._clickConfig.tempo > CLICK_MAX_TEMPO)
                {
                  Context::getInstance()._clickConfig.tempo = CLICK_MAX_TEMPO;
                }
                else if(Context::getInstance()._clickConfig.tempo < 1)
                {
                  Context::getInstance()._clickConfig.tempo = 1;
                }

                std::ostringstream ostr;
                ostr.width(3);
                ostr << Context::getInstance()._clickConfig.tempo;
                updateText(P_TEMPO, ostr.str());

                //mise a jour de l'attribut XML
                if(Context::getInstance()._clickNode)
                {
                  Context::getInstance()._clickNode.attribute("tempo").set_value(Context::getInstance()._clickConfig.tempo);
                }
                else
                {
                  printf("Noeud XML invalide\n");
                }

                struct timeval period;
                Context::getInstance()._clickConfig.toPeriod(period);
                msg.u.ul  = period.tv_sec;
                msg.u2.ul = period.tv_usec;

                qsend(Context::getInstance()._configManagerQueue, msg);


                launchComm();
              }
              else if(i_field.index == BTN_ENTER)
              {
                if(i_field.u8 == BTN_PRESSED)
                {
                  Context::getInstance().toggleMetronome();
                }
                else if(i_field.u8 == BTN_LONG_PRESSED)
                {
                  //Aller dans la page de config du metronome
                  clearAllItems();
                  setParentState(IhmStateMachine::ISM_CLICK_CONFIG_PAGE);
                }

                launchComm();
              }

              break;
          }

          //temp : forcer l'arret
          if(i_field.index == BTN_ESC && i_field.u8 == BTN_LONG_PRESSED)
          {
#ifndef BUILD_SIMU
            system("halt");
#endif
          }
        }
        else
        {

          bool curSel  = (_selectedItemID == P_ANALOGGAIN) || (_selectedItemID == P_DIGITALGAIN);
          bool prevSel = (prevItem == P_ANALOGGAIN) || (prevItem == P_DIGITALGAIN);

          if (prevSel != curSel)
          {
            if (curSel)
            {
              setTextColor(P_ROUTE_ENTREE, 0, 0, 0);
            }
            else
            {
              setTextColor(P_ROUTE_ENTREE, 200, 200, 200);
            }

            updateText(P_ROUTE_ENTREE, Context::getInstance()._lineInDefNode.attribute("value").as_string());
            launchComm();
          }
        }
      }
    }

    void AudioPageState::onPageEntry()
    {
      //mise a jour des differents elements

      //nom de l'egaliseur
      updateText(P_EQNAME, _pEqCtx->currentNode.attribute("name").as_string());

      //nom du kit
      updateText(P_KITNAME, Context::getInstance()._currentKitName);

      std::ostringstream ostr;
      ostr << std::setw(3) << Context::getInstance()._clickConfig.tempo;
      updateText(P_TEMPO, ostr.str());

      refreshXmlBinding();

      updateCheckBox(P_CHECKBOX_KIT, Context::getInstance()._useSynth);
      updateCheckBox(P_CHECKBOX_AMB, Context::getInstance().isAmbianceUsed());

      updateText(P_ROUTE_ENTREE, Context::getInstance()._lineInDefNode.attribute("value").as_string());
      updateBarGraph( P_ANALOGGAIN, Context::getInstance()._alsaMixer.getGroupValue("gainlinein"));
      updateBarGraph(P_DIGITALGAIN, Context::getInstance()._alsaMixer.getGroupValue("gainlineinnum"));

      uint8_t bgColor[3];
      if(_pEqCtx == &Context::getInstance()._eqHeadsetContext)
      {
        bgColor[0] = HEADSET_BG_COLOR_R;
        bgColor[1] = HEADSET_BG_COLOR_G;
        bgColor[2] = HEADSET_BG_COLOR_B;
      }
      else
      {
        bgColor[0] = LINEOUT_BG_COLOR_R;
        bgColor[1] = LINEOUT_BG_COLOR_G;
        bgColor[2] = LINEOUT_BG_COLOR_B;
      }

      for(int i = 0 ; i < 5 ; i++)
      {
        updateBarGraph(P_EQBAND1 + i, 0.0f);

        //changer la couleur
        changeBargraphFillColor(P_EQBAND1 + i, bgColor);

        //redessiner
        updateBarGraph(P_EQBAND1 + i, _itemAttribute[P_EQBAND1 + i].as_float());

        //positionner la valeur
        Context::getInstance()._alsaMixer.setGroupValue(_bargraphCtxMap[P_EQBAND1 + i].groupName, _itemAttribute[P_EQBAND1 + i].as_float());
      }

      updateBarGraph(P_INMIX,          Context::getInstance()._alsaMixer.getGroupValue("inmix"));
      updateBarGraph(P_VOLUME,         Context::getInstance()._alsaMixer.getGroupValue("vol"));
      updateBarGraph(P_INMIX_LINEOUT,  Context::getInstance()._alsaMixer.getGroupValue("inmix_lineout"));
      updateBarGraph(P_VOLUME_LINEOUT, Context::getInstance()._alsaMixer.getGroupValue("vol_lineout"));

      //effet
      if(Context::getInstance()._currentEffectNode)
      {
        updateText(P_EFFECT, Context::getInstance()._currentEffectNode.attribute("name").as_string());
      }
      else
      {
        updateText(P_EFFECT, "---");
      }

      if(Context::getInstance()._epipeCnt != 0)
      {
        char pipeStr[8];
        sprintf(pipeStr, "%3d", Context::getInstance()._epipeCnt % 1000);
        updateText(P_PIPE_CNT, pipeStr);
      }

      //selectionner le volume
      selectItem(P_VOLUME);

      launchComm();
    }

    void AudioPageState::refreshXmlBinding()
    {
      _itemAttribute.clear();

      for(int i = 0 ; i < 5 ; i++)
      {
        std::ostringstream ostr;
        ostr << "band" << (i+1) << _pEqCtx->bandSuffix;
        _bargraphCtxMap[P_EQBAND1 + i].groupName = ostr.str();

        if(_pEqCtx->currentNode)
        {
          _itemAttribute[P_EQBAND1 + i] = Context::findNodeByName(_pEqCtx->currentNode, "band", ostr.str()).attribute("value");
        }
      }

      _itemAttribute[P_DIGITALGAIN   ] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "gainlineinnum").attribute("value");
      _itemAttribute[P_ANALOGGAIN    ] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "gainlinein").attribute("value");
      _itemAttribute[P_VOLUME        ] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "vol").attribute("value");
      _itemAttribute[P_INMIX         ] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "inmix").attribute("value");
      _itemAttribute[P_VOLUME_LINEOUT] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "vol_lineout").attribute("value");
      _itemAttribute[P_INMIX_LINEOUT ] = Context::findNodeByName(Context::getInstance()._eqMixerLevel.currentNode, "band", "inmix_lineout").attribute("value");
    }

    void AudioPageState::onEndCom()
    {
    }


    void AudioPageState::handleMessage(const QMessage& i_qm)
    {
      if(i_qm.id == MID_PIPE_CNT_UPDATE)
      {
        char pipeStr[8];
        sprintf(pipeStr, "%3d", Context::getInstance()._epipeCnt % 1000);
        updateText(P_PIPE_CNT, pipeStr);
        launchComm();
      }
    }
  };

} /* namespace ISM */

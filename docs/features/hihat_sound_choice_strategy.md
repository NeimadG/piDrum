# Feature: for hi-hat instrument "hihat_instrument", how to choose the file or files to play

## Goal
the "hihat_instrument" shall, when a level is selected, choose file or files to play according to the selected strategy:
 - if strategy "tous" (new attribute "strategy" in node "level" of hihat_instrument.cymbals in drumkits.xml), all the files in the selected level are played simultaneously.
 - if strategy is "alea", one file is randomly selected in the list, and is played. The random generation shall be fast, no security constraints are required.

## Current behavior
The current default strategy is "tous"

## Proposed behavior
UI page "HiHatLvlPageState" displays title "niveau" in the top of the window. This title shall be shifted on the left, and a new item shall be displayed, in color dark grey and same size as the title, The text of the item is the current strategy "tous" or "alea".
When the new item is selected (red rectangle surrounding it), if button PLUS, ENTER or MINUS is pressed :
 - the other strategy is selected and the item in the UI is updated
 - the file drumkit.xml shall be updated : attribute "strategy" is set to the value of the selected strategy
 - a message (with new identification MID_HHIHAT_SOUND_strategy in the list EMessageId) is sent to the synthetiser thread (with method qsend(Context::getInstance()._configManagerQueue, msg)), giving the applicable strategy for the current groups of files. Strategy "tous" if reffered to with 0, and strategy "alea" is reffered to with 1. A newly allocated pUpdtMsg of type SUpdateMsg is stored in the field u.pData of QMessage. The current modified item is identified with: pUpdtMsg->indexList[INDEX_ITEM]  = Context::getInstance()._itemEditIndex;. The filed pUpdtMsg->indexList[INDEX_SOUND] is set the same way as done for message MID_UPDATE_SOUND_VOLUME_HIHAT_INSTRUMENT. The strategy value is stored in pUpdtMsg->u1.i32.
 - when the synthetiser receives the message, it treats it in the same place as MID_UPDATE_SOUND_HIHAT_INSTRUMENT. At this place, variable levelIt is an iterator pointing to an element in a map, where levelIt->second is a pointer on the element to be modified. This element is of type HiHatSoundPlayer, a new _strategy_random attribute is added, of type of a new private enumeration : e_strategy_tous=0, e_strategy_alea=1. The attribute is set corresponding to the value in pUpdtMsg->u1.i32.


## Scope
Page HiHatLvlPageState is updated, as well as manageCommand in main.cpp and Context.cpp for loading the new attribute. Plus required header files.


## Acceptance criteria
- Given that no strategy is given in the drumkit.xml file, then the default one is "tous"
- Given that a strategy is selected, the HiHatLvlPageState page displays the correct one
- The feature builds in Release, simulation mode (attribute SIMU=simu is passed to make command)
- Existing configurations remain compatible
- sound synthetiser (in main.cpp) is not tested.

## Verification
The tests will use the UI simulator. Add an extra interface to inspect drawing commands and send button actions to piDrum so that test can navigate in the UI to access the page HiHatLvlPageState.
Test in simulation mode only. Provide a file drumkit.xml with no or different strategies selected. Check the correct label is diplayed in the page HiHatLvlPageState of the UI.
Check that when strategy is changed, drumkit.xlm file is updated (the corresponding node(s) only).
Keep the document focused on behavior and acceptance criteria; implementation details can remain in source comments and commit messages.


# Feature: for simple instrument "simple_instrument", how to choose the file or files to play

## Goal
The "simple_instrument" shall, when it is triggered, choose the file or files to play according to the selected strategy:
 - if strategy "tous" (new attribute "strategy" in node "sounds" of "simple_instrument" in drumkits.xml), all the files whose velocity range includes the triggered velocity are played simultaneously.
 - if strategy "alea", one file is randomly selected from the files whose velocity range includes the triggered velocity, and is played. The random generation shall be fast; no security constraints are required.

## Current behavior
The current default strategy is "tous". All eligible sounds are played, as they are today.

## Proposed behavior
UI page "ProgPageState" displays the title "programmation" at the top of the window. This title shall be shifted to the left, and a new item shall be displayed, in dark grey (code #646464) and at the same size as the title. The text of the item is the current strategy, "tous" or "alea".

When the new item is selected (a red rectangle surrounds it), pressing PLUS, ENTER or MINUS shall:
 - select the other strategy and update the item in the UI;
 - update drumkit.xml by setting attribute "strategy" on the "sounds" node of the current simple instrument to the selected strategy;
 - notify the synthesizer thread so that the current simple instrument uses the newly selected strategy.

## Scope
Page "ProgPageState" is updated, as well as simple-instrument sound loading, playback and synthesizer command handling for the new attribute. Required header files are updated too. The existing hi-hat strategy behavior is unchanged.

## Acceptance criteria
- Given that no strategy is given in the drumkit.xml file, the default strategy is "tous".
- Given that a strategy is selected, the "ProgPageState" page displays the correct one.
- With strategy "tous", all eligible sounds are played simultaneously; with strategy "alea", exactly one eligible sound is randomly selected and played for each trigger.
- Changing the strategy updates the UI and only the "sounds" node of the current simple instrument in drumkit.xml.
- Existing configurations remain compatible.
- The feature builds in Release, simulation mode (attribute SIMU=simu is passed to the make command).

## Verification
The tests will use the UI simulator. An interface to inspect drawing commands and send button actions to piDrum can be used to navigate to the "ProgPageState" page.

Test in simulation mode only. Provide a drumkit.xml file with no strategy and with each strategy selected. Check that the correct label is displayed in the "ProgPageState" page of the UI.

Check that changing the strategy updates drumkit.xml and changes only the corresponding "sounds" node. Check the simultaneous and random playback behavior for eligible sounds. The sound synthesizer itself is not tested.

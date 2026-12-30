# Drumkit XML node architecture

## Purpose and scope

This document is a structural reference for `config/drumkits.xml` (the drumkit configuration file, also referred to as `drumkit.xml`). It describes the `drumkits` subtree and the shared `notes` and `volumelaws` nodes used by those kits.

It is intended to guide future XML edits. It is not a complete description of the other `config` sections, such as `equalizers`, global `effects`, `metronome`, and `record`.

## Notation

In the trees below:

- Attributes are shown in parentheses after an element name, for example `drumkit(name)`.
- `+` means that the element can be repeated.
- `?` means that the element or attribute is optional.
- Element and attribute names are case-sensitive. In particular, use `volume_law` and `pedalMap` exactly as written.
- Decimal and hexadecimal numbers are both present in the file (`0x7F`, for example).
- A `noteid`, `hitnoteid`, or `levelnoteid` is a reference to `notes/note@id`, not directly to a note code.
- Sound `file` paths are relative to the repository root. Loaded samples must be WAV files with one or two channels.
- UI page names below are the C++ page/state class names. `A → B` means that page A opens helper page B; “same parent page” means that the child has no independent editor.

## 1. Kit container and shared nodes

### Simplified architecture

```text
config
├── notes
│   └── note(id, name, code?)
│       └── input(code)+          # used when note has no code attribute
├── volumelaws
│   └── law(name)
│       └── point(velocity, factor)+
└── drumkits(default, enable_kit)
    └── drumkit(name)+
        ├── simple_instrument
        ├── group_instrument
        ├── hihat_instrument
        └── pedal_instrument
```

### `drumkits` and `drumkit`

| Node/attribute | Meaning |
| --- | --- |
| `drumkits@default` | Name of the kit selected at startup. If it does not match a kit, the first kit is used. |
| `drumkits@enable_kit` | Boolean controlling whether kit synthesis is enabled; the loader defaults it to true when absent. |
| `drumkit@name` | Kit identifier. Kit names should be unique because selection and the default refer to them by name. |
| `drumkit` children | Instrument nodes. Their order is the kit's instrument order; keep the intended order when editing. |

A kit with no valid instrument is not useful to the loader. Each instrument type has its own required note/sound structure described below.

### Shared note nodes

```text
notes
└── note(id, name, code?)
    └── input(code)+
```

- `id` is the stable identifier referenced by instruments.
- `name` is the display label.
- `code` defines one note/input code.
- If `code` is absent, one or more `input` children define the accepted codes. This is used for notes such as `HH_o` and `HH_i`, which can be triggered by more than one input.

### Shared global volume laws

```text
volumelaws
└── law(name)
    └── point(velocity, factor)+
```

These global laws use `point@factor`. They are distinct from the per-instrument `volume_law` nodes, whose points use `volume` instead of `factor`.

### UI page references for kit and shared nodes

- `drumkits`: no separate container page; `AudioPageState` handles its kit-wide settings and `KitPageState` handles the contained kits.
- `drumkits@enable_kit`: `AudioPageState` (kit-enable checkbox).
- `drumkits@default`: `AudioPageState` when changing the selected kit; `Context::setNewDrumkit` updates this attribute.
- `drumkit` and its instrument list: `KitPageState`; new instrument creation uses `ProgPageNewItemState`.
- `drumkit@name`: `KitPageState` → `RenamePageState`.
- `notes`/`note`/`input` and `volumelaws`/`law`/`point`: no dedicated UI editor was identified; the instrument pages select note references but do not provide a separate note-definition or global-law editor.

## 2. Common instrument attributes

| Attribute | Applies to | Meaning |
| --- | --- | --- |
| `name` | All instrument types | Instrument name. |
| `noteid` | `simple_instrument`, `group_instrument`, `pedal_instrument` | Reference to a shared note ID. |
| `pan` | All instrument types | Stereo pan value; the loader default is `0.5`. |
| `volume` | All instrument types | Instrument gain; the loader default is `1`. |
| `fade_duration` | `simple_instrument`, `group_instrument` | Fade duration; the loader default is `0`. |

A hi-hat instrument does not use `noteid`; its hit and pedal inputs are declared on its `cymbals` child.

## 3. Instrument node formats

### `simple_instrument`

One note-triggered instrument with one or more velocity-ranged sounds.

```text
simple_instrument(name, noteid, pan, volume, fade_duration)
├── sounds(strategy?)
│   └── sound(file, min, max, volume)+
│       └── attack?
│           └── p(t, g0, g128)       # three points for a custom attack curve
├── volume_law(min?, max?)
│   └── p(velocity, volume)+
└── effects?
    └── effect(...)
```

- `noteid` must resolve to a shared note, and at least one loadable sound is needed for a valid instrument.
- `sound@min` and `sound@max` define the inclusive velocity range in which the sound is eligible.
- `sounds@strategy="alea"` selects one eligible sound randomly. If the attribute is absent or is `tous`, all eligible sounds are played.
- `volume_law` maps velocity to a gain. For simple instruments, a law with fewer than two valid points is replaced by the loader's default law. The optional `min`/`max` attributes are often serialized, but the loader derives the range from the points.
- `attack` is optional. An empty `attack` element is also used in the current file and means no custom attack curve.

### UI page references for `simple_instrument`

- The instrument node is edited in `ProgPageState`.
- `simple_instrument/sounds` and `simple_instrument/sounds/sound` have no separate UI page for their direct editing; they use the same parent page, `ProgPageState`.
- `simple_instrument@name`: `ProgPageState` → `RenamePageState`; `@noteid` and `@fade_duration`: `ProgPageState`; `@volume` and `@pan`: `KitPageState`.
- `sounds@strategy`, `sound@min`, `sound@max`, and `sound@volume`: `ProgPageState`. `sound@file` uses `ProgPageState` → `BrowserPageState`.
- `sound/attack` and `attack/p@t`, `attack/p@g0`, `attack/p@g128`: `AttackProgPage`.
- `volume_law`: `VolLawPageState`; its `p@volume` values are edited there. `volume_law@min`, `volume_law@max`, and `volume_law/p@velocity` have no independent attribute editor.
- Instrument effect settings are edited from the effect UI described under `effects` below.

### `group_instrument`

One note-triggered instrument composed of several independently configured groups.

```text
group_instrument(name, noteid, pan, volume, fade_duration)
├── group(name, volume, min, max)+
│   ├── sounds
│   │   └── sound(file, volume)+
│   │       └── attack?
│   └── volume_law(min?, max?)
│       └── p(velocity, volume)+
└── effects?
    └── effect(...)
```

- Each `group` is a component with its own name, gain, velocity range, sounds, attack curves, and volume law.
- A valid group instrument needs a resolvable `noteid` and at least one valid group with sounds.
- Group sounds use `file` and `volume`; their velocity ranges are not specified by `sound@min`/`sound@max` in this format.
- The current XML also contains a direct `group_instrument/volume_law` child in some kits. The current group loader reads the `volume_law` inside each `group`, not that direct child. Use the per-group law for group behavior when making structural changes.

### UI page references for `group_instrument`

- The primary instrument page is `GroupPageState`; the selected group's name and sound definition are edited in `ProgPageDefGroupState`.
- `group_instrument@name`: `GroupPageState` → `RenamePageState`; `@noteid`: `GroupPageState`; `@volume` and `@pan`: `KitPageState`. No dedicated editor was identified for `@fade_duration`.
- `group_instrument/group`: `GroupPageState` for `@min`, `@max`, and the volume law; `ProgPageDefGroupState` for `@name` and sounds.
- `group@name`: `ProgPageDefGroupState` → `RenamePageState`; `group@min` and `group@max`: `GroupPageState`. No dedicated editor was identified for `group@volume`.
- `group/sounds` and `group/sounds/sound` have no separate UI page for their direct editing; they use the same parent page, `ProgPageDefGroupState`. `sound@file` uses `ProgPageDefGroupState` → `BrowserPageState`; `sound@volume` uses `ProgPageDefGroupState`.
- `group/sounds/sound/attack` and its `p` attributes: `AttackProgPage`.
- `group/volume_law` and its `p@volume` values: `GroupPageState` (the law editor is embedded in that page). `group/volume_law@min`, `@max`, and `p@velocity` have no independent attribute editor; changing `group@min`/`@max` updates the law range in `GroupPageState`.
- The direct legacy `group_instrument/volume_law` child has no dedicated UI editor identified.

### `hihat_instrument`

A hi-hat with hit notes, a pedal-level note, and sample levels.

```text
hihat_instrument(name, pan, volume)
├── cymbals(hitnoteid, levelnoteid, autolevel, autolevelthreshold, autolevelenabled)
│   └── level(maxlvl?, volume, strategy?)+
│       └── sound(file, volume)+
├── volume_law(min?, max?)
│   └── p(velocity, volume)+
└── effects?
    └── effect(...)
```

- `cymbals@hitnoteid` identifies the note(s) that trigger hi-hat hits.
- `cymbals@levelnoteid` identifies the pedal note that controls the selected level.
- `cymbals@autolevel` is a zero-based index into the ordered level map; `-1` disables the automatic-level reference. `autolevelthreshold` is the pedal-level threshold and `autolevelenabled` is a boolean.
- Each `level` represents a pedal-level sample bank. `maxlvl` is optional and defaults to `255`; omitting it is the usual way to define the final/default level in the current file.
- `level@strategy="alea"` selects one sound randomly from that level. Without it, all sounds in the level are played.
- Hi-hat `sound` nodes use `file` and `volume`; they do not use the simple-instrument `min`/`max` or `attack` structure.
- As with simple instruments, a hi-hat volume law with fewer than two valid points is replaced by the default law.

### UI page references for `hihat_instrument`

- The instrument and its level list are edited in `HiHatProgPageState`; the selected level's sounds and strategy are edited in `HiHatLvlPageState`.
- `hihat_instrument@name`: `HiHatProgPageState` → `RenamePageState`; `@volume` and `@pan`: `KitPageState`.
- `hihat_instrument/cymbals` has no separate UI page; it uses the same parent page, `HiHatProgPageState`. Its `hitnoteid`, `levelnoteid`, `autolevel`, `autolevelthreshold`, and `autolevelenabled` attributes are edited there.
- `cymbals/level@maxlvl` and `level@volume`: `HiHatProgPageState`; `level@strategy`: `HiHatLvlPageState`.
- `cymbals/level/sound` has no separate UI page for its direct editing; it uses `HiHatLvlPageState`. `sound@file` uses `HiHatLvlPageState` → `BrowserPageState`; `sound@volume` uses `HiHatLvlPageState`.
- `volume_law`: `VolLawPageState`; its `p@volume` values are edited there. `volume_law@min`, `volume_law@max`, and `volume_law/p@velocity` have no independent attribute editor.
- Instrument effect settings are edited from the effect UI described under `effects` below.

### `pedal_instrument`

A pedal-controlled instrument with its own pedal map.

```text
pedal_instrument(name, noteid, pan, volume)
├── sounds
│   └── sound(file, volume)+
│       └── attack?
├── pedalMap(close, open)
│   └── p(velocity, volume)+
└── effects?
    └── effect(...)
```

- `noteid` identifies the pedal input.
- `pedalMap@close` and `pedalMap@open` are the closed/open pedal thresholds.
- Each `pedalMap/p` point contains a floating-point pedal `velocity` value and its corresponding `volume` gain.
- A pedal map with fewer than two valid points causes the loader to reset the open/close thresholds to zero.
- `sound@min` and `sound@max` may be present as legacy serialized attributes, but the current pedal loader does not use them for sound selection.

### UI page references for `pedal_instrument`

- The instrument node is edited in `HHPedalPage`; `@name` uses `HHPedalPage` → `RenamePageState`, `@noteid` uses `HHPedalPage`, and `@volume`/`@pan` use `KitPageState`.
- `pedal_instrument/sounds` and `pedal_instrument/sounds/sound` have no separate UI page for their direct editing; they use the same parent page, `HHPedalPage`. `sound@file` uses `HHPedalPage` → `BrowserPageState`; `sound@volume` uses `HHPedalPage`.
- No dedicated UI route for editing a pedal sound's `attack` or its `p` attributes was identified in `HHPedalPage`.
- `pedalMap` uses the same parent page, `HHPedalPage`. Its `close` and `open` attributes, and the `velocity`/`volume` attributes of its first two `p` points, are edited there. No dedicated editor was identified for additional `p` points.
- Instrument effect settings are edited from the effect UI described under `effects` below.

## 4. Reusable child nodes

### `volume_law`

```text
volume_law(min?, max?)
└── p(velocity, volume)+
```

- `p@velocity` is the input velocity/position value.
- `p@volume` is the corresponding gain.
- Keep points in ascending velocity order for readability and editing consistency.
- This node is different from global `volumelaws/law/point`, which uses `factor` rather than `volume`.

**UI editing:** simple and hi-hat `volume_law` nodes use `VolLawPageState`; group `volume_law` nodes use the embedded law editor in `GroupPageState`. In all cases, `p@volume` is the directly edited gain. `volume_law@min`, `volume_law@max`, and `p@velocity` have no independent attribute editor; the law is serialized when the parent law editor is validated.

### `attack`

```text
attack
└── p(t, g0, g128)               # exactly three points for a custom curve
```

- `t` is the attack time in milliseconds.
- `g0` and `g128` are the gains associated with velocity 0 and velocity 128, respectively.
- The current loader accepts a custom attack table only when it contains exactly three valid points; otherwise it clears the custom table. An empty `attack` node is therefore a valid way to represent no custom curve.

**UI editing:** `attack` and its `p@t`, `p@g0`, and `p@g128` attributes are edited in `AttackProgPage` for simple-instrument and group sounds. No equivalent UI route was identified for pedal sounds.

### `effects`

Every instrument type can have an `effects` child containing effect instances:

```text
effects
└── effect(name, attack_gain, attack_duration, use, use_eq, eq_b1, eq_b2, eq_b3)
```

- `name` links the instrument's settings to an effect defined in the global `config/effects` section.
- `use` enables the attack effect and `use_eq` enables the instrument equalizer.
- `attack_gain` and `attack_duration` configure the attack effect; `attack_duration` is expressed in milliseconds.
- `eq_b1`, `eq_b2`, and `eq_b3` are the three instrument EQ band values.
- Boolean attributes occur as `true`/`false` and, in some existing nodes, as `1`/`0`.

**UI editing:** the `effects` container has no separate page. For an instrument's `effects/effect` child:

| Attribute | UI page |
| --- | --- |
| `name` | `EffectPageState` edits the global effect name; `Context::renameEffect` updates the instrument effect references. |
| `use`, `attack_gain`, `attack_duration` | `AttEffectPage`, reached from `EffectPageState`. |
| `use_eq`, `eq_b1`, `eq_b2`, `eq_b3` | `EquIndPageState`, reached from `EffectPageState`. |

## 5. Editing and compatibility rules

1. Preserve the exact element and attribute spelling, including `pedalMap` and `volume_law`.
2. Reference shared notes by `note@id`; do not replace an ID with its numeric code unless the note definition is also changed deliberately.
3. Keep kit and instrument names unique within their respective containers where possible.
4. Preserve the intended order of `drumkit` instrument children. Within an instrument, the loader generally looks up children by name rather than relying on their order.
5. Do not silently normalize existing numeric values: the current file contains velocity/range values such as `128` and `255` in addition to the usual MIDI range.
6. When changing a structure, check both the XML loader in `src/Context.cpp` and the UI code that creates or edits the node. Some legacy attributes remain in the file even though the current loader ignores them.

The main loader references are `Context::loadDrumKit`, `loadSimpleInstrument`, `loadGroupInstrument`, `loadHihatInstrument`, and `loadHiHatPedal` in `src/Context.cpp`. UI page mappings were cross-checked against `src/UNO/PAGES/` and `src/UNO/IhmStateMachine.cpp`.

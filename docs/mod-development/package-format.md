# Package Format

Every mod has one directory under the configured `mods` directory. Only `mod.ini` is required.

```
mods/
+-- author.example/
    |-- mod.ini
    |-- config.ini
    |-- example.dll
    |-- scripts/
    |   +-- main.lua
    +-- assets/
        |-- example.pak
        |-- example.utoc
        +-- example.ucas
```

Overdub discovers mod directories at game startup. Restart the game after adding or removing a package. Asset mounting and mod order also take effect at startup.

## Basic manifest

The `info` section identifies the mod. Keep the ID stable because Overdub uses it for saved order and settings.

```ini
[info]
id      = author.example
name    = Example Mod
author  = Author Name
version = 1.0.0
kind    = mod

[description]
An example Overdub mod.
```

Section names and keys are case-insensitive. A semicolon starts a comment. Unknown sections are left in the file, so a Lua mod can parse its own custom sections with `overdub.ReadIni`.

## Native DLL

The DLL path is relative to the mod directory unless it is absolute.

```ini
[code]
path = example.dll
```

## Lua

Overdub automatically finds `scripts/main.lua` or `main.lua`. Use a `lua` section for another entry path or to select the runtime.

```ini
[lua]
path    = scripts/main.lua
runtime = overdub
```

`overdub` is the default runtime. An existing UE4SS script must opt into the compatibility runtime:

```ini
[lua]
runtime = ue4ss
```

The two runtimes have different lifecycle and public APIs. Do not mix them in one Lua state.

## Assets

Give the common path without an extension. Overdub looks for the matching `.pak`, `.utoc`, and `.ucas` files.

```ini
[assets]
path_without_ext = assets/example
```

A `.utoc` file needs its matching `.ucas` file. A mod may also use only a `.pak` file. Mounting an asset package makes its content available; it does not execute a Blueprint by itself.

| Key                | Mounts                                                     |
| ------------------ | ---------------------------------------------------------- |
| `path_without_ext` | one set of files                                           |
| `asset_dir`        | every set in a folder, in file name order (`1`, `2`, `10`) |
| `skin_without_ext` | one skin, as a separate item (see [Skins](#skins))         |
| `skin_dir`         | every skin in a folder                                     |

Each key can be repeated. Sets mount in the order they are listed, and a later set wins when two sets have the same file.

```ini
[assets]
path_without_ext = assets/base
asset_dir        = assets/patches
```

## Add costumes and costume parts

Each `[costume.ID]` section adds an item to the inventory and an offer to the costume shop.

```ini
[costume.hair]
type  = hair
name  = Workshop Hair
price = 500
mesh  = /Game/Mods/Workshop/SK_Hair.SK_Hair

[costume.peppermint]
character = PEP
type      = outfit
name      = Workshop Peppermint
price     = 1500
```

| Key           | Meaning                                                                            |
| ------------- | ---------------------------------------------------------------------------------- |
| `name`        | name in the shop and wardrobe (**required**)                                       |
| `price`       | cost in gears (**required**)                                                       |
| `character`   | who wears it: `CHA` (Chai, default), `PEP`, `MAC`, `KOR`, `CNM` or `808`           |
| `type`        | which slot it goes to, see below                                                   |
| `mesh`        | cooked `USkeletalMesh` path of the model; without it, the stock model is used      |
| `mesh.<form>` | model for another form of the item, see [Forms](#forms)                            |
| `icon`        | cooked `UTexture2D` path of the thumbnail; without it, the stock one is used       |
| `exclude`     | slots taken off when the part is put on, see [Exclude](#exclude)                   |
| `parts`       | costumes a set gives, see [Sets](#sets)                                            |
| `based_on`    | stock item a skin replaces, see [Skins](#skins)                                    |

Chai's types are `outfit`, `hair`, `inner`, `jacket`, `scarf`, `bottoms`, `shoes`, `robo_arm`, `accessory` and `guitar`. The other characters have only `outfit`.

Anything not set comes from a stock item of the same character and type. The model must use the same `USkeleton` as that stock item.

### Forms

Some items have other forms that the game shows in certain scenes:

| Character and type          | Forms                          |
| --------------------------- | ------------------------------ |
| Chai, any type but `guitar` | `bend`, `shirt_up`, `cs_shark` |
| Chai, `guitar`              | `assembly`, `scrap`            |
| 808                         | `cat`, `human`                 |
| CNMN                        | `broken1`, `broken2`           |
| Korsica                     | `bend`                         |

### Exclude

Putting a part on takes off the parts in the slots listed in `exclude`. Use it when the model covers or replaces another part, so the two don't clip through each other:

- a hairstyle with its own hat: `exclude = accessory`
- a jacket with its own collar: `exclude = scarf`
- a full outfit takes off everything else

The slots are `hair`, `jacket`, `inner`, `bottoms`, `shoes`, `scarf`, `robo_arm`, `accessory` and `guitar`, separated by commas. Without `exclude`, the part takes off the same slots as the stock item; `exclude = none` takes off nothing.

### Sets

`type = set` adds a set. Buying it gives every costume listed in `parts`: IDs of costume sections of the same mod and character.

```ini
[costume.street]
type  = set
name  = Workshop Street Set
price = 2000
parts = hair, jacket, bottoms
```

### Skins

A skin is a mod made to replace one stock item, such as Chai's default guitar. Its files keep the game's own paths, so mounted with `path_without_ext` it changes that item for everyone.

To add a skin as a new item instead:

1. Mount it with `skin_without_ext` (or `skin_dir`). The skin's files are now loaded under other paths, so the stock item keeps its look. This alone adds no item.
2. Add a costume section with `based_on` set to the stock item the skin replaces. The new costume copies that item (character, type, `exclude`, icon) and shows the skin's models in place of its models.

```ini
[assets]
skin_without_ext = assets/keyblade

[costume.keyblade]
based_on = Inventory.Costume.CHA.9_Guitar.00
name     = Keyblade
price    = 800
```

`based_on` is the item's inventory tag: `Inventory.Costume.<character>.<slot>.<number>`, for example `Inventory.Costume.CHA.1_Hair.10`. A skin's description usually says which item it replaces. Other keys, such as `icon` or `exclude`, override what is copied.

### Updates and saves

Keep mod and costume IDs stable between updates. Restart the game to apply changes to costume sections.

Saves stay loadable without Overdub or the costume mod: a modded costume is saved separately, and the character wears the default costume until the mod is back.

## Blueprint actors

A package may have more than one `blueprint` section. Each section describes one generated actor class and the object used as its startup context.

```ini
[blueprint]
id                    = example_actor
mod_actor_class_path  = /Game/Mods/Example/BP_ExampleMod.BP_ExampleMod_C
attach_to             = world
auto_spawn            = true
default_spawn_keybind = F6
```

`attach_to` accepts `none`, `player_controller`, `local_player`, `pawn`, `hud`, `world`, `game_instance`, or `custom_class_path`. A custom context also needs its class path:

```ini
attach_to                = custom_class_path
custom_attach_class_path = Class /Script/GameModule.SomeClass
```

The selected object may not exist in menus or during travel. In that case the actor cannot be spawned yet.

## Saved options

Manifest options appear in the mod manager and are saved to `config.ini`. The supported section arguments are `bool`, `int`, `float`, `enum`, `string`, `keybind`, and `color`.

```ini
[option.bool]
id            = enabled
label         = Enable feature
description   = Turns the feature on.
default_value = true

[option.int]
id            = count
label         = Count
default_value = 3
min_value     = 0
max_value     = 100
step          = 1

[option.enum]
id            = mode
label         = Mode
enum_values   = Off|Normal|Aggressive
default_value = Normal

[option.keybind]
id            = action_key
label         = Action
default_value = F8

[option.color]
id            = display_color
label         = Display color
default_value = 255.128.32.255
```

Integer and float options use `min_value`, `max_value`, and `step`. Enum choices are separated by `|`. Colors use decimal RGBA components.

### Keybinds

A keybind has a keyboard part and a gamepad part, separated by `|`. Either part may be empty, but one part cannot mix keyboard keys and gamepad buttons, so `Ctrl+ButtonA` is invalid.

```ini
[option.keybind]
id            = toggle_player
label         = Toggle player
default_value = F8 | Select+RB
```

The player presses the first gamepad button first. A combination fires as soon as all of its buttons are down, and a single button fires after the gamepad hold time.

Gamepad buttons are named:
- `ButtonA`/`Cross`
- `ButtonB`/`Circle`
- `ButtonX`/`Square`
- `ButtonY`/`Triangle`
- `LB`/`L1`
- `RB`/`R1`
- `LT`/`L2`
- `RT`/`R2`
- `LS`/`L3`
- `RS`/`R3`
- `Select`/`Share`/`Back`
- `Start`/`Options`
- `DPadUp`/`DPadDown`/`DPadLeft`/`DPadRight`

Keybind options are the shortcuts the player can change. When two of them use the same keys, both still work, and the mod manager marks the mods yellow so the player can fix it. Keys that a mod checks in its own code, for example inside its windows, are not options and are not checked.

Lua mods may also read `config.ini` directly when they own custom sections. Native mods normally use the typed configuration handles described in [Native SDK](native-sdk.md).

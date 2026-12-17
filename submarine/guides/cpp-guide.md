# C++ guide for the EE submarine mod (EE-2024.12.08)

For Lua people (WoW addons) who have never written C++. Every rule below comes from the code at tag EE-2024.12.08, not from a style manual.

- `src/...` means `src-EmptyEpsilon/src/...`. `SP src/...` means `src-SeriousProton/src/...`.
- This is the **pre-ECS** codebase: `src/spaceObjects/`, `SpaceObject`, `registerMemberReplication`. Upstream master moved to ECS (`src/components`, `src/systems`), so most current online docs and wiki code samples do **not** apply here.
- The only written style rules upstream are three lines in `README.md:51-53`. The repo has no `.clang-format`, no `.editorconfig` and no CONTRIBUTING file (`.github/` holds only workflows). Everything else in section 1 describes what the code actually does.

---

## 0. Survival kit for Lua people (read this first)

| # | Concept | One line |
|---|---|---|
| 1 | Header + source | Each class is split: `foo.h` declares it ("these fields and functions exist"), `foo.cpp` defines it (the function bodies). Every other `.cpp` sees only what it `#include`s. |
| 2 | Compile then link | Every `.cpp` compiles on its own. "undefined reference to X" is a **link** error: you declared X in a `.h` but never wrote it in a `.cpp`, or that `.cpp` is not in `CMakeLists.txt`. |
| 3 | Static types | `float x = 1;` stays a float forever. `auto x = ...;` just lets the compiler work out the type. It is still fixed. |
| 4 | Integer division | `1 / 2 == 0`. Write `1.0f / 2.0f`. `float a = 3 / 4;` silently gives 0. Bare `3.14` is a `double`. Use the `f` suffix (`0.5f`) as the code does (`src/screens/crew6/scienceScreen.cpp:52`), because the build warns with `-Wdouble-promotion` (`SP CMakeLists.txt:340`). |
| 5 | Pointers | `GuiButton* b` is an address that **can be null**. Use `b->foo()` on a pointer and `obj.foo()` on a value. In Lua every table is a reference; in C++ you pick each time. |
| 6 | References | `const string& s` is an alias that is never null and is not a copy. The house uses it for string parameters (`src/gui/gui2_element.h:42`). |
| 7 | `const` | `const` means "I won't modify it". A `const` method (`glm::vec2 getSize() const;`, `src/gui/gui2_element.h:58`) promises not to change the object. |
| 8 | Null checks | `my_spaceship` is **null** on the main menu, on GM and spectator screens, and while connecting. Every screen guards it (`if (!my_spaceship) return;`, `src/screens/crew6/scienceScreen.cpp:228`). Forgetting it crashes the game (C++ has no `nil` error message). |
| 9 | Initialise everything | Class fields and local variables start out as **garbage** unless you set them. Carlo's patch adds `beam_info_box = nullptr;` before an `if` for exactly this reason (`ee-sub-ui-1.patch`, weaponsScreen hunk). Give defaults in the header: `float previous_long_range_radar=0;` (`src/screens/crew6/scienceScreen.h:69`). |
| 10 | Arrays have no bounds check | `info_system[SYS_COUNT]` (`src/screens/crew6/scienceScreen.h:57`): indexing past the end corrupts memory silently. C++ arrays start at **0**, not 1. |
| 11 | `=` vs `==` | `if (x = 5)` assigns and is always true. The compiler warns about it, so read the warnings. |
| 12 | Semicolons and braces | Every statement ends in `;`. A class declaration ends with `};`. A missing `;` after a class gives errors **in the next file** that includes it. |
| 13 | `override` / `virtual` | Overriding `onDraw` must match the base signature exactly. Add `override` so the compiler checks it (`src/screens/crew6/scienceScreen.h:65`). The build enables `-Wsuggest-override` (`SP CMakeLists.txt:340`). |
| 14 | Lambdas = closures | `[this](int index, string value) { ... }` is a Lua `function(...) end`. The `[...]` part lists what it captures. `[this]` lets it use members (`src/screens/crew6/scienceScreen.cpp:75`). Never capture a local variable by reference (`[&]`) in a callback that runs later. |
| 15 | Reading compile errors | Fix the **first** error only, then rebuild; the rest are usually knock-on effects. For template errors (long `scriptBindObject<...>` text), find the first line that mentions **your** file. |

---

## 1. House style

### Naming (README.md:51-53, plus what the code does)
| Thing | Rule | Example |
|---|---|---|
| Class | `HighCamelCase`. GUI widgets start with `Gui` | `GuiRadarView` (`src/screenComponents/radarView.h:11`), `ScienceScreen` |
| Function / method | `lowCamelCase` | `getLongRangeRadarRange()`, `setRangeIndicatorStepSize()` |
| Member variable | `snake_case` | `zoom_slider`, `previous_long_range_radar` (`src/screens/crew6/scienceScreen.h:36`) |
| Enum type / values | `EThing` type. Values are either `PREFIX_Value` (global enums) or plain `HighCamelCase` (enums nested in a class) | `SYS_FrontShield`, `SS_FullScan`; nested: `GuiRadarView::ERadarStyle { Rectangular, Circular }` (`src/screenComponents/radarView.h:14`) |
| Files | `lowerCamelCase.cpp/.h`, matching the class | `radarView.cpp` -> `GuiRadarView`. The GUI base widgets use `gui2_xxx.cpp` (`src/gui/`) |
| GUI IDs (string) | `UPPER_SNAKE` | `"SCIENCE_RADAR"`, `"BACKGROUND_GRADIENT"`. Many children pass `""` |
| Network command constants | `CMD_UPPER_SNAKE` | `CMD_SCAN_OBJECT` (`src/spaceObjects/playerSpaceship.cpp:463`) |

The code does not follow these rules everywhere: `turnSpeed` (`src/spaceObjects/spaceship.cpp:500`) and the `longRange` parameter (`src/spaceObjects/spaceObject.h:197`) break them. Use the rule for **new** code and leave old names alone.

### Layout
- **4 spaces**, no tabs. Only 4 of the 383 `.cpp`/`.h` files under `src/` contain a tab.
- **Allman braces**: the `{` goes on its own line for classes, functions and `if`/`for`/`while`. A single-statement `if` often has no braces (`src/screens/crew6/scienceScreen.cpp:228`).
- `else` is written both as `}else{` (165 times in `src/` .cpp files) and as `} else {` (59 times). Match the file you are editing.
- Short one-line methods may be written inside the header (`src/screenComponents/radarView.h:74-105`). Anything longer goes in the `.cpp`.

### Header (`.h`) layout. Copy `src/screenComponents/noiseOverlay.h`
```cpp
#ifndef SONAR_VIEW_H            // include guard: FILENAME_H, NOT #pragma once (189 guards vs 1 pragma in src/)
#define SONAR_VIEW_H

#include "gui/gui2_element.h"   // include only what the header itself needs

class GuiRadarView;             // forward declaration: enough for a pointer member, and keeps builds fast

class GuiSonarView : public GuiElement
{
public:
    GuiSonarView(GuiContainer* owner, string id);

    virtual void onDraw(sp::RenderTarget& target) override;
private:
    float sweep_angle = 0.0f;   // in-header default (like scienceScreen.h:69)
};

#endif//SONAR_VIEW_H
```
- Order inside the class: `public:` fields and constructor, then `private:`. Screens keep their child-widget pointers as **public** members (`src/screens/crew6/scienceScreen.h:26` onward). That is a house habit, not a rule.
- Forward-declare classes you use only by pointer (`src/screens/crew6/scienceScreen.h:9-22`) and `#include` their header in the `.cpp`.

### Include order in `.cpp`
There is **no fixed rule** in the code. `src/screens/crew6/scienceScreen.cpp:1-25` includes `playerInfo.h` before its own header. `src/screenComponents/rawScannerDataRadarOverlay.cpp:1` puts its own header first. Our suggestion (not a house rule):
1. Own header.
2. EE project headers (`"playerInfo.h"`, `"spaceObjects/playerSpaceship.h"`).
3. `"screenComponents/..."`.
4. `"gui/gui2_..."`.
5. `<std>` headers.

All includes are written relative to `src/` (`"screenComponents/radarView.h"`). SeriousProton headers are included by bare name (`"random.h"`, `"engine.h"`).

### Strings: `string` and not `std::string`
- `string` is SeriousProton's subclass of `std::string` (`SP src/stringImproved.h:22`). EE uses it everywhere (about 1000 uses in `src/`, against 20 of `std::string`).
- It adds Python-like helpers: `string(1.5f, 1)` gives `"1.5"` (float with N decimals, `SP src/stringImproved.h:47`), `string(42)`, `.format({{"key", value}})` (`SP src/stringImproved.h:216`), `.toFloat()`, `.toInt()`, `.upper()`, `.split()`.
- Example: `tr("scienceButton", "Zoom: {zoom}x").format({{"zoom", string(range / value, 1)}})` (`src/screens/crew6/scienceScreen.cpp:204`).
- String literals `"abc"` are `const char*`, not `string`. `"a" + "b"` does **not** compile. `string("a") + "b"` does.

### Vectors and maths: glm
- Positions are `glm::vec2` (floats, `.x`/`.y`). Colours are `glm::u8vec4{r,g,b,a}` with 0-255 values (`src/screens/crew6/scienceScreen.cpp:36`).
- Use `glm::length(a - b)` for distance (`src/screenComponents/rawScannerDataRadarOverlay.cpp:38`), `glm::degrees` / `glm::radians` to convert angles, and `glm::dot`.
- EE helpers in `SP src/vectorUtils.h`: `vec2FromAngle`, `vec2ToAngle`, `rotateVec2`, `angleDifference` (lines 9-44). Angles are in **degrees**. Rotation 0 points east (right). `setHeading` 0 points north (`src/spaceObjects/spaceObject.cpp:22-35`).

### `P<T>` versus raw pointer `T*`
| Use | For |
|---|---|
| `P<SpaceObject>`, `P<PlayerSpaceship>`, `P<ScanProbe>` | Anything that derives from `PObject`: game objects, scripts, the server and client. `P<>` is ref-counted and becomes **false** when the object is destroyed (`SP src/P.h:121-131`). Always use `P<>` to hold a game object across frames (`src/screens/crew6/scienceScreen.h:60`). |
| `GuiButton*`, `GuiRadarView*` | GUI elements. They are owned by their parent container, not by you. |
| `SpaceObject*` | Only short-lived, inside one function (`src/screenComponents/radarView.cpp:571` collects raw pointers for one draw). |

- Check a `P<>` with `if (obj)`. Converting `P<SpaceObject>` to `P<SpaceShip>` does a `dynamic_cast` and yields null if the type is wrong (`SP src/P.h:132-139`). This is the house "is it a ship?" test: `P<SpaceShip> ship = targets.get(); if (ship) ...` (`src/screens/crew6/scienceScreen.cpp:109-110`).
- Iterate over the global object list with `foreach(SpaceObject, obj, space_object_list)` (macro at `SP src/P.h:236`, used at `src/screenComponents/rawScannerDataRadarOverlay.cpp:30`). It skips destroyed objects.
- Never `delete` a `P<>` object. Call `obj->destroy()`.

### GUI memory ownership: `new GuiX(owner, "ID")`
- `new GuiThing(parent, "ID", ...)` **attaches** the widget to `parent`. The parent deletes all its children in its destructor (`src/gui/gui2_container.cpp:5-12`). So `new` with **no matching `delete`** is correct here, which is unusual for C++.
- To remove a widget at runtime call `element->destroy()`. It is deleted safely at the next draw (`src/gui/gui2_container.cpp:19-31`). Never `delete` it yourself.
- Keep a pointer only if you need to touch the widget later (`zoom_slider = new GuiSlider(...)`). Otherwise use a throwaway form: `(new AlertLevelOverlay(this));` (`src/screens/crew6/scienceScreen.cpp:40`).

### Translation: `tr()`
- Wrap every player-visible string: `tr("context", "Text")` or `tr("Text")` (`SP src/i18n.h:12-13`). The context groups strings, e.g. `tr("science", "Callsign")` (`src/screens/crew6/scienceScreen.cpp:96`).
- Use `trMark(...)` for a string that is stored now and translated later (`SP src/i18n.h:18`).
- Do not translate IDs or log text. Translations live in `resources/locale/main.*.po`. `cmake --build build --target update_locale` (`CMakeLists.txt:644`) regenerates them; it needs `xgettext`.

### Logging
`LOG(WARNING) << "text " << value;` (`src/spaceObjects/playerSpaceship.cpp:2196`). The levels are DEBUG, INFO, WARNING and ERROR.

---

## 2. The GUI pattern

### Class tree
`GuiContainer` (holds children) -> `GuiElement` (a positioned widget: `src/gui/gui2_element.h:16`) -> `GuiOverlay`, `GuiButton`, `GuiLabel`, `GuiRadarView`, and so on. Every station screen is one big `GuiOverlay` (`src/screens/crew6/scienceScreen.h:24`).

### Constructor builds the tree
```cpp
ScienceScreen::ScienceScreen(GuiContainer* owner, ECrewPosition crew_position)
: GuiOverlay(owner, "SCIENCE_SCREEN", colorConfig.background)      // call the base constructor
{
    radar_view = new GuiElement(this, "RADAR_VIEW");                 // child of the screen
    radar_view->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    science_radar = new GuiRadarView(radar_view, "SCIENCE_RADAR", 30000.0f, &targets);   // grandchild
    science_radar->setPosition(-270, 0, sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
```
(`src/screens/crew6/scienceScreen.cpp:27-48`, simplified)

- **Setters chain**: they return `GuiElement*` (`src/gui/gui2_element.h:56-71`) or the subclass pointer (`src/screenComponents/radarView.h:74-105`). So `a->setPosition(...)->setSize(...)->hide()`.
- **Chaining pitfall**: once a base setter such as `setPosition` returns `GuiElement*`, you can no longer call `GuiRadarView`-only methods further down that chain. Call the subclass setters first, or start a new statement (`src/screens/crew6/scienceScreen.cpp:48-49`).
- `setPosition(x, y, sp::Alignment::X)`: the offset in virtual pixels is measured from the parent's anchor point. The anchors are `TopLeft`, `TopCenter`, `TopRight`, `CenterLeft`, `Center`, `CenterRight`, `BottomLeft`, `BottomCenter` and `BottomRight`. A negative x with `TopRight` moves the widget left (`src/screens/crew6/scienceScreen.cpp:82`).
- `setSize(w, h)`: `GuiElement::GuiSizeMax` fills the parent. `GuiSizeMatchHeight` / `GuiSizeMatchWidth` keep the widget square (`src/screens/crew6/helmsScreen.cpp:38`).
- Layout helper: `->setAttribute("layout", "vertical")` stacks children (`src/screens/crew6/scienceScreen.cpp:86`).
- Callbacks are lambdas passed in the constructor (`GuiSelector`, `src/screens/crew6/scienceScreen.cpp:75-79`) or set with `setCallbacks` (`src/screens/crew6/scienceScreen.cpp:50-57`).

### Per-frame hooks
| Hook | When | Use for |
|---|---|---|
| `onDraw(sp::RenderTarget& renderer)` | Every frame, **only while visible** | Drawing, and refreshing labels from `my_spaceship`. Call the base class first if it draws (`GuiOverlay::onDraw(renderer);` at `src/screens/crew6/scienceScreen.cpp:225`). |
| `onUpdate()` | Every frame while its **parent** is visible, even if the element itself is hidden (`src/gui/gui2_canvas.cpp:128-130`). With the sonar on three tabs, check `isVisible()` before acting on hotkeys | Hotkeys (`keys.science_scan_object.getDown()`, `src/screens/crew6/scienceScreen.cpp:478`). |
| `onMouseDown/Drag/Up` | Input | Return `true` from `onMouseDown` to receive drag and up events (`src/screenComponents/radarView.h:110-112`). |

`rect` (an `sp::Rect` with `.position` and `.size`) is the widget's screen area inside `onDraw` (`src/screenComponents/noiseOverlay.cpp:13`). The drawing calls are in `SP src/graphics/renderTarget.h:29-61`: `drawLine`, `drawCircleOutline`, `fillCircle`, `drawSprite`, `drawRotatedSprite` and `drawText`.

### How the radar draws objects (what you will copy for sonar)
- `GuiRadarView::onDraw` (`src/screenComponents/radarView.cpp:86`) centres and rotates on `my_spaceship`, then calls a list of `drawX` passes (`src/screenComponents/radarView.h:116-129`).
- `drawObjects` (`src/screenComponents/radarView.cpp:567`) builds a `visible_objects` set according to the fog-of-war style (lines 571-650), sorts it, then calls `obj->drawOnRadar(renderer, screen_pos, scale, view_rotation, long_range)` for each object (line 675).
- Each object type draws itself through the virtual `drawOnRadar` (`src/spaceObjects/spaceObject.h:197`, ship version at `src/spaceObjects/spaceship.cpp:736`). A sea monster that appears only on sonar is a new `SpaceObject` subclass with its own `drawOnRadar` and an empty `draw3D`. It also needs `REGISTER_MULTIPLAYER_CLASS(SeaMonster, "SeaMonster");` in its `.cpp`, or clients never create it (`src/spaceObjects/artifact.cpp:35`). It needs a `REGISTER_SCRIPT_SUBCLASS(SeaMonster, SpaceObject) { ... }` block so Lua and GM scripts can spawn it with `SeaMonster()` (`src/spaceObjects/artifact.cpp:15`). The constructor passes the same class name to the base: `: SpaceObject(radius, "SeaMonster")` (`src/spaceObjects/artifact.cpp:36-37`).
- `worldToScreen` / `screenToWorld` (`src/screenComponents/radarView.h:107-108`) convert between world metres and pixels.
- An **overlay component** draws on top of a radar: it is a `GuiElement` whose owner is the radar. See `RawScannerDataRadarOverlay` (`src/screenComponents/rawScannerDataRadarOverlay.cpp:8-20`), which reads `radar->getViewPosition()` and `getViewRotation()`. A sonar sweep overlay can follow the same pattern.

### Adding a new screen component (checklist)
1. Create `src/screenComponents/sonarView.h` and `.cpp` (layout as above). Make the constructor take `(GuiContainer* owner, string id, ...)` and pass them on with `: GuiElement(owner, id)`.
2. **Add both files to `CMakeLists.txt` in `MAIN_SOURCES`** (the list at lines 214-527), next to `src/screenComponents/radarView.cpp` (`CMakeLists.txt:301`) and the `.h` list (around line 422). **Not** `GUI_LIB_SOURCES`: that list (142-212) only holds the generic `src/gui/*` widgets. If you forget the `.cpp` you get the "undefined reference to `GuiSonarView::GuiSonarView`" link error.
3. Re-run CMake: `cmake --build` re-configures automatically when `CMakeLists.txt` changes.
4. Use it from the screens: `#include "screenComponents/sonarView.h"` and `new GuiSonarView(this, "SONAR")` in the helms, weapons and science screen constructors. Stations are created in `src/playerInfo.cpp:187-193` (`addStationTab(new ScienceScreen(container), ...)`).

---

## 3. Networking and replication (this matters most for sonar)

### The model
- One **server** runs the simulation and the Lua scenario (`GameGlobalInfo::startScenario`, `src/gameGlobalInfo.cpp:229`, script created at line 251). Every station is a **client** with a read-only mirror of every object.
- Globals: `game_server` (`SP src/multiplayer_server.h:28`) is non-null only on the server. `game_client` (`SP src/multiplayer_client.h:17`) is non-null only on a connected client. Code branches on these (`src/screens/crew6/scienceScreen.cpp:182-184`, `src/spaceObjects/cpuShip.cpp:135`). Per object you can use `isServer()` / `isClient()` (`SP src/multiplayer.h:157-158`).
- `my_spaceship` (`src/playerInfo.h:35`) is the ship **this screen** is crewing. GUI code reads it. Gameplay code on the server must not depend on it.
- The host is server **and** client at once: `game_server` is set and `my_spaceship` is set too. Test with a separate client as well.

### Field replication: `registerMemberReplication`
```cpp
SpaceShip::SpaceShip(...)
{
    registerMemberReplication(&has_warp_drive);          // sent whenever it changes
    registerMemberReplication(&current_impulse, 0.5f);   // at most every 0.5 s (saves bandwidth)
}
```
(`src/spaceObjects/spaceship.cpp:499-528`, `src/spaceObjects/spaceObject.cpp:243-254`, `src/spaceObjects/playerSpaceship.cpp:553-567`)

Rules (`SP src/multiplayer.h:162-215`):
- Register **only in the constructor**. Registering after the object has been sent asserts (`SDL_assert(!replicated)`, `SP src/multiplayer.h:170`).
- Allowed types: `string`, `std::vector<T>`, `glm::vec3` (registered as three floats), or any trivial value of at most 8 bytes (`int`, `float`, `bool`, enums, `glm::vec2`). This is checked by the `static_assert` at `SP src/multiplayer.h:177`. Not allowed: `P<>`, maps, structs bigger than 8 bytes. For an object reference, replicate its `int32_t` multiplayer id (`target_id`, `src/spaceObjects/spaceship.cpp:513`) and look it up with `game_server/game_client->getObjectById(id)` (`src/screens/crew6/scienceScreen.cpp:182-184`).
- Data flows **server -> clients only**. If a client writes to a replicated field, the client sees its own value until the next change on the server overwrites it.

### Client -> server: commands
Buttons must not modify the ship directly. They send a command:
```cpp
static const int16_t CMD_SCAN_OBJECT = 0x000B;                    // playerSpaceship.cpp:463 (pick an unused number)
void PlayerSpaceship::commandScan(P<SpaceObject> object)          // runs on the client (:1969)
{
    sp::io::DataBuffer packet;
    packet << CMD_SCAN_OBJECT << object->getMultiplayerId();
    sendClientCommand(packet);
}
// server side, inside onReceiveClientCommand's switch (:1380, :1472):
case CMD_SCAN_OBJECT: { int32_t id; packet >> id; P<SpaceObject> obj = game_server->getObjectById(id); ... }
```
To go the other way (server to all clients, for example a one-shot "ping happened" event): `broadcastServerCommand(packet)` and `onReceiveServerCommand` (`SP src/multiplayer.h:246-249`).

### Why this matters for sonar (per-observer visibility)
- The server sends **every object and every replicated field to every client** (`sendAll`, `SP src/multiplayer_server.cpp:162` and `SP src/multiplayer_server.cpp:194`). There is no per-client filtering.
- So "who can see what" is decided entirely **client-side, at draw time**. The radar does exactly that with fog of war (`src/screenComponents/radarView.cpp:586-650`, using `my_spaceship` and `isFriendly`). The sonar must do the same: skip any object that this ship's sonar has not detected.
- Per-observer state that the server must decide (for example "sub B was revealed to ship A by A's ping") follows the pattern of `scanned_by_faction`, a replicated `std::vector` (`src/spaceObjects/spaceObject.cpp:245`), read on the client with `getScannedStateFor(my_spaceship)` (`src/spaceObjects/spaceship.cpp:742`).
- This is exactly the limitation `sonar_system.lua` hits: `radar_trace` is one global value per ship, so it cannot differ per viewer.
- Scenario Lua runs on the server only. (`model_data.lua` and `shipTemplates.lua` load on every instance, `src/main.cpp:358-362`.) A value set from scenario Lua reaches a client's sonar **only** if it is stored in a replicated member.
- Security note: because everything is sent, a modified client could see every contact. For a LARP this does not matter.

---

## 4. Exposing C++ to Lua

All bindings sit at the top of the class's `.cpp`, in one `REGISTER_SCRIPT_*` block:
```cpp
REGISTER_SCRIPT_SUBCLASS(PlayerSpaceship, SpaceShip)       // playerSpaceship.cpp:18; Lua can do PlayerSpaceship()
{
    /// Defines whether this ship can scan.                // '///' lines become script_reference.html
    /// Example: player:setCanScan(true)
    REGISTER_SCRIPT_CLASS_FUNCTION(PlayerSpaceship, setCanScan);   // :400
}
```
Macros (`SP src/scriptInterfaceMagic.h:692-724`):
| Macro | Use |
|---|---|
| `REGISTER_SCRIPT_CLASS(T)` / `_NO_CREATE(T)` | A root class. `_NO_CREATE` means Lua cannot construct it (`SpaceObject`, `src/spaceObjects/spaceObject.cpp:14`). |
| `REGISTER_SCRIPT_SUBCLASS(T, Base)` / `_NO_CREATE` | A subclass. It inherits the base's Lua methods. |
| `REGISTER_SCRIPT_CLASS_FUNCTION(T, f)` | Method `obj:f(...)`. **T must be the class that declares `f`**, which is why `SpaceObject` registers `(Collisionable, setPosition)` (`src/spaceObjects/spaceObject.cpp:18`). Naming a subclass gives a template compile error (comment at `SP src/scriptInterfaceMagic.h:667-669`). |
| `REGISTER_SCRIPT_CLASS_CALLBACK(T, f)` | The method takes a Lua function (`onDestroyed`). |
| `REGISTER_SCRIPT_FUNCTION(f)` | A global Lua function. |

**Adding a Lua function, step by step**
1. In the `.h`, declare `void setSonarActive(bool active);` and, if needed, `bool getSonarActive();`.
2. In the `.cpp`, define the bodies. If the value must reach clients, store it in a member that is passed to `registerMemberReplication` in the constructor (section 3).
3. In the class's `REGISTER_SCRIPT_*` block, add the `///` doc lines and `REGISTER_SCRIPT_CLASS_FUNCTION(PlayerSpaceship, setSonarActive);`.
4. Rebuild. `script_reference.html` is regenerated in the build directory.

Types that convert automatically (the `convert<>` specialisations in `SP src/scriptInterfaceMagic.h`): `bool`, integers, `float`, `string`, `const char*`, `glm::vec2/3/4` (as 2/3/4 Lua values: `x,y = obj:getPosition()`), `glm::u8vec4` (a colour), `P<T>` and `T*` for script classes, `PVector<T>`, `std::vector<T>` (Lua table), and `std::optional<T>` (an optional argument). Anything else gives the same "no call handler" template error.

---

## 5. Build on Linux

Configure and build were tested on this machine (Linux Mint 22.3, GCC 13.3, CMake 3.28, ninja), out of tree, and produced the `EmptyEpsilon` binary. The run line below was **not** executed.

```bash
# deps (Debian/Ubuntu/Mint names; all already installed here)
sudo apt install build-essential cmake ninja-build libsdl2-dev libfreetype-dev libglm-dev python3

cd /mnt/data/Projects/EmptyEpsilon
cmake -S src-EmptyEpsilon -B build -G Ninja \
      -DSERIOUS_PROTON_DIR=$PWD/src-SeriousProton \
      -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_PROJECT_EmptyEpsilon_INCLUDE=$PWD/src-EmptyEpsilon/submarine/version.cmake   # pins version 2024.12.08, Carlo's release
cmake --build build -j8          # first build: ~485 steps, several minutes; after that only changed files

cd src-EmptyEpsilon && ../build/EmptyEpsilon    # run from the source dir: resources/ is a relative path (src/main.cpp:192)
```
- `SERIOUS_PROTON_DIR` defaults to `../SeriousProton` (`CMakeLists.txt:47`). Our folder is named `src-SeriousProton`, so the flag is **required**. Use an absolute path.
- **Pin the version, or builds will not connect.** By default `VERSION_NUMBER` is the **build date** (`CMakeLists.txt:31-33`, `cmake/config.h.in`). Server and client refuse each other on a mismatch (`SP src/multiplayer_client.cpp:113-117`, `SP src/multiplayer_server.cpp:250-263`). We pin to **2024.12.08**, Carlo's release, through `submarine/version.cmake`. **Risk:** replicated fields are sent by index (`SP src/multiplayer_server.cpp:183`). Once we add a replicated field (for example sonar data), a stock 2024.12.08 client still connects but mis-reads the data. From then on, every machine must run our build, never the stock release.
- Fast iteration: `cmake --build build` recompiles only what changed. Editing a widely included header (`spaceObject.h`, `playerSpaceship.h`) recompiles most of the game.
- Lua scenario files (`scripts/`) are **not** compiled. Edit them and restart the scenario.
- Upstream build docs: README.md "Build from source" points to the wiki (https://github.com/daid/EmptyEpsilon/wiki/Build). The wiki was not checked for this guide, and pages written after the ECS switch may list different steps.

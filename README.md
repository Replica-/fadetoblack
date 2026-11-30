# f2bgl


## About

f2bgl is a re-implementation of the engine for the 1995 game "Fade To Black"
by Delphine Software, originally reverse engineered by Grégory "cyxx" Montoir.


## Modern controls fork

This version adds a modern third person shooter control scheme on top of the
engine (on by default, `--classic-controls` restores the original layout):

| | |
|:---:|:---:|
| ![Over the shoulder camera and minimap](dist/screenshots/mouselook_shoulder.png) | ![Corridor with the minimap](dist/screenshots/mouselook_corridor.png) |
| Over the shoulder camera, crosshair and minimap | Exploring: the minimap shows the areas seen |
| ![E key prompt on a cupboard](dist/screenshots/mouselook_prompt.png) | ![Forced camera shown as an inset](dist/screenshots/mouselook_inset.png) |
| E key prompt on something usable | A camera forced by the game, shown as an inset |

- **Mouse look**: free aim left/right and up/down, WASD movement, crosshair
  that turns red over an enemy; shots go where the crosshair points.
- **Over the shoulder camera**: a third person camera behind Conrad, closer
  when aiming. When the game forces a camera view (cutscene cameras, fixed
  cameras), it is shown as a small inset in the top right corner instead of
  taking over the screen.
- **Camera through walls**: the camera keeps its distance; walls and objects
  between it and Conrad are sliced away so he is always in view.
- **Smooth rendering**: drawing is decoupled from the 20 game ticks per
  second (drawn at the display rate), with objects gliding and animation poses blended
  between ticks.
- **Movement**: strafe running with A/D (with a torso twist), walking
  backward with S, ducking with C, rolls with F, creeping forward step
  by step with W when the gun is out.
- **Camera**: mouse wheel for the camera distance, middle click resets it.
- **Weapons**: right click (or Q) draws and holsters the gun, left click
  fires, R reloads, hold Tab for an ammo wheel to switch ammo types.
- **Interaction**: an E key prompt shows on usable things near Conrad
  (switches, cupboards, chests, terminals, lifts); E walks him to it and
  uses it. Doors open as he walks up to them.
- **Minimap**: bottom right, green walls and yellow doors of the areas seen,
  turned with the aim.
- **Display**: ceilings drawn over the rooms, pixelated textures by default
  (no upscaling), FPS counter, Alt+Enter fullscreen toggle.
- **Windows build**: builds with MSYS2 (UCRT64), F5/F9 quick save/load, and a
  headless `--autotest` mode for scripted tests.

GitHub Actions builds Windows (a zip with `f2bgl.exe` and its DLLs) and Linux
(AppImage, Debian and Fedora packages) on every push to `main`
(`.github/workflows/ci.yml`, the builds are attached to each run). To publish
a release, push a version tag (`git tag v1.1.0 && git push origin v1.1.0`) or
run the Release workflow by hand from the Actions tab
(`.github/workflows/release.yml`).


## Running

You will need the original files of the PC release or PC demo.

By default, the program will try to load the game data files from the current
directory. The expected directory structure is :

```
	DELPHINE.INI
	TRIGO.DAT    - optional
	DATA/
	DATA/DRIVERS/
	DATA/SOUND/
	INSTDATA/    - optional
	TEXT/        - not present with demo version
	VOICE/       - not present with demo version
```

On Windows the game opens no console window: its messages go to `f2bgl.log`
in the current directory (the folder of `f2bgl.exe` when started from
Explorer).

Defaults can be changed using command line switches :

```
    Usage: f2bgl [OPTIONS]...
    --datapath=PATH             Path to data files (default '.')
    --language=EN|FR|GR|SP|IT   Language files to use (default 'EN')
    --playdemo                  Use inputs from .DEM files
    --level=NUM                 Start at level NUM
    --voice=EN|FR|GR            Voice files (default 'EN')
    --subtitles                 Display cutscene subtitles
    --savepath=PATH             Path to save files (default '.')
    --fullscreen                Fullscreen display (stretched)
    --fov=DEG                   Field of vision in degrees (75-130)
    --soundfont=FILE            SoundFont (.sf2) file for music
    --texturefilter=FILTER      Texture filter: nearest|linear (default 'nearest')
    --texturescaler=NAME        Texture scaler: point1x|point2x|scale2x|point3x|scale3x (default 'point1x')
    --mouse                     Enable mouse controls
    --no-fog                    Disable fog rendering
    --no-gouraud                Disable gouraud shading
```

## Controls

The game can be played with keyboard and mouse (default), a joystick or a gamepad.

Keyboard and mouse (default):

```
    Mouse          free look: left/right turns Conrad, up/down tilts the camera
                   (over the shoulder third person camera, closer when aiming;
                   it goes through the walls behind Conrad, they are cut away)
    Mouse wheel    camera distance (closer / further)
    Middle click   reset the camera distance
    W              run forward
    S              walk backward
    C              duck
    F              roll: forward, or with A / D / S sideways or backward
    W W / A A / D D  double tap: roll forward / left / right
    A / D          side step; with W or S: run diagonally (strafe) while
                   keeping the aim
    Shift          walk (or steps)
    Space          jump
    Left click     shoot (gun out) at what the crosshair points at (it turns
                   red over an enemy)
    Right click    draw / holster the gun
    Q              draw / holster the gun
    W (gun out)    creep forward step by step, the gun stays out
    R              reload gun
    E              near something you can use (switches, cupboards, chests,
                   terminals, lifts...) an E key prompt shows on
                   it, the highlighted one (closest to the crosshair, which
                   turns yellow) is used: Conrad walks to it and uses it.
                   Otherwise the action key of the original game. Also takes
                   items from an opened cupboard. Doors open by themselves
                   as Conrad walks to them
    Minimap        bottom right: the walls (green) and doors (yellow) of the
                   areas seen, turned with the aim (forward is up)
    Hold Tab       ammo wheel: point at an ammo type with the mouse, release
                   Tab to switch to it (Tab changes the category in the
                   inventory menu)
    4              next ammo type
    I              inventory menu
    U              use current item
    1 .. 5         use item #
    Escape         save/load menu (releases the mouse)
    F5 / F9        save / load game state
    Alt+Enter      toggle fullscreen
    F1             controls help, keyboard / mouse and controller (pauses
                   the game; F1 or Escape closes it)
    F3             toggle fog on/off
    --mouse-sensitivity=NUM   change mouse speed (default 50)
    --no-minimap              hide the minimap
    --max-fps=NUM             frame rate cap (default 60, 0 for no limit)
```

Use `--classic-controls` for the original keyboard layout below. Key mappings
for the classic layout can be changed by editing the file 'controls.cfg'.

Headless testing: `--autotest=FILE` runs a script of inputs with a hidden
window and no sound, saving screenshots to the save path. See the comment
above `struct AutoTest` in `src/main.cpp` for the commands.

Classic in-game keys (`--classic-controls`):

```
    Arrow Keys     move Conrad
    Alt / V        toggle gun mode
    Shift          walk (or steps)
    Ctrl / B       shoot
    Enter          reload gun
    Space          activate (or shoot)
    Tab            change inventory category
    Escape         save/load menu
    I              inventory menu
    J              jump
    U              use current item
    1 .. 5         use item #
    T              take screenshot
    S              save game state
    L              load game state
    + and -        change game state save slot
    F1             controls help
    F2             toggle flat/gouraud shading
    F3             toggle fog on/off
```

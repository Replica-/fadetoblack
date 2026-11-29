# f2bgl


## About

f2bgl is a re-implementation of the engine for the 1995 game "Fade To Black"
by Delphine Software, originally reverse engineered by Grégory "cyxx" Montoir.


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
    W              run forward
    S              walk backward
    C              duck
    A / D          side step; with W or S: run diagonally (strafe) while
                   keeping the aim
    Shift          walk (or steps)
    Space          jump
    Left / right   shoot (gun out) at what the crosshair points at (it turns
    click          red over an enemy). The buttons only shoot, use Q to draw
    Q              holster / draw the gun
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
    Tab            change inventory category
    I              inventory menu
    U              use current item
    1 .. 5         use item #
    Escape         save/load menu (releases the mouse)
    F5 / F9        save / load game state
    Alt+Enter      toggle fullscreen
    --mouse-sensitivity=NUM   change mouse speed (default 50)
    --no-minimap              hide the minimap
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
    F1             toggle fog on/off
    F2             toggle flat/gouraud shading
```

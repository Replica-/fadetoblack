/*
 * Fade To Black engine rewrite
 * Copyright (C) 2006-2012 Gregory Montoir (cyx@users.sourceforge.net)
 */

#include <getopt.h>
#include <math.h>
#include "file.h"
#include "game.h"
#include "mixer.h"
#include "sound.h"
#include "render.h"
#include "stub.h"

static const char *USAGE =
	"Fade2Black/OpenGL\n"
	"Usage: f2b [OPTIONS]...\n"
	"  --datapath=PATH             Path to PC data files (default '.')\n"
	"  --language=EN|FR|GR|SP|IT   Language files to use (default 'EN')\n"
	"  --playdemo                  Use inputs from .DEM files\n"
	"  --level=NUM                 Start at level NUM\n"
	"  --voice=EN|FR|GR            Voice files (default 'EN')\n"
	"  --subtitles                 Display cutscene subtitles\n"
	"  --savepath=PATH             Path to save files (default '.')\n"
	"  --fullscreen                Fullscreen display\n"
	"  --fov=DEG                   Field of vision in degrees (75-130)\n"
	"  --soundfont=FILE            SoundFont (.sf2) file for music\n"
	"  --texturefilter=FILTER      Texture filter: nearest|linear (default 'nearest')\n"
	"  --texturescaler=NAME        Texture scaler: point1x|point2x|scale2x|point3x|scale3x (default 'point1x')\n"
	"  --mouse                     Enable mouse controls (on-screen icons)\n"
	"  --classic-controls          Original keyboard controls (no WASD/mouse look)\n"
	"  --no-ceiling                Do not draw ceilings\n"
	"  --no-minimap                Do not draw the minimap (mouse look)\n"
	"  --max-fps=NUM               Frames drawn per second at most (default 60, 0 no limit)\n"
	"  --mouse-sensitivity=NUM     Mouse look sensitivity (default 50)\n"
	"  --no-fog                    Disable fog rendering\n"
	"  --no-gouraud                Disable gouraud shading\n"
	"  --psxpath=PATH              Path to PSX data files\n"
;

static const struct {
	FileLanguage lang;
	const char *str;
	bool voice;
} _languages[] = {
	{ kFileLanguage_EN, "EN", true  },
	{ kFileLanguage_FR, "FR", true  },
	{ kFileLanguage_GR, "GR", true  },
	{ kFileLanguage_SP, "SP", false },
	{ kFileLanguage_IT, "IT", false }
};

static FileLanguage parseLanguage(const char *language) {
	if (language) {
		for (int i = 0; i < ARRAYSIZE(_languages); ++i) {
			if (strcasecmp(_languages[i].str, language) == 0) {
				return _languages[i].lang;
			}
		}
	}
	return kFileLanguage_EN;
}

static FileLanguage parseVoice(const char *voice, FileLanguage lang) {
	switch (lang) {
	case kFileLanguage_SP:
	case kFileLanguage_IT:
		if (voice) {
			for (int i = 0; i < ARRAYSIZE(_languages); ++i) {
				if (strcasecmp(_languages[i].str, voice) == 0) {
					if (_languages[i].voice) {
						return _languages[i].lang;
					}
					break;
				}
			}
		}
		// default to English
		return kFileLanguage_EN;
	default:
		// voice must match text for other languages
		return lang;
	}
}

static char *_dataPath;
static char *_savePath;
static char *_psxDataPath;

struct GameStub_F2B : GameStub {

	enum {
		kStateCutscene,
		kStateGame,
		kStateInventory,
		kStateCabinet,
		kStateMenu,
		kStateInstaller,
	};

	Render *_render;
	Game *_g;
	GameParams _params;
	FileLanguage  _fileLanguage, _fileVoice;
	int _displayMode;
	int _fov;
	int _state, _nextState;
	int _slotState;
	bool _loadState, _saveState;
	int _screenshot;
	bool _takeScreenshot;
	char *_soundFont;
	RenderParams _renderParams;
	char *_textureFilter;
	char *_textureScaler;

	GameStub_F2B()
		: _render(0), _g(0),
		_fileLanguage(kFileLanguage_EN), _fileVoice(kFileLanguage_EN), _displayMode(kDisplayModeWindow) {
		memset(&_params, 0, sizeof(_params));
		_params.cheats = kCheatAutoReloadGun | kCheatActivateButtonToShoot | kCheatStepWithUpDownInShooting;
		_params.mouseLook = true;
		_params.ceiling = true;
		_params.minimap = true;
		_params.mouseLookSensitivity = 50;
		_soundFont = 0;
		memset(&_renderParams, 0, sizeof(_renderParams));
		_renderParams.fog = true;
		_renderParams.gouraud = true;
		_textureFilter = 0;
		_textureScaler = 0;
		_fov = 0;
	}

	void setState(int state) {
		// release
		switch (_state) {
		case kStateCutscene:
			_render->resizeOverlay(0, 0);
			// redraw screen after cutscene played at the end of a level
			if (_g->_changeLevel && _g->_displayPsxLevelLoadingScreen) {
				_g->_displayPsxLevelLoadingScreen = 1;
				_g->displayPsxLevelLoadingScreen();
			}
			break;
		case kStateCabinet:
			_g->finiCabinet();
			break;
		case kStateMenu:
			_g->finiMenu();
			break;
		case kStateInstaller:
			_g->finiInstaller();
			break;
		}
		// init
		switch (state) {
		case kStateCutscene:
			_g->_cut.load(_g->_cut._numToPlay);
			break;
		case kStateGame:
			_g->updatePalette();
			break;
		case kStateInventory:
			if (!_g->initInventory()) {
				return;
			}
			break;
		case kStateCabinet:
			_g->initCabinet();
			break;
		case kStateMenu:
			_g->initMenu();
			break;
		case kStateInstaller:
			_g->initInstaller();
			break;
		}
		_state = state;
	}

	virtual int setArgs(int argc, char *argv[]) {
		char *language = 0;
		char *voice = 0;
		_nextState = kStateCutscene;
		g_utilDebugMask = kDebug_INFO;
		while (1) {
			static struct option options[] = {
				{ "datapath",      required_argument, 0, 1 },
				{ "language",      required_argument, 0, 2 },
				{ "playdemo",      no_argument,       0, 3 },
				{ "level",         required_argument, 0, 4 },
				{ "voice",         required_argument, 0, 5 },
				{ "subtitles",     no_argument,       0, 6 },
				{ "savepath",      required_argument, 0, 7 },
				{ "debug",         required_argument, 0, 8 },
				{ "fullscreen",    no_argument,       0, 9 },
				{ "fov",           required_argument, 0, 10 },
				{ "alt-level",     required_argument, 0, 11 },
				{ "soundfont",     required_argument, 0, 12 },
				{ "texturefilter", required_argument, 0, 13 },
				{ "texturescaler", required_argument, 0, 14 },
				{ "mouse",         no_argument,       0, 15 },
				{ "touch",         no_argument,       0, 16 },
				{ "no-fog",        no_argument,       0, 17 },
				{ "no-gouraud",    no_argument,       0, 18 },
				{ "psxpath",       required_argument, 0, 19 },
				{ "cheats",        required_argument, 0, 20 },
				{ "classic-controls",  no_argument,       0, 21 },
				{ "mouse-sensitivity", required_argument, 0, 22 },
				{ "no-ceiling",        no_argument,       0, 23 },
				{ "no-minimap",        no_argument,       0, 24 },
				// debug
				{ "init-state",    required_argument, 0, 101 },
				{ 0, 0, 0, 0 }
			};
			int index;
			const int c = getopt_long(argc, argv, "", options, &index);
			if (c == -1) {
				break;
			}
			switch (c) {
			case 1:
				_dataPath = strdup(optarg);
				break;
			case 2:
				language = strdup(optarg);
				break;
			case 3:
				_params.playDemo = true;
				break;
			case 4:
				_params.levelNum = atoi(optarg);
				break;
			case 5:
				voice = strdup(optarg);
				break;
			case 6:
				_params.subtitles = true;
				break;
			case 7:
				_savePath = strdup(optarg);
				break;
			case 8:
				g_utilDebugMask |= atoi(optarg);
				break;
			case 9:
				_displayMode = kDisplayModeFullscreen;
				break;
			case 10:
				_fov = atoi(optarg);
				break;
			case 11: {
					static const char *levels[] = {
						"1", "2a", "2b", "2c", "3", "4a", "4b", "4c", "5a", "5b", "5c", "6a", "6b", 0
					};
					for (int i = 0; levels[i]; ++i) {
						if (strcasecmp(levels[i], optarg) == 0) {
							_params.levelNum = i;
							break;
						}
					}
				}
				break;
			case 12:
				_soundFont = strdup(optarg);
				_params.sf2 = _soundFont;
				break;
			case 13:
				_textureFilter = strdup(optarg);
				_renderParams.textureFilter = _textureFilter;
				break;
			case 14:
				_textureScaler = strdup(optarg);
				_renderParams.textureScaler = _textureScaler;
				break;
			case 15:
				_params.mouseMode = true;
				break;
			case 16:
				_params.touchMode = true;
				break;
			case 17:
				_renderParams.fog = false;
				break;
			case 18:
				_renderParams.gouraud = false;
				break;
			case 19:
				_psxDataPath = strdup(optarg);
				break;
			case 20:
				_params.cheats = atoi(optarg);
				break;
			case 21:
				_params.mouseLook = false;
				break;
			case 23:
				_params.ceiling = false;
				break;
			case 24:
				_params.minimap = false;
				break;
			case 22:
				_params.mouseLookSensitivity = atoi(optarg);
				if (_params.mouseLookSensitivity < 1) {
					_params.mouseLookSensitivity = 1;
				}
				break;
			case 101: {
					static struct {
						const char *name;
						int state;
					} states[] = {
						{ "game", kStateGame },
						{ "installer", kStateInstaller },
						{ "menu", kStateMenu },
						{ 0, -1 },
					};
					for (int i = 0; states[i].name; ++i) {
						if (strcasecmp(states[i].name, optarg) == 0) {
							_nextState = states[i].state;
							break;
						}
					}
				}
				break;
			default:
				printf("%s\n", USAGE);
				return -1;
			}
		}
		_fileLanguage = parseLanguage(language);
		_fileVoice = parseVoice(voice, _fileLanguage);
		free(language);
		language = 0;
		free(voice);
		voice = 0;
		return 0;
	}
	virtual int getDisplayMode() {
		return _displayMode;
	}
	virtual float getAspectRatio(bool widescreen) {
		return 4 / 3.;
	}
	virtual bool hasCursor() {
		return _params.mouseMode || _params.touchMode;
	}
	virtual int init() {
		if (!fileInit(_fileLanguage, _fileVoice, _dataPath ? _dataPath : ".", _savePath ? _savePath : ".")) {
			warning("Unable to find PC datafiles");
			return -2;
		}
		if (_psxDataPath) {
			if (!fileInitPsx(_psxDataPath)) {
				warning("Unable to find PlayStation datafiles");
				// PSX data is optional
			}
		}
		_render = new Render(&_renderParams);
		_g = new Game(_render, &_params);
		_g->init();
		_g->_cut._numToPlay = 47;
		_state = -1;
		setState(_nextState);
		_nextState = _state;
		_slotState = 0;
		_loadState = _saveState = false;
		_screenshot = 0;
		_takeScreenshot = false;
		return 0;
	}
	virtual void quit() {
		delete _g;
		_g = 0;
		delete _render;
		_render = 0;
		free(_dataPath);
		_dataPath = 0;
		free(_savePath);
		_savePath = 0;
		free(_psxDataPath);
		_psxDataPath = 0;
		free(_soundFont);
		_soundFont = 0;
		free(_textureFilter);
		_textureFilter = 0;
		free(_textureScaler);
		_textureScaler = 0;
	}
	virtual StubMixProc getMixProc(int rate, int fmt, void (*lock)(int)) {
		StubMixProc mix;
		mix.proc = Mixer::mixCb;
		mix.data = &_g->_snd._mix;
		_g->_snd._mix.setFormat(rate, fmt);
		_g->_snd._mix._lock = lock;
		return mix;
	}
	virtual void queueKeyInput(int keycode, int pressed) {
		switch (keycode) {
		case kKeyCodeLeft:
			if (pressed) _g->inp.dirMask |= kInputDirLeft;
			else _g->inp.dirMask &= ~kInputDirLeft;
			break;
		case kKeyCodeRight:
			if (pressed) _g->inp.dirMask |= kInputDirRight;
			else _g->inp.dirMask &= ~kInputDirRight;
			break;
		case kKeyCodeUp:
			if (pressed) _g->inp.dirMask |= kInputDirUp;
			else _g->inp.dirMask &= ~kInputDirUp;
			break;
		case kKeyCodeDown:
			if (pressed) _g->inp.dirMask |= kInputDirDown;
			else _g->inp.dirMask &= ~kInputDirDown;
			break;
		case kKeyCodeAlt:
			_g->inp.altKey = pressed;
			break;
		case kKeyCodeShift:
			_g->inp.shiftKey = pressed;
			break;
		case kKeyCodeCtrl:
			_g->inp.ctrlKey = pressed;
			break;
		case kKeyCodeSpace:
			_g->inp.spaceKey = pressed;
			break;
		case kKeyCodeTab:
			if (isMouseLookActive()) {
				_g->openAmmoWheel(pressed != 0); // hold Tab: ammo wheel (see Game::drawAmmoWheel)
			} else {
				_g->inp.tabKey = pressed; // the inventory screen: change category
			}
			break;
		case kKeyCodeEscape:
			_g->inp.escapeKey = pressed;
			break;
		case kKeyCodeI:
			_g->inp.inventoryKey = pressed;
			break;
		case kKeyCodeJ:
			_g->inp.jumpKey = pressed;
			break;
		case kKeyCodeU:
			_g->inp.useKey = pressed;
			break;
		case kKeyCodeReturn:
			_g->inp.enterKey = pressed;
			break;
		case kKeyCode1:
		case kKeyCode2:
		case kKeyCode3:
		case kKeyCode4:
		case kKeyCode5:
			_g->inp.numKeys[1 + keycode - kKeyCode1] = pressed;
			break;
		case kKeyCodePageUp:
			_g->inp.footStepKey = pressed;
			break;
		case kKeyCodePageDown:
			_g->inp.backStepKey = pressed;
			break;
		case kKeyCodeFarNear:
			_g->inp.farNear = pressed;
			break;
		case kKeyCodeCheatLifeCounter:
			_g->_params.cheats ^= kCheatLifeCounter;
			break;
		case kKeyCodeToggleFog:
			if (_renderParams.fog) { // only toggle if it has not been disabled
				_render->toggleFog();
			}
			break;
		case kKeyCodeToggleGouraudShading:
			if (_renderParams.gouraud) {
				_render->toggleGouraudShading();
			}
			break;
		case kKeyCodeHelp:
			if (pressed) {
				_g->_helpVisible = !_g->_helpVisible;
			}
			break;
		case kKeyCodeRoll:
			if (pressed) {
				_g->_rollRequest = true;
				_g->_rollRequestDir = 2; // the way A / D / S are held, forward otherwise
			}
			break;
		}
	}
	void queueTouchInput(int pointer, int x, int y, int down) {
		if (pointer >= 0 && pointer < kPlayerInputPointersCount) {
			_g->inp.pointers[pointer][1] = _g->inp.pointers[pointer][0];
			_g->inp.pointers[pointer][0].x = x;
			_g->inp.pointers[pointer][0].y = y;
			_g->inp.pointers[pointer][0].down = down != 0;
		}
	}
	virtual bool drawInterFrame(int msSinceTick) {
		if (_state != kStateGame || _nextState != _state || _loadState || _saveState) {
			return false;
		}
		return _g->drawInterFrame(msSinceTick);
	}
	virtual void doTick(unsigned int ticks) {
		if (_nextState != _state) {
			setState(_nextState);
		}
		_nextState = _state;
		switch (_state) {
		case kStateCutscene:
			if (!_g->updateCutscene(ticks)) {
				const int cutsceneNum = _g->_cut.changeToNext();
				if (_g->_cut._numToPlay < 0) {
					_nextState = kStateGame;
					if (_g->_level == kLevelGameOver || (g_isDemo && cutsceneNum == 43)) {
						// restart
						_g->_changeLevel = false;
						_g->_level = 0;
						_g->initLevel();
					}
				}
			}
			break;
		case kStateGame:
			if (_g->_changeLevel) {
				_g->_changeLevel = false;
				_g->initLevel(true);
			} else if (_g->_endGame) {
				_g->_endGame = false;
				_g->initLevel();
			}
			if (_g->_displayPsxLevelLoadingScreen) {
				if (_g->displayPsxLevelLoadingScreen()) {
					break;
				}
			}
			_g->updateGameInput();
			_g->doTick();
			if (_g->inp.inventoryKey) {
				_g->inp.inventoryKey = false;
				_nextState = kStateInventory;
			} else if (_g->inp.escapeKey) {
				_g->inp.escapeKey = false;
				_nextState = kStateMenu;
			} else if (_g->_cut._numToPlay >= 0 && _g->_cut._numToPlayCounter == 0) {
				_nextState = kStateCutscene;
			} else if (_g->_cabinetItemCount != 0) {
				_nextState = kStateCabinet;
			}
			break;
		case kStateInventory:
			_g->updateInventoryInput();
			_g->doInventory();
			if (_g->inp.inventoryKey || _g->inp.escapeKey) {
				_g->inp.inventoryKey = false;
				_g->inp.escapeKey = false;
				_g->closeInventory();
				_nextState = kStateGame;
			}
			break;
		case kStateCabinet:
			_g->doCabinet();
			if (_g->_cabinetItemCount == 0) {
				_nextState = kStateGame;
			}
			break;
		case kStateMenu:
			if (!_g->doMenu()) {
				_nextState = kStateGame;
			}
			if (_g->inp.escapeKey) {
				_g->inp.escapeKey = false;
				_nextState = kStateGame;
			}
			break;
		case kStateInstaller:
			_g->doInstaller();
			// _nextState = kStateGame
			break;
		}
		for (int pointer = 0; pointer < kPlayerInputPointersCount; ++pointer) {
			_g->inp.pointers[pointer][1].down = false;
		}
	}
	virtual void initGL(int w, int h, float *ar) {
		_render->resizeScreen(w, h, ar, _fov);
	}
	virtual void drawGL() {
		_render->drawOverlay();
		if (_loadState) {
			if (_state == kStateGame) {
				if (_g->loadGameState(_slotState)) {
					_g->setGameStateLoad(_slotState);
					debug(kDebug_INFO, "Loaded game state from slot %d", _slotState);
				}
			}
			_loadState = false;
		}
		if (_saveState) {
			if (_state == kStateGame) {
				if (_g->saveGameState(_slotState)) {
					_g->saveScreenshot(true, _slotState);
					_g->setGameStateSave(_slotState);
					debug(kDebug_INFO, "Saved game state to slot %d", _slotState);
				}
			}
			_saveState = false;
		}
		if (_takeScreenshot) {
			_g->saveScreenshot(false, _screenshot);
			_takeScreenshot = false;
			debug(kDebug_INFO, "Saved screenshot %d", _screenshot);
		}
	}
	virtual void saveState(int slot) {
		_slotState = slot;
		_saveState = true;
	}
	virtual void loadState(int slot) {
		_slotState = slot;
		_loadState = true;
	}
	virtual void takeScreenshot() {
		++_screenshot;
		_takeScreenshot = true;
	}
	virtual bool shouldVibrate() {
		return _g->_conradHit == 2;
	}
	virtual bool hasMouseLook() {
		return _params.mouseLook;
	}
	virtual bool isMouseLookActive() {
		return _state == kStateGame && _g->isMouseLookActive();
	}
	virtual void queueMouseLook(int dx, int dy) {
		if (isMouseLookActive() && _g->_ammoWheelOpen) {
			// the mouse points at an ammo type, the view does not turn
			static const int kMax = 400;
			_g->_ammoWheelX = CLIP(_g->_ammoWheelX + dx, -kMax, kMax);
			_g->_ammoWheelY = CLIP(_g->_ammoWheelY + dy, -kMax, kMax);
			return;
		}
		if (isMouseLookActive()) {
			_g->_mouseLookDx += dx * _g->_params.mouseLookSensitivity;
			_g->_mouseLookDy += dy * _g->_params.mouseLookSensitivity;
		}
	}
	virtual void dumpState(FILE *fp) {
		GameObject *o = _g->getObjectByKey(_g->_varsTable[kVarPlayerObject]);
		fprintf(fp, "x %d z %d y %d anim %d ", o ? ((o->xPosParent + o->xPos) >> 11) : 0, o ? ((o->zPosParent + o->zPos) >> 11) : 0, o ? ((o->yPosParent + o->yPos) >> kPosShift) : 0, o ? o->anim.currentAnimKey : 0);
		fprintf(fp, "world %d %d ", o ? o->xPosWorld >> 11 : 0, o ? o->zPosWorld >> 11 : 0);
		if (_g->_crossTarget) {
			fprintf(fp, "cross %d '%s' life %d ", _g->_crossTarget->objKey, _g->_crossTarget->name, _g->_crossTarget->specialData[1][18]);
		} else {
			fprintf(fp, "cross none ");
		}
		fprintf(fp, "target %d conv %d ", _g->_varsTable[12], _g->_aimConvergence);
		if (_g->_varsTable[12] != 0) {
			GameObject *t = _g->getObjectByKey(_g->_varsTable[12]);
			if (t) {
				fprintf(fp, "[tgt '%s' type 0x%x sub 0x%x flags 0x%x state %d frm %d,%d..%d,%d pos %d,%d] ", t->name, t->specialData[1][21], t->specialData[1][22], t->flags[1], t->state,
					t->xFrm1 >> 11, t->zFrm1 >> 11, t->xFrm2 >> 11, t->zFrm2 >> 11, (t->xPosParent + t->xPos) >> 11, (t->zPosParent + t->zPos) >> 11);
			}
		}
		for (int i = 0; o && i < _g->_sceneObjectsCount; ++i) {
			const SceneObject *so = &_g->_sceneObjectsTable[i];
			if (so->o == o) {
				fprintf(fp, "bbox %d..%d %d..%d sopitch %d ", so->xmin, so->xmax, so->zmin, so->zmax, so->pitch);
				break;
			}
		}
		fprintf(fp, "aim %d strafe %d ", _g->_aimYawValid ? _g->_aimYaw : -1, _g->_strafeOffset);
		fprintf(fp, "blended %d/%d ", _g->_blendStatBlended, _g->_blendStatMeshes);
		{ // the shoulder camera's distance from the body (tenths of a unit) and height
			const double cdx = (_g->_mainCam.x - _g->_mainCamPivotX) / 32768., cdz = (_g->_mainCam.z - _g->_mainCamPivotZ) / 32768.;
			fprintf(fp, "camoff %d camy %d ", (int)(sqrt(cdx * cdx + cdz * cdz) * 10 + .5), _g->_mainCam.y >> 15);
		}
		fprintf(fp, "campos %d %d cut %d %d ",_g->_mainCam.x >> 11, _g->_mainCam.z >> 11, _g->_camClipX >> 11, _g->_camClipZ >> 11);
		fprintf(fp, "camclip %d camdist %d/%d roll %d tuck %d ", _g->_camClipActive ? 1 : 0, _g->_camDistance >> 8, _g->_camDistanceTarget, _g->_rollTicks, _g->_rollTuckFrame);
		if (o) { // body height of the current animation frame (mesh units)
			const int16_t key = _g->_res.getChild(kResType_ANI, o->anim.currentAnimKey);
			const uint8_t *p_anifram = key ? _g->_res.getData(kResType_ANI, key, "ANIFRAM") : 0;
			if (p_anifram && p_anifram[2] == 9) {
				const int16_t f3dKey = READ_LE_UINT16(p_anifram);
				const uint8_t *p_form3d = _g->_res.getData(kResType_F3D, f3dKey, "FORM3D");
				const uint8_t *p_vertices = _g->_res.getData(kResType_F3D, f3dKey, "F3DDATA");
				if (p_form3d && p_vertices) {
					const int count = READ_LE_UINT16(p_form3d + 18);
					int ymin = 1 << 20, ymax = -(1 << 20);
					for (int i = 0; i < count; ++i) {
						const Vertex v = READ_VERTEX32(p_vertices + i * 4);
						ymin = MIN(ymin, v.y);
						ymax = MAX(ymax, v.y);
					}
					fprintf(fp, "poseh %d (y %d..%d) ", ymax - ymin, ymin, ymax);
				}
			}
		}
		if (_state == kStateGame) {
			GameObject *ammo[Game::kAmmoWheelMax];
			const int ammoCount = _g->getAmmoList(ammo, Game::kAmmoWheelMax);
			fprintf(fp, "ammolist");
			for (int i = 0; i < ammoCount; ++i) {
				fprintf(fp, "%s'%s' %d+%d", i ? ", " : " ", ammo[i]->text ? ammo[i]->text : "?", ammo[i]->customData[0], ammo[i]->customData[1]);
			}
			fprintf(fp, " wheel %d ", _g->_ammoWheelOpen ? 1 : 0);
		}
		fprintf(fp, "camstate %d inset %d viewkey %d tilt %d ", _g->_cameraState, _g->_mouseLookInset ? 1 : 0, _g->_cameraViewKey, _g->_mouseLookTilt);
		fprintf(fp, "state %d level %d mouselook %d yaw %d gunpos %d (var9 %d) life %d ammo %d aimInteractive %d\n",
			_state, _g->_level, isMouseLookActive() ? 1 : 0, o ? (o->pitch & 1023) : -1,
			_g->isConradInShootingPos() ? 1 : 0, _g->_varsTable[9], _g->_varsTable[kVarConradLife],
			_g->_objectsPtrTable[kObjPtrGun] ? _g->_objectsPtrTable[kObjPtrGun]->customData[0] : -1,
			(_state == kStateGame && _g->isAimingAtInteractiveObject()) ? 1 : 0);
		GameObject *hit = 0;
		if (_state == kStateGame && _g->isAimingAtInteractiveObject(&hit)) {
			if (hit) {
				fprintf(fp, "  rect: trigger x %d..%d z %d..%d  player x %d..%d z %d..%d\n",
					(hit->xPosParent + hit->xPos + hit->xFrm1) >> 11, (hit->xPosParent + hit->xPos + hit->xFrm2) >> 11,
					(hit->zPosParent + hit->zPos + hit->zFrm1) >> 11, (hit->zPosParent + hit->zPos + hit->zFrm2) >> 11,
					(o->xPosParent + o->xPos + o->xFrm1) >> 11, (o->xPosParent + o->xPos + o->xFrm2) >> 11,
					(o->zPosParent + o->zPos + o->zFrm1) >> 11, (o->zPosParent + o->zPos + o->zFrm2) >> 11);
				fprintf(fp, "  aim: object key %d name '%s' type 0x%x sub 0x%x flags1 0x%x parent '%s'\n", hit->objKey, hit->name, hit->specialData[1][21], hit->specialData[1][22], hit->flags[1], hit->o_parent ? hit->o_parent->name : "");
			} else {
				fprintf(fp, "  aim: door cell\n");
			}
		}
		fflush(fp);
	}
	virtual void setFps(int fps) {
		_g->_fpsDisplay = fps;
	}
	virtual bool isHelpVisible() {
		return _g->_helpVisible && _state == kStateGame;
	}
	virtual void hideHelp() {
		_g->_helpVisible = false;
	}
	virtual void debugTeleport(int x, int z, int yaw) {
		GameObject *o = _g->getObjectByKey(_g->_varsTable[kVarPlayerObject]);
		if (o) {
			o->xPos = (x << 11) - o->xPosParent;
			o->zPos = (z << 11) - o->zPosParent;
			o->pitch = yaw & 1023;
			_g->resetCollisionSlot(o);
			_g->_currentObject = o;
			_g->setCollisionSlotsUsingCallback1(o->xPosParent + o->xPos, o->zPosParent + o->zPos, &Game::collisionSlotCb2);
		}
	}
	virtual void dumpNearbyObjects(FILE *fp) {
		GameObject *o_ply = _g->getObjectByKey(_g->_varsTable[kVarPlayerObject]);
		if (!o_ply || _state != kStateGame) {
			return;
		}
		const int cx = (o_ply->xPosParent + o_ply->xPos) >> 19;
		const int cz = (o_ply->zPosParent + o_ply->zPos) >> 19;
		// map around the player: '#' wall, 'D' door, '.' floor, '@' player, other types as digits
		fprintf(fp, "  map (player cell %d,%d, x right, z down)\n", cx, cz);
		for (int z = cz - 6; z <= cz + 6; ++z) {
			fprintf(fp, "  %3d ", z);
			for (int x = cx - 10; x <= cx + 10; ++x) {
				char c = ' ';
				if (x >= 0 && x < kMapSizeX && z >= 0 && z < kMapSizeZ) {
					CellMap *cell = _g->getCellMap(x, z);
					if (x == cx && z == cz) c = '@';
					else if (cell->isDoor) c = 'D';
					else if (cell->type == 0) c = '.';
					else if (cell->type == 1) c = '#';
					else if (cell->type == 20) c = 'w';
					else c = 'a' + (cell->type % 26);
				}
				fputc(c, fp);
			}
			fputc('\n', fp);
		}
		for (int x = cx - 3; x <= cx + 3; ++x) {
			for (int z = cz - 3; z <= cz + 3; ++z) {
				if (x < 0 || x >= kMapSizeX || z < 0 || z >= kMapSizeZ) {
					continue;
				}
				CellMap *cell = _g->getCellMap(x, z);
				if (cell->isDoor) {
					fprintf(fp, "  cell %d,%d door type %d\n", x - cx, z - cz, cell->type);
				}
				for (CollisionSlot *slot = cell->colSlot; slot; slot = slot->next) {
					GameObject *o = slot->o;
					fprintf(fp, "  box %d..%d %d..%d ", (o->xPosParent + o->xPos + o->xFrm1) >> 11, (o->xPosParent + o->xPos + o->xFrm2) >> 11,
					(o->zPosParent + o->zPos + o->zFrm1) >> 11, (o->zPosParent + o->zPos + o->zFrm2) >> 11);
				fprintf(fp, "  cell %d,%d obj %d '%s' parent '%s' type 0x%x sub 0x%x flags 0x%x/0x%x state %d sd8 0x%x sd23 %d script %d\n",
						x - cx, z - cz, o->objKey, o->name ? o->name : "", (o->o_parent && o->o_parent->name) ? o->o_parent->name : "",
						o->specialData[1][21], o->specialData[1][22], o->flags[0], o->flags[1], o->state, o->specialData[1][8], o->specialData[1][23], o->scriptKey);
				}
			}
		}
		fflush(fp);
	}
	// headless tests: the ammo of a cupboard item (named) goes to the inventory, as
	// Game::doCabinet does when the item is taken
	virtual void debugGiveAmmo(const char *arg) {
		if (_state != kStateGame) {
			return;
		}
		char itemName[64]; // the test script turns '_' into spaces
		snprintf(itemName, sizeof(itemName), "%s", arg);
		for (char *p = itemName; *p; ++p) {
			if (*p == ' ') *p = '_';
		}
		// the objects tree, depth first (cupboard items are not on the map)
		GameObject *stack[256];
		int sp = 0;
		stack[sp++] = _g->_objectsPtrTable[kObjPtrWorld];
		while (sp > 0) {
			GameObject *item = stack[--sp];
			for (; item; item = item->o_next) {
				if (item->o_child && sp < 256) {
					stack[sp++] = item->o_child;
				}
				if (item->name && strcmp(item->name, itemName) == 0) {
					GameObject *ammo = _g->getObjectByKey(item->customData[0]);
					GameObject *category = ammo ? _g->getObjectByKey(ammo->customData[3]) : 0;
					if (!ammo || !category) {
						fprintf(stdout, "autotest: giveammo '%s': no ammo type\n", itemName);
						return;
					}
					_g->setObjectParent(ammo, category);
					ammo->customData[1] += item->specialData[1][18];
					if (_g->getMessage(ammo->objKey, 0, &_g->_tmpMsg) && _g->_tmpMsg.data) {
						ammo->text = (const char *)_g->_tmpMsg.data;
					}
					fprintf(stdout, "autotest: giveammo '%s': '%s' +%d\n", itemName, ammo->text ? ammo->text : "?", item->specialData[1][18]);
					return;
				}
			}
		}
		fprintf(stdout, "autotest: giveammo '%s': not found\n", itemName);
	}
	virtual void debugCameraYaw(int yaw) {
		_g->_debugCamYaw = yaw;
	}
	virtual void dumpCameraGrid(FILE *fp) {
		_g->dumpCameraGrid(fp);
	}
	virtual void debugRollAngle(int angle) {
		_g->_debugRollAngle = angle;
	}
	// headless tests: the animation nodes whose frame is a mesh of the player's model
	// (same polygons as his current frame), with the body height of that frame
	virtual void debugScanAnims(FILE *fp) {
		GameObject *o = _g->getObjectByKey(_g->_varsTable[kVarPlayerObject]);
		if (!o || _state != kStateGame) {
			return;
		}
		Resource &res = _g->_res;
		const int16_t cur = res.getChild(kResType_ANI, o->anim.currentAnimKey);
		const uint8_t *p_cur = cur ? res.getData(kResType_ANI, cur, "ANIFRAM") : 0;
		if (!p_cur || p_cur[2] != 9) {
			return;
		}
		const uint8_t *f_cur = res.getData(kResType_F3D, READ_LE_UINT16(p_cur), "FORM3D");
		const int polyKey = READ_LE_UINT16(f_cur + 16);
		const int vcount = READ_LE_UINT16(f_cur + 18);
		fprintf(fp, "scananims: player poly %d vertices %d\n", polyKey, vcount);
		for (int key = 1; key < res._treesTableCount[kResType_ANI]; ++key) {
			const int16_t frame = res.getChild(kResType_ANI, key);
			if (frame <= 0 || frame >= res._treesTableCount[kResType_ANI] || !res._treesTable[kResType_ANI][frame].data) {
				continue;
			}
			const uint8_t *p_anifram = res.getData(kResType_ANI, frame, "ANIFRAM");
			if (!p_anifram || p_anifram[2] != 9) {
				continue;
			}
			const int16_t f3dKey = READ_LE_UINT16(p_anifram);
			if (f3dKey <= 0 || f3dKey >= res._treesTableCount[kResType_F3D] || !res._treesTable[kResType_F3D][f3dKey].data) {
				continue;
			}
			const uint8_t *p_form3d = res.getData(kResType_F3D, f3dKey, "FORM3D");
			const uint8_t *p_vertices = res.getData(kResType_F3D, f3dKey, "F3DDATA");
			if (!p_form3d || !p_vertices || READ_LE_UINT16(p_form3d + 16) != polyKey) {
				continue;
			}
			const int count = READ_LE_UINT16(p_form3d + 18);
			int ymin = 1 << 20, ymax = -(1 << 20);
			for (int i = 0; i < count; ++i) {
				const Vertex v = READ_VERTEX32(p_vertices + i * 4);
				ymin = MIN(ymin, v.y);
				ymax = MAX(ymax, v.y);
			}
			fprintf(fp, "scananims: key %d h %d\n", key, ymax - ymin);
		}
		fflush(fp);
	}
	// every object with a collision box in the level (headless tests)
	virtual void dumpAllObjects(FILE *fp) {
		if (_state != kStateGame) {
			return;
		}
		GameObject *o_ply = _g->getObjectByKey(_g->_varsTable[kVarPlayerObject]);
		static GameObject *seen[4096];
		int seenCount = 0;
		for (int x = 0; x < kMapSizeX; ++x) {
			for (int z = 0; z < kMapSizeZ; ++z) {
				for (CollisionSlot *slot = _g->getCellMap(x, z)->colSlot; slot; slot = slot->next) {
					GameObject *o = slot->o;
					bool dup = false;
					for (int i = 0; i < seenCount && !dup; ++i) {
						dup = (seen[i] == o);
					}
					if (dup || seenCount >= 4096) {
						continue;
					}
					seen[seenCount++] = o;
					fprintf(fp, "  all cell %d,%d obj %d '%s' parent '%s' type 0x%x sub 0x%x flags 0x%x/0x%x state %d script %d use %d\n",
						x, z, o->objKey, o->name ? o->name : "", (o->o_parent && o->o_parent->name) ? o->o_parent->name : "",
						o->specialData[1][21], o->specialData[1][22], o->flags[0], o->flags[1], o->state, o->scriptKey,
						(o_ply && _g->isInteractableObject(o, o_ply)) ? 1 : 0);
				}
			}
		}
		fflush(fp);
	}
	virtual void queueMouseButton(int button, int down) {
		switch (button) {
		case 0:
			if (down && !_g->_mouseLeftDown) {
				_g->_mouseLeftPressed = true;
			}
			_g->_mouseLeftDown = down != 0;
			break;
		case 1:
			if (down && !_g->_mouseRightDown) {
				_g->_mouseRightPressed = true;
			}
			_g->_mouseRightDown = down != 0;
			break;
		case 2:
			if (down) {
				_g->_camDistanceTarget = Game::kCamDistanceDefault; // middle click: default distance
			}
			break;
		}
	}
	// mouse look: a second press of W, A or D within 300 ms rolls that way (forward,
	// left, right)
	virtual void queueKeyTap(int keycode) {
		if (!isMouseLookActive() || _g->_helpVisible) {
			return;
		}
		int dir;
		switch (keycode) {
		case kKeyCodeUp:
			dir = 0;
			break;
		case kKeyCodeLeft:
			dir = -1;
			break;
		case kKeyCodeRight:
			dir = 1;
			break;
		default:
			_g->_lastTapKey = 0;
			return;
		}
		static const int kDoubleTapTicks = 6; // 300 ms
		if (_g->_lastTapKey == keycode && _g->_ticks - _g->_lastTapTick <= kDoubleTapTicks) {
			_g->_rollRequest = true;
			_g->_rollRequestDir = dir;
			_g->_lastTapKey = 0;
		} else {
			_g->_lastTapKey = keycode;
			_g->_lastTapTick = _g->_ticks;
		}
	}
	virtual void queueMouseWheel(int steps) {
		if (isMouseLookActive() && !_g->_helpVisible) {
			_g->_camDistanceTarget = CLIP(_g->_camDistanceTarget - steps * Game::kCamDistanceStep, (int)Game::kCamDistanceMin, (int)Game::kCamDistanceMax);
		}
	}
};

extern "C" {
	GameStub *GameStub_create() {
		return new GameStub_F2B;
	}
}

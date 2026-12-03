/*
 * Fade To Black engine rewrite
 * Copyright (C) 2006-2012 Gregory Montoir (cyx@users.sourceforge.net)
 */

#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <version.h>
#include "stub.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// Windows: the program is built as a windowed application (no console). With
// nowhere to print (started from Explorer, a shortcut...), the output goes to
// f2bgl.log in the current directory. When the output is redirected (a pipe or
// a file, the headless tests), it stays there.
static void setupLogFile() {
#ifdef _WIN32
	HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
	if (h != 0 && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN) {
		return;
	}
	if (freopen("f2bgl.log", "w", stdout)) {
		setvbuf(stdout, 0, _IONBF, 0); // keep the lines up to a crash
		if (freopen("f2bgl.log", "a", stderr)) {
			setvbuf(stderr, 0, _IONBF, 0);
		}
	}
#endif
}

const char *g_caption = "Fade2Black/OpenGL";

static const char *kIconBmp = "icon.bmp";

static float gAspectRatio;

static const int kDefaultW = 640;
static const int kDefaultH = 480;

static int gWindowW = kDefaultW;
static int gWindowH = kDefaultH;

static float _aspectRatio[4];

static int gScale = 2;
static int gSaveSlot = 1;

static const int kTickDuration = 50;

static const char *kControlsCfg = "controls.cfg";

static const int kJoystickDefaultIndex = 0;
static const int kJoystickCommitValue = 16384;

static const int kJoystickMapSize = 8;
static int gJoystickMap[kJoystickMapSize];

static const int kGamepadMapSize = SDL_CONTROLLER_BUTTON_MAX;
static int gGamepadMap[kGamepadMapSize];

static const int gKeyScancodeMapSize = 512;
static int gKeyScancodeMap[gKeyScancodeMapSize];

static int readKeyMap(FILE *fp) {
	static const char *kKeyboardScancode = "keyboard.scancode.";
	static const char *kGamepadButton = "gamepad.button.";
	static const char *kJoystickButton = "joystick.button.";
	static const struct {
		const char *keyword;
		int keyMapping;
	} mappings[] = {
		{ "gun_mode", kKeyCodeAlt },
		{ "shoot", kKeyCodeCtrl },
		{ "walk", kKeyCodeShift },
		{ "activate", kKeyCodeSpace },
		{ "reload_gun", kKeyCodeReturn },
		{ "change_inventory", kKeyCodeTab },
		{ "escape", kKeyCodeEscape },
		{ "inventory", kKeyCodeI },
		{ "jump", kKeyCodeJ },
		{ "use", kKeyCodeU },
		{ "item1", kKeyCode1 },
		{ "item2", kKeyCode2 },
		{ "item3", kKeyCode3 },
		{ "item4", kKeyCode4 },
		{ "item5", kKeyCode5 },
		{ "foot_step", kKeyCodePageUp },
		{ "back_step", kKeyCodePageDown },
		{ 0, -1 }
	};
	static const struct {
		const char *name;
		int code;
	} buttons[] = {
		{ "back", SDL_CONTROLLER_BUTTON_BACK },
		{ "guide", SDL_CONTROLLER_BUTTON_GUIDE },
		{ "start", SDL_CONTROLLER_BUTTON_START },
		{ "leftstick", SDL_CONTROLLER_BUTTON_LEFTSTICK },
		{ "leftshoulder", SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
		{ "rightstick", SDL_CONTROLLER_BUTTON_RIGHTSTICK },
		{ "rightshoulder", SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
		{ "a", SDL_CONTROLLER_BUTTON_A },
		{ "b", SDL_CONTROLLER_BUTTON_B },
		{ "x", SDL_CONTROLLER_BUTTON_X },
		{ "y", SDL_CONTROLLER_BUTTON_Y },
		{ 0, -1 }
	};
	int lineNumber = 0;
	int mappingCount = 0;
	char buf[256];
	while (fgets(buf, sizeof(buf), fp)) {
		++lineNumber;
		if (buf[0] == '#') {
			continue;
		}
		const char *p = strchr(buf, '=');
		if (p) {
			++p;
			while (*p && isspace(*p)) {
				++p;
			}
			int keyMapping = -1;
			if (*p) {
				for (int i = 0; mappings[i].keyword; ++i) {
					if (strncmp(p, mappings[i].keyword, strlen(mappings[i].keyword)) == 0) {
						keyMapping = mappings[i].keyMapping;
						break;
					}
				}
			}
			if (keyMapping == -1) {
				fprintf(stderr, "Unknown key mapping '%s' (line %d)\n", p, lineNumber);
				continue;
			}
			if (strncmp(buf, kKeyboardScancode, strlen(kKeyboardScancode)) == 0) {
				int scancode = atoi(buf + strlen(kKeyboardScancode));
				if (scancode >= 0 && scancode < gKeyScancodeMapSize) {
					gKeyScancodeMap[scancode] = keyMapping;
					++mappingCount;
				} else {
					fprintf(stderr, "Unhandled scancode %d (line %d)\n", scancode, lineNumber);
				}
			} else if (strncmp(buf, kGamepadButton, strlen(kGamepadButton)) == 0) {
				const char *name = buf + strlen(kGamepadButton);
				for (int i = 0; buttons[i].name; ++i) {
					if (strncmp(name, buttons[i].name, strlen(buttons[i].name)) == 0) {
						int button = buttons[i].code;
						if (button >= 0 && button < kGamepadMapSize) {
							gGamepadMap[button] = keyMapping;
							++mappingCount;
						} else {
							fprintf(stderr, "Unhandled gamepad button %d (line %d)\n", button, lineNumber);
						}
						break;
					}
				}
			} else if (strncmp(buf, kJoystickButton, strlen(kJoystickButton)) == 0) {
				int button = atoi(buf + strlen(kJoystickButton));
				if (button >= 0 && button < kJoystickMapSize) {
					gJoystickMap[button] = keyMapping;
					++mappingCount;
				} else {
					fprintf(stderr, "Unhandled joystick button %d (line %d)\n", button, lineNumber);
				}
			}
		}
	}
	return mappingCount;
}

// WASD + mouse aim layout. Mouse: look/aim, left click shoot, right click
// interact (when aiming at something) or draw/holster the gun.
static void setupMouseLookKeyMap() {
	gKeyScancodeMap[SDL_SCANCODE_W]      = kKeyCodeUp;
	gKeyScancodeMap[SDL_SCANCODE_S]      = kKeyCodePageDown; // walk backward (repeated back steps)
	gKeyScancodeMap[SDL_SCANCODE_C]      = kKeyCodeDown;     // duck
	gKeyScancodeMap[SDL_SCANCODE_A]      = kKeyCodeLeft;
	gKeyScancodeMap[SDL_SCANCODE_D]      = kKeyCodeRight;
	gKeyScancodeMap[SDL_SCANCODE_SPACE]  = kKeyCodeJ;      // jump
	gKeyScancodeMap[SDL_SCANCODE_R]      = kKeyCodeReturn; // reload
	gKeyScancodeMap[SDL_SCANCODE_E]      = kKeyCodeSpace;  // interact (keyboard fallback)
	gKeyScancodeMap[SDL_SCANCODE_RETURN] = kKeyCodeReturn;
	gKeyScancodeMap[SDL_SCANCODE_LSHIFT] = kKeyCodeShift;  // walk
	gKeyScancodeMap[SDL_SCANCODE_RSHIFT] = kKeyCodeShift;
	gKeyScancodeMap[SDL_SCANCODE_LCTRL]  = kKeyCodeCtrl;
	gKeyScancodeMap[SDL_SCANCODE_RCTRL]  = kKeyCodeCtrl;
	gKeyScancodeMap[SDL_SCANCODE_Q]      = kKeyCodeAlt; // holster / draw the gun
	gKeyScancodeMap[SDL_SCANCODE_F]      = kKeyCodeRoll; // combat roll
	gKeyScancodeMap[SDL_SCANCODE_LALT]   = 0; // the clicks draw the gun, Alt is kept for Alt+Enter
	gKeyScancodeMap[SDL_SCANCODE_RALT]   = 0;
	gKeyScancodeMap[SDL_SCANCODE_TAB]    = kKeyCodeTab;
	gKeyScancodeMap[SDL_SCANCODE_ESCAPE] = kKeyCodeEscape;
	gKeyScancodeMap[SDL_SCANCODE_I]      = kKeyCodeI;
	gKeyScancodeMap[SDL_SCANCODE_U]      = kKeyCodeU;
	gKeyScancodeMap[SDL_SCANCODE_H]      = kKeyCodeFarNear;
	gKeyScancodeMap[SDL_SCANCODE_V]      = 0;
	gKeyScancodeMap[SDL_SCANCODE_B]      = 0;
	gKeyScancodeMap[SDL_SCANCODE_J]      = 0;
	gKeyScancodeMap[SDL_SCANCODE_K]      = 0;
	for (int i = 0; i < 5; ++i) {
		gKeyScancodeMap[SDL_SCANCODE_1 + i] = kKeyCode1 + i;
	}
}

static void setupKeyMap(bool mouseLook) {
	// keyboard
	gKeyScancodeMap[SDL_SCANCODE_LEFT]   = kKeyCodeLeft;
	gKeyScancodeMap[SDL_SCANCODE_RIGHT]  = kKeyCodeRight;
	gKeyScancodeMap[SDL_SCANCODE_UP]     = kKeyCodeUp;
	gKeyScancodeMap[SDL_SCANCODE_DOWN]   = kKeyCodeDown;
	// gamepad
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_UP]    = kKeyCodeUp;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_DOWN]  = kKeyCodeDown;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_LEFT]  = kKeyCodeLeft;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] = kKeyCodeRight;

	// read controls mapping from file (classic controls only)
	FILE *fp = mouseLook ? 0 : fopen(kControlsCfg, "rb");
	if (fp) {
		const int mappingCount = readKeyMap(fp);
		fclose(fp);
		// use built-in mapping if no keys have been mapped
		if (mappingCount != 0) {
			return;
		}
	}
	// keyboard
	gKeyScancodeMap[SDL_SCANCODE_LALT]   = kKeyCodeAlt;
	gKeyScancodeMap[SDL_SCANCODE_RALT]   = kKeyCodeAlt;
	gKeyScancodeMap[SDL_SCANCODE_LSHIFT] = kKeyCodeShift;
	gKeyScancodeMap[SDL_SCANCODE_RSHIFT] = kKeyCodeShift;
	gKeyScancodeMap[SDL_SCANCODE_LCTRL]  = kKeyCodeCtrl;
	gKeyScancodeMap[SDL_SCANCODE_RCTRL]  = kKeyCodeCtrl;
	gKeyScancodeMap[SDL_SCANCODE_SPACE]  = kKeyCodeSpace;
	gKeyScancodeMap[SDL_SCANCODE_RETURN] = kKeyCodeReturn;
	gKeyScancodeMap[SDL_SCANCODE_TAB]    = kKeyCodeTab;
	gKeyScancodeMap[SDL_SCANCODE_ESCAPE] = kKeyCodeEscape;
	gKeyScancodeMap[SDL_SCANCODE_I]      = kKeyCodeI;
	gKeyScancodeMap[SDL_SCANCODE_J]      = kKeyCodeJ;
	gKeyScancodeMap[SDL_SCANCODE_U]      = kKeyCodeU;
	gKeyScancodeMap[SDL_SCANCODE_V]      = kKeyCodeAlt;
	gKeyScancodeMap[SDL_SCANCODE_B]      = kKeyCodeCtrl;
	gKeyScancodeMap[SDL_SCANCODE_H]      = kKeyCodeFarNear;
	gKeyScancodeMap[SDL_SCANCODE_K]      = kKeyCodeFarNear;
	gKeyScancodeMap[SDL_SCANCODE_PAGEUP]   = kKeyCodePageUp;
	gKeyScancodeMap[SDL_SCANCODE_PAGEDOWN] = kKeyCodePageDown;
	for (int i = 0; i < 5; ++i) {
		gKeyScancodeMap[SDL_SCANCODE_1 + i] = kKeyCode1 + i;
	}
	// joystick buttons
	gJoystickMap[0] = kKeyCodeAlt;
	gJoystickMap[1] = kKeyCodeShift;
	gJoystickMap[2] = kKeyCodeCtrl;
	gJoystickMap[3] = kKeyCodeSpace;
	gJoystickMap[4] = kKeyCodeI;
	gJoystickMap[5] = kKeyCodeJ;
	gJoystickMap[6] = kKeyCodeU;
	gJoystickMap[7] = kKeyCodeReturn;
	// gamecontroller buttons
	gGamepadMap[SDL_CONTROLLER_BUTTON_A] = kKeyCodeAlt;
	gGamepadMap[SDL_CONTROLLER_BUTTON_B] = kKeyCodeSpace;
	gGamepadMap[SDL_CONTROLLER_BUTTON_X] = kKeyCodeCtrl;
	gGamepadMap[SDL_CONTROLLER_BUTTON_Y] = kKeyCodeU;
	gGamepadMap[SDL_CONTROLLER_BUTTON_BACK]  = kKeyCodeEscape;
	gGamepadMap[SDL_CONTROLLER_BUTTON_GUIDE] = kKeyCodeI;
	gGamepadMap[SDL_CONTROLLER_BUTTON_START] = kKeyCodeI;
	gGamepadMap[SDL_CONTROLLER_BUTTON_LEFTSTICK]     = kKeyCodeJ;
	gGamepadMap[SDL_CONTROLLER_BUTTON_LEFTSHOULDER]  = kKeyCodeJ;
	gGamepadMap[SDL_CONTROLLER_BUTTON_RIGHTSTICK]    = kKeyCodeShift;
	gGamepadMap[SDL_CONTROLLER_BUTTON_RIGHTSHOULDER] = kKeyCodeShift;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_UP]    = kKeyCodeUp;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_DOWN]  = kKeyCodeDown;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_LEFT]  = kKeyCodeLeft;
	gGamepadMap[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] = kKeyCodeRight;
	if (mouseLook) {
		// keyboard layout overrides the classic keys (gamepad/joystick mappings are kept)
		setupMouseLookKeyMap();
	}
}

static void lockAudio(int lock) {
	if (lock) {
		SDL_LockAudio();
	} else {
		SDL_UnlockAudio();
	}
}

static void setupAudio(GameStub *stub) {
	SDL_AudioSpec desired;
	memset(&desired, 0, sizeof(desired));
	desired.freq = 22050;
	desired.format = AUDIO_S16SYS;
	desired.channels = 2;
	desired.samples = 4096;
	StubMixProc mix = stub->getMixProc(desired.freq, desired.format, lockAudio);
	if (mix.proc) {
		desired.callback = mix.proc;
		desired.userdata = mix.data;
		if (SDL_OpenAudio(&desired, 0) == 0) {
			SDL_PauseAudio(0);
		}
	}
}

static void setAspectRatio(int w, int h) {
	const float currentAspectRatio = w / (float)h;
	// pillar box
	if (currentAspectRatio > gAspectRatio) {
		const float inset = 1. - gAspectRatio / currentAspectRatio;
		_aspectRatio[0] = inset / 2;
		_aspectRatio[1] = 0.;
		_aspectRatio[2] = 1. - inset;
		_aspectRatio[3] = 1.;
		return;
	}
	// letter box
	if (currentAspectRatio < gAspectRatio) {
		const float inset = 1. - currentAspectRatio / gAspectRatio;
		_aspectRatio[0] = 0.;
		_aspectRatio[1] = inset / 2;
		_aspectRatio[2] = 1.;
		_aspectRatio[3] = 1. - inset;
		return;
	}
}

static int transformPointerX(int x) {
	return int((x - _aspectRatio[0] * gWindowW) * 320 / (_aspectRatio[2] * gWindowW));
}

static int transformPointerY(int y) {
	return int((y - _aspectRatio[1] * gWindowH) * 200 / (_aspectRatio[3] * gWindowH));
}

// --autotest=FILE : headless scripted run. The window stays hidden, audio uses the
// dummy driver and the mouse is not grabbed; script commands are pushed as SDL events
// so they take the same path as real input. One command per line:
//   wait N                 run N main loop iterations (50ms each)
//   key NAME down|up|tap   SDL scancode name: W, A, S, D, Space, Return, Escape, I, R, E...
//   altenter               Alt+Enter (fullscreen toggle)
//   mouse DX               relative mouse motion
//   lmb|rmb down|up|click  mouse buttons
//   shot NAME              save a screenshot (f2bgl-screenshot-NNN.tga in savepath)
//   state                  print game state (yaw, gun mode, ...)
//   interframe DX [DY] NAME  after the next tick move the mouse and save the next
//                          render-only frame (mouse look between game ticks)
//   quit
struct AutoTest {
	FILE *fp;
	int waitTicks;
	int shotNum;
	bool done;
	int interFrameDx, interFrameDy;
	bool interFramePending;
	int interFrames; // render-only frames drawn since the last 'state'

	AutoTest() : fp(0), waitTicks(0), shotNum(0), done(false), interFrameDx(0), interFrameDy(0), interFramePending(false), interFrames(0) {}

	static void pushKey(SDL_Scancode sc, bool down, uint16_t mod = 0) {
		SDL_Event ev;
		memset(&ev, 0, sizeof(ev));
		ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
		ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
		ev.key.keysym.scancode = sc;
		ev.key.keysym.sym = SDL_GetKeyFromScancode(sc);
		ev.key.keysym.mod = mod;
		SDL_PushEvent(&ev);
	}
	static void pushButton(int button, bool down) {
		SDL_Event ev;
		memset(&ev, 0, sizeof(ev));
		ev.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		ev.button.button = button;
		ev.button.state = down ? SDL_PRESSED : SDL_RELEASED;
		SDL_PushEvent(&ev);
	}
	// returns false when the script asks to quit
	bool step(GameStub *stub, SDL_Window *window) {
		if (done) {
			return true;
		}
		if (waitTicks > 0) {
			--waitTicks;
			return true;
		}
		flushPending();
		char line[256];
		while (fgets(line, sizeof(line), fp)) {
			char cmd[32] = "", arg1[64] = "", arg2[32] = "";
			// key names may contain a space ("Left Shift"): use '_' in the script
			if (sscanf(line, "%31s %63s %31s", cmd, arg1, arg2) < 1 || cmd[0] == '#') {
				continue;
			}
			for (char *p = arg1; *p; ++p) {
				if (*p == '_') *p = ' ';
			}
			fprintf(stdout, "autotest: %s %s %s\n", cmd, arg1, arg2);
			if (strcmp(cmd, "wait") == 0) {
				waitTicks = atoi(arg1);
				return true;
			} else if (strcmp(cmd, "key") == 0) {
				const SDL_Scancode sc = SDL_GetScancodeFromName(arg1);
				if (sc == SDL_SCANCODE_UNKNOWN) {
					fprintf(stdout, "autotest: unknown key '%s'\n", arg1);
					continue;
				}
				if (strcmp(arg2, "up") != 0) {
					pushKey(sc, true);
				}
				if (strcmp(arg2, "down") != 0) {
					if (strcmp(arg2, "tap") == 0) {
						waitTicks = 2; // let the game see the key held
						pendingKeyUp = sc;
						return true;
					}
					pushKey(sc, false);
				}
			} else if (strcmp(cmd, "altenter") == 0) {
				pushKey(SDL_SCANCODE_RETURN, true, KMOD_LALT);
				pushKey(SDL_SCANCODE_RETURN, false, KMOD_LALT);
			} else if (strcmp(cmd, "mouse") == 0) {
				SDL_Event ev;
				memset(&ev, 0, sizeof(ev));
				ev.type = SDL_MOUSEMOTION;
				ev.motion.xrel = atoi(arg1);
				ev.motion.yrel = atoi(arg2);
				SDL_PushEvent(&ev);
			} else if (strcmp(cmd, "wheel") == 0) {
				SDL_Event ev;
				memset(&ev, 0, sizeof(ev));
				ev.type = SDL_MOUSEWHEEL;
				ev.wheel.y = atoi(arg1);
				ev.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
				SDL_PushEvent(&ev);
			} else if (strcmp(cmd, "lmb") == 0 || strcmp(cmd, "rmb") == 0 || strcmp(cmd, "mmb") == 0) {
				const int button = (cmd[0] == 'l') ? SDL_BUTTON_LEFT : ((cmd[0] == 'm') ? SDL_BUTTON_MIDDLE : SDL_BUTTON_RIGHT);
				if (strcmp(arg1, "up") != 0) {
					pushButton(button, true);
				}
				if (strcmp(arg1, "click") == 0) {
					waitTicks = 2;
					pendingButtonUp = button;
					return true;
				}
				if (strcmp(arg1, "down") != 0) {
					pushButton(button, false);
				}
			} else if (strcmp(cmd, "shot") == 0) {
				++shotNum;
				fprintf(stdout, "autotest: screenshot %03d = %s\n", shotNum, arg1);
				stub->takeScreenshot();
			} else if (strcmp(cmd, "interframe") == 0) {
				char name[64] = "";
				interFrameDx = atoi(arg1);
				interFrameDy = 0;
				if (sscanf(line, "%*s %*s %d %63s", &interFrameDy, name) != 2) {
					sscanf(line, "%*s %*s %63s", name);
					interFrameDy = 0;
				}
				++shotNum;
				fprintf(stdout, "autotest: screenshot %03d = %s (render-only frame)\n", shotNum, name);
				interFramePending = true;
				return true;
			} else if (strcmp(cmd, "state") == 0) {
				fprintf(stdout, "autotest: interframes since last state %d\n", interFrames);
				interFrames = 0;
				const Uint32 flags = SDL_GetWindowFlags(window);
				for (int j = 0; j < SDL_NumJoysticks(); ++j) {
					SDL_Joystick *js = SDL_JoystickFromInstanceID(SDL_JoystickGetDeviceInstanceID(j));
					if (js) {
						fprintf(stdout, "autotest: joystick %d '%s' axes:", j, SDL_JoystickName(js));
						for (int a = 0; a < SDL_JoystickNumAxes(js); ++a) {
							fprintf(stdout, " %d", SDL_JoystickGetAxis(js, a));
						}
						fprintf(stdout, "\n");
					}
				}
				fprintf(stdout, "autotest: fullscreen %d ", (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0 ? 1 : 0);
				stub->dumpState(stdout);
			} else if (strcmp(cmd, "teleport") == 0) {
				int x = 0, z = 0, yaw = 0;
				if (sscanf(line, "%*s %d %d %d", &x, &z, &yaw) == 3) {
					stub->debugTeleport(x, z, yaw);
				}
			} else if (strcmp(cmd, "objects") == 0) {
				stub->dumpNearbyObjects(stdout);
			} else if (strcmp(cmd, "allobjects") == 0) {
				stub->dumpAllObjects(stdout);
			} else if (strcmp(cmd, "giveammo") == 0) {
				stub->debugGiveAmmo(arg1);
			} else if (strcmp(cmd, "scananims") == 0) {
				stub->debugScanAnims(stdout);
			} else if (strcmp(cmd, "camyaw") == 0) {
				stub->debugCameraYaw(atoi(arg1));
			} else if (strcmp(cmd, "camgrid") == 0) {
				stub->dumpCameraGrid(stdout);
			} else if (strcmp(cmd, "rollangle") == 0) {
				stub->debugRollAngle(atoi(arg1));
			} else if (strcmp(cmd, "quit") == 0) {
				return false;
			} else {
				fprintf(stdout, "autotest: unknown command '%s'\n", cmd);
			}
		}
		done = true;
		return false;
	}
	void flushPending() {
		if (waitTicks == 0) {
			if (pendingKeyUp != SDL_SCANCODE_UNKNOWN) {
				pushKey(pendingKeyUp, false);
				pendingKeyUp = SDL_SCANCODE_UNKNOWN;
			}
			if (pendingButtonUp != 0) {
				pushButton(pendingButtonUp, false);
				pendingButtonUp = 0;
			}
		}
	}
	SDL_Scancode pendingKeyUp = SDL_SCANCODE_UNKNOWN;
	int pendingButtonUp = 0;
};

static void toggleFullscreen(SDL_Window *window, GameStub *stub) {
	const bool fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
	SDL_SetWindowFullscreen(window, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
	SDL_GetWindowSize(window, &gWindowW, &gWindowH);
	_aspectRatio[0] = 0.;
	_aspectRatio[1] = 0.;
	_aspectRatio[2] = 1.;
	_aspectRatio[3] = 1.;
	setAspectRatio(gWindowW, gWindowH);
	stub->initGL(gWindowW, gWindowH, _aspectRatio);
}

int main(int argc, char *argv[]) {
	setupLogFile();
	printf("f2bgl version %s (%s %s)\n", FULL_VERSION, __DATE__, __TIME__);
	GameStub *stub = GameStub_create();
	if (!stub) {
		return -1;
	}
	AutoTest autoTest;
	// --max-fps=N: frames drawn per second at most (mouse look), 0 for no limit
	int maxFps = 60;
	for (int i = 1; i < argc; ++i) {
		static const char *kMaxFps = "--max-fps=";
		if (strncmp(argv[i], kMaxFps, strlen(kMaxFps)) == 0) {
			maxFps = atoi(argv[i] + strlen(kMaxFps));
			if (maxFps < 0) {
				maxFps = 0;
			}
			for (int j = i; j < argc - 1; ++j) {
				argv[j] = argv[j + 1];
			}
			--argc;
			break;
		}
	}
	for (int i = 1; i < argc; ++i) {
		static const char *kAutoTest = "--autotest=";
		if (strncmp(argv[i], kAutoTest, strlen(kAutoTest)) == 0) {
			autoTest.fp = fopen(argv[i] + strlen(kAutoTest), "r");
			if (!autoTest.fp) {
				fprintf(stderr, "Unable to open autotest script '%s'\n", argv[i] + strlen(kAutoTest));
				return -1;
			}
			// remove the option, the game options parser does not know it
			for (int j = i; j < argc - 1; ++j) {
				argv[j] = argv[j + 1];
			}
			--argc;
			break;
		}
	}
	const bool headless = autoTest.fp != 0;
	if (headless) {
		SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
		setvbuf(stdout, 0, _IONBF, 0);
	}
	int ret = stub->setArgs(argc, argv);
	if (ret != 0) {
		return ret;
	}
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_HAPTIC);
	SDL_ShowCursor(stub->hasCursor() ? SDL_ENABLE : SDL_DISABLE);
	bool widescreen = false;
	SDL_DisplayMode dm;
	if (SDL_GetDesktopDisplayMode(0, &dm) == 0 && 0) {
		widescreen = ((dm.w / (float)dm.h) >= (16 / 9.));
	}
	const int displayMode = stub->getDisplayMode();
	gAspectRatio = stub->getAspectRatio(widescreen);
	gWindowH = gWindowW / gAspectRatio;
	int flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
	if (headless) {
		flags |= SDL_WINDOW_HIDDEN | SDL_WINDOW_SKIP_TASKBAR;
	} else if (displayMode != kDisplayModeWindow) {
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	}
	SDL_Window *window = SDL_CreateWindow(g_caption, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, gWindowW, gWindowH, flags);
	if (!window) {
		return -1;
	}
	SDL_Surface *icon = SDL_LoadBMP(kIconBmp);
	if (icon) {
		SDL_SetWindowIcon(window, icon);
		SDL_FreeSurface(icon);
	}
	SDL_GetWindowSize(window, &gWindowW, &gWindowH);
	_aspectRatio[0] = 0.;
	_aspectRatio[1] = 0.;
	_aspectRatio[2] = 1.;
	_aspectRatio[3] = 1.;
	setAspectRatio(gWindowW, gWindowH);
	SDL_GLContext glcontext = SDL_GL_CreateContext(window);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetSwapInterval(1);
	ret = stub->init();
	if (ret != 0) {
		return ret;
	}
	const bool mouseLook = stub->hasMouseLook();
	setupKeyMap(mouseLook);
	setupAudio(stub);
	SDL_Joystick *joystick = 0;
	SDL_GameController *controller = 0;
	SDL_Haptic *haptic = 0;
	if (SDL_NumJoysticks() > 0) {
		SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");
		if (SDL_IsGameController(kJoystickDefaultIndex)) {
			controller = SDL_GameControllerOpen(kJoystickDefaultIndex);
			if (controller) {
				fprintf(stdout, "Using controller '%s'\n", SDL_GameControllerName(controller));
				haptic = SDL_HapticOpenFromJoystick(SDL_GameControllerGetJoystick(controller));
			}
		}
		if (!controller) {
			// no controller found, look for joystick
			joystick = SDL_JoystickOpen(kJoystickDefaultIndex);
			if (joystick) {
				fprintf(stdout, "Using joystick '%s'\n", SDL_JoystickName(joystick));
				haptic = SDL_HapticOpenFromJoystick(joystick);
			}
		}
		if (haptic) {
			if (!SDL_HapticRumbleSupported(haptic)) {
				// not supported, release the resource now
				SDL_HapticClose(haptic);
				haptic = 0;
			}
		}
	}
	stub->initGL(gWindowW, gWindowH, _aspectRatio);
	bool quitGame = false;
	bool paused = false;
	bool mouseCaptured = false;
	// game logic runs every kTickDuration ms; with mouse look the frames in between
	// are drawn too (render only) so that aiming follows the mouse at the display rate
	uint32_t nextGameTick = SDL_GetTicks();
	uint32_t lastFrameTicks = 0;
	uint32_t lastTickTicks = 0;
	// frames drawn per second, shown in the window title
	int fpsFrames = 0;
	uint32_t fpsTicks = SDL_GetTicks();
	static const int kMinFrameDuration = 4;
	// frame rate cap: a frame (game tick or render only) at most every 1/maxFps second,
	// measured with the performance counter (the ms ticks are too coarse for 60 fps)
	const uint64_t perfFreq = SDL_GetPerformanceFrequency();
	const uint64_t frameInterval = (maxFps > 0) ? perfFreq / maxFps : 0;
	uint64_t nextFrameCount = 0;
	bool helpClosedByEscape = false;
	uint32_t nextScriptTick = 0;
	while (1) {
		const uint32_t frameTicks = SDL_GetTicks();
		if (frameTicks - fpsTicks >= 1000) {
			char title[64];
			snprintf(title, sizeof(title), "%s - %d fps", g_caption, (int)(fpsFrames * 1000 / (frameTicks - fpsTicks)));
			SDL_SetWindowTitle(window, title);
			stub->setFps((int)(fpsFrames * 1000 / (frameTicks - fpsTicks)));
			fpsFrames = 0;
			fpsTicks = frameTicks;
		}
		// the controls help (F1) pauses the game with mouse look: the render only frames
		// keep drawing the scene (still) and the help over it
		const bool helpPause = mouseLook && stub->isHelpVisible() && stub->isMouseLookActive();
		if (helpPause) {
			nextGameTick = frameTicks + kTickDuration;
		}
		const bool tickDue = !paused && !helpPause && (int)(frameTicks - nextGameTick) >= 0;
		// the test script steps at the tick rate, the help pause included
		bool scriptDue = tickDue;
		if (headless && helpPause && (int)(frameTicks - nextScriptTick) >= 0) {
			scriptDue = true;
			nextScriptTick = frameTicks + kTickDuration;
		}
		if (headless && scriptDue && !autoTest.step(stub, window)) {
			quitGame = true;
		}
		// capture the mouse for aiming only during game play
		const bool wantCapture = mouseLook && !paused && stub->isMouseLookActive();
		if (wantCapture != mouseCaptured) {
			mouseCaptured = wantCapture;
			if (!headless) { // never grab the real mouse in a scripted run
				SDL_SetRelativeMouseMode(mouseCaptured ? SDL_TRUE : SDL_FALSE);
			}
			if (!mouseCaptured) {
				stub->queueMouseButton(0, 0);
			}
		}
		int w = gWindowW;
		int h = gWindowH;
		SDL_Event ev;
		while (SDL_PollEvent(&ev)) {
			switch (ev.type) {
			case SDL_QUIT:
				quitGame = true;
				break;
			case SDL_WINDOWEVENT:
				switch (ev.window.event) {
				case SDL_WINDOWEVENT_RESIZED:
					w = ev.window.data1;
					h = ev.window.data2;
					break;
				case SDL_WINDOWEVENT_FOCUS_GAINED:
				case SDL_WINDOWEVENT_FOCUS_LOST:
					paused = (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST);
					SDL_PauseAudio(paused);
					break;
				}
				break;
			case SDL_KEYUP:
				if (ev.key.keysym.scancode == SDL_SCANCODE_RETURN && (ev.key.keysym.mod & KMOD_ALT) != 0) {
					break; // Alt+Enter is handled on key down
				}
				if (ev.key.keysym.scancode == SDL_SCANCODE_ESCAPE && helpClosedByEscape) {
					helpClosedByEscape = false; // its key down closed the help
					break;
				}
				if (gKeyScancodeMap[ev.key.keysym.scancode] != 0) {
					stub->queueKeyInput(gKeyScancodeMap[ev.key.keysym.scancode], 0);
				} else {
					switch (ev.key.keysym.sym) {
					case SDLK_PAGEUP:
						if (gScale < 8) {
							++gScale;
							w = (int)(kDefaultW * gScale * .5);
							h = (int)(kDefaultH * gScale * .5);
						}
						break;
					case SDLK_PAGEDOWN:
						if (gScale > 1) {
							--gScale;
							w = (int)(kDefaultW * gScale * .5);
							h = (int)(kDefaultH * gScale * .5);
						}
						break;
					case SDLK_EXCLAIM:
						stub->queueKeyInput(kKeyCodeCheatLifeCounter, 1);
						break;
					case SDLK_s:
						stub->saveState(gSaveSlot);
						break;
					case SDLK_l:
						stub->loadState(gSaveSlot);
						break;
					case SDLK_t:
						stub->takeScreenshot();
						break;
					case SDLK_p:
					case SDLK_PLUS:
					case SDLK_KP_PLUS:
						if (gSaveSlot < 99) {
							++gSaveSlot;
						}
						break;
					case SDLK_m:
					case SDLK_MINUS:
					case SDLK_KP_MINUS:
						if (gSaveSlot > 1) {
							--gSaveSlot;
						}
						break;
					case SDLK_F5:
						stub->saveState(gSaveSlot);
						break;
					case SDLK_F9:
						stub->loadState(gSaveSlot);
						break;
					case SDLK_q:
						// too close to WASD to quit on a single key press
						if (!mouseLook) {
							quitGame = true;
						}
						break;
					case SDLK_F1:
						stub->queueKeyInput(kKeyCodeHelp, 1);
						break;
					case SDLK_F3:
						stub->queueKeyInput(kKeyCodeToggleFog, 1);
						break;
					case SDLK_F2:
						stub->queueKeyInput(kKeyCodeToggleGouraudShading, 1);
						break;
					}
				}
				break;
			case SDL_KEYDOWN:
				if (ev.key.keysym.scancode == SDL_SCANCODE_RETURN && (ev.key.keysym.mod & KMOD_ALT) != 0) {
					if (!ev.key.repeat) {
						toggleFullscreen(window, stub);
						w = gWindowW;
						h = gWindowH;
					}
					break;
				}
				if (ev.key.keysym.scancode == SDL_SCANCODE_ESCAPE && stub->isHelpVisible()) {
					stub->hideHelp(); // Escape closes the help, not the game menu
					helpClosedByEscape = true;
					break;
				}
				if (gKeyScancodeMap[ev.key.keysym.scancode] != 0) {
					stub->queueKeyInput(gKeyScancodeMap[ev.key.keysym.scancode], 1);
					if (!ev.key.repeat) {
						stub->queueKeyTap(gKeyScancodeMap[ev.key.keysym.scancode]); // double taps roll
					}
				}
				break;
			case SDL_JOYHATMOTION:
				if (joystick) {
					stub->queueKeyInput(kKeyCodeUp,    (ev.jhat.value & SDL_HAT_UP)    != 0);
					stub->queueKeyInput(kKeyCodeDown,  (ev.jhat.value & SDL_HAT_DOWN)  != 0);
					stub->queueKeyInput(kKeyCodeLeft,  (ev.jhat.value & SDL_HAT_LEFT)  != 0);
					stub->queueKeyInput(kKeyCodeRight, (ev.jhat.value & SDL_HAT_RIGHT) != 0);
				}
				break;
			case SDL_JOYAXISMOTION:
				if (joystick) {
					switch (ev.jaxis.axis) {
					case 0:
						stub->queueKeyInput(kKeyCodeLeft,  (ev.jaxis.value < -kJoystickCommitValue));
						stub->queueKeyInput(kKeyCodeRight, (ev.jaxis.value >  kJoystickCommitValue));
						break;
					case 1:
						stub->queueKeyInput(kKeyCodeUp,   (ev.jaxis.value < -kJoystickCommitValue));
						stub->queueKeyInput(kKeyCodeDown, (ev.jaxis.value >  kJoystickCommitValue));
						break;
					}
				}
				break;
			case SDL_JOYBUTTONDOWN:
			case SDL_JOYBUTTONUP:
				if (joystick) {
					if (ev.jbutton.button >= 0 && ev.jbutton.button < kJoystickMapSize) {
						if (gJoystickMap[ev.jbutton.button] != 0) {
							stub->queueKeyInput(gJoystickMap[ev.jbutton.button], ev.jbutton.state == SDL_PRESSED);
						}
					}
				}
				break;
			case SDL_CONTROLLERAXISMOTION:
				if (controller) {
					switch (ev.caxis.axis) {
					case SDL_CONTROLLER_AXIS_LEFTX:
					case SDL_CONTROLLER_AXIS_RIGHTX:
						stub->queueKeyInput(kKeyCodeLeft,  (ev.caxis.value < -kJoystickCommitValue));
						stub->queueKeyInput(kKeyCodeRight, (ev.caxis.value >  kJoystickCommitValue));
						break;
					case SDL_CONTROLLER_AXIS_LEFTY:
					case SDL_CONTROLLER_AXIS_RIGHTY:
						stub->queueKeyInput(kKeyCodeUp,   (ev.caxis.value < -kJoystickCommitValue));
						stub->queueKeyInput(kKeyCodeDown, (ev.caxis.value >  kJoystickCommitValue));
						break;
					}
				}
				break;
			case SDL_CONTROLLERBUTTONDOWN:
			case SDL_CONTROLLERBUTTONUP:
				if (controller) {
					if (gGamepadMap[ev.cbutton.button] != 0) {
						stub->queueKeyInput(gGamepadMap[ev.cbutton.button], ev.cbutton.state == SDL_PRESSED);
					}
				}
				break;
			case SDL_MOUSEMOTION:
				if (mouseCaptured) {
					if (!stub->isHelpVisible()) {
						stub->queueMouseLook(ev.motion.xrel, ev.motion.yrel);
					}
					break;
				}
				if (ev.motion.state & SDL_BUTTON_LMASK) {
					stub->queueTouchInput(0, transformPointerX(ev.motion.x), transformPointerY(ev.motion.y), 1);
				}
				if (ev.motion.state & SDL_BUTTON_RMASK) {
					stub->queueTouchInput(1, transformPointerX(ev.motion.x), transformPointerY(ev.motion.y), 1);
				}
				break;
			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP:
				if (mouseCaptured) {
					if (stub->isHelpVisible() && ev.button.state == SDL_PRESSED) {
						break; // no shot when the help closes
					}
					switch (ev.button.button) {
					case SDL_BUTTON_LEFT:
						stub->queueMouseButton(0, ev.button.state == SDL_PRESSED);
						break;
					case SDL_BUTTON_RIGHT:
						stub->queueMouseButton(1, ev.button.state == SDL_PRESSED);
						break;
					case SDL_BUTTON_MIDDLE:
						stub->queueMouseButton(2, ev.button.state == SDL_PRESSED);
						break;
					}
					break;
				}
				switch (ev.button.button) {
				case SDL_BUTTON_LEFT:
					stub->queueTouchInput(0, transformPointerX(ev.button.x), transformPointerY(ev.button.y), ev.button.state == SDL_PRESSED);
					break;
				case SDL_BUTTON_RIGHT:
					stub->queueTouchInput(1, transformPointerX(ev.button.x), transformPointerY(ev.button.y), ev.button.state == SDL_PRESSED);
					break;
				}
				break;
			case SDL_MOUSEWHEEL:
				if (mouseCaptured) {
					// wheel up: camera closer, down: further
					stub->queueMouseWheel(ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -ev.wheel.y : ev.wheel.y);
				}
				break;
			default:
				break;
			}
		}
		if (quitGame) {
			break;
		}
		if (w != gWindowW || h != gWindowH) {
			gWindowW = w;
			gWindowH = h;
			SDL_SetWindowSize(window, gWindowW, gWindowH);
			stub->initGL(gWindowW, gWindowH, _aspectRatio);
		}
		if (paused) {
			SDL_Delay(kTickDuration);
			nextGameTick = SDL_GetTicks();
		} else if (tickDue) {
			const unsigned int ticks = SDL_GetTicks();
			lastTickTicks = ticks;
			stub->doTick(ticks);
			stub->drawGL();
			SDL_GL_SwapWindow(window);
			++fpsFrames;
			lastFrameTicks = SDL_GetTicks();
			if (frameInterval != 0) {
				nextFrameCount = SDL_GetPerformanceCounter() + frameInterval;
			}
			if (stub->shouldVibrate()) {
				if (haptic) {
					SDL_HapticRumbleInit(haptic);
					SDL_HapticRumblePlay(haptic, 1., 500);
				}
			}
			nextGameTick += kTickDuration;
			if (headless && autoTest.interFramePending) {
				autoTest.interFramePending = false;
				SDL_Event mev;
				memset(&mev, 0, sizeof(mev));
				mev.type = SDL_MOUSEMOTION;
				mev.motion.xrel = autoTest.interFrameDx;
				mev.motion.yrel = autoTest.interFrameDy;
				SDL_PushEvent(&mev);
				stub->takeScreenshot(); // captured by the next drawGL
			}
			if ((int)(lastFrameTicks - nextGameTick) > kTickDuration) {
				nextGameTick = lastFrameTicks + kTickDuration; // too far behind, do not catch up
			}
		} else if (mouseLook && (int)(frameTicks - lastFrameTicks) >= kMinFrameDuration &&
			(frameInterval == 0 || SDL_GetPerformanceCounter() >= nextFrameCount) &&
			stub->drawInterFrame(SDL_GetTicks() - lastTickTicks)) {
			stub->drawGL();
			SDL_GL_SwapWindow(window); // paced by vsync
			++fpsFrames;
			lastFrameTicks = SDL_GetTicks();
			++autoTest.interFrames;
			if (frameInterval != 0) {
				// keep the frames evenly spaced, without catching up after a stall
				const uint64_t now = SDL_GetPerformanceCounter();
				nextFrameCount += frameInterval;
				if (nextFrameCount < now) {
					nextFrameCount = now + frameInterval / 2;
				}
			}
		} else {
			int wait = (int)(nextGameTick - SDL_GetTicks());
			if (frameInterval != 0) {
				const uint64_t now = SDL_GetPerformanceCounter();
				const int frameWait = (nextFrameCount > now) ? (int)((nextFrameCount - now) * 1000 / perfFreq) : 0;
				if (frameWait < wait) {
					wait = frameWait;
				}
			}
			SDL_Delay(wait < 1 ? 1 : (wait > 2 ? 2 : wait));
		}
	}
	SDL_PauseAudio(1);
	stub->quit();
	SDL_GL_DeleteContext(glcontext);
	SDL_DestroyWindow(window);
	if (controller) {
		SDL_GameControllerClose(controller);
	}
	if (joystick) {
		SDL_JoystickClose(joystick);
	}
	if (haptic) {
		SDL_HapticClose(haptic);
	}
	SDL_Quit();
	return 0;
}

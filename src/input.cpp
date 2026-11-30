/*
 * Fade To Black engine rewrite
 * Copyright (C) 2006-2012 Gregory Montoir (cyx@users.sourceforge.net)
 */

#include "game.h"
#include "trigo.h"
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Game::updateInput() {
	int currentInput = getCurrentInput();
	const uint8_t inputKey0 = _inputsTable[currentInput].inputKey0;
	const uint8_t inputKey1 = _inputsTable[currentInput].inputKey1;

	if (inp.dirMask & kInputDirRight) {
		_inputDirKeyPressed[inputKey0] |= 1;
	} else {
		_inputDirKeyPressed[inputKey0] &= ~1;
		if (inp.dirMaskPrev & kInputDirRight) {
			_inputDirKeyReleased[inputKey0] |= 1;
		}
	}
	if (inp.dirMask & kInputDirLeft) {
		_inputDirKeyPressed[inputKey0] |= 2;
	} else {
		_inputDirKeyPressed[inputKey0] &= ~2;
		if (inp.dirMaskPrev & kInputDirLeft) {
			_inputDirKeyReleased[inputKey0] |= 2;
		}
	}
	if (inp.dirMask & kInputDirDown) {
		_inputDirKeyPressed[inputKey0] |= 4;
	} else {
		_inputDirKeyPressed[inputKey0] &= ~4;
		if (inp.dirMaskPrev & kInputDirDown) {
			_inputDirKeyReleased[inputKey0] |= 4;
		}
	}
	if (inp.dirMask & kInputDirUp) {
		_inputDirKeyPressed[inputKey0] |= 8;
	} else {
		_inputDirKeyPressed[inputKey0] &= ~8;
		if (inp.dirMaskPrev & kInputDirUp) {
			_inputDirKeyReleased[inputKey0] |= 8;
		}
	}
	if (inp.altKey) {
		_inputButtonKey[inputKey0] |= 1;
	} else {
		_inputButtonKey[inputKey0] &= ~1;
	}
	if (inp.shiftKey) {
		_inputButtonKey[inputKey0] |= 2;
	} else {
		_inputButtonKey[inputKey0] &= ~2;
	}
	if (inp.enterKey) {
		_inputButtonKey[inputKey0] |= 4;
	} else {
		_inputButtonKey[inputKey0] &= ~4;
	}
	if (inp.ctrlKey) {
		_inputButtonKey[inputKey0] |= 8;
	} else {
		_inputButtonKey[inputKey0] &= ~8;
	}
	inp.dirMaskPrev = inp.dirMask;

	_inputKeyAction = inp.spaceKey;
	inp.spaceKey = false;
	_inputKeyUse = inp.useKey;
	inp.useKey = false;
	_inputKeyJump = inp.jumpKey;
	inp.jumpKey = false;

	if (inp.lookAtDir & kInputDirRight) {
		if (_level != 12) {
			_inputDirKeyPressed[inputKey1] |= 1;
		}
	} else {
		_inputDirKeyPressed[inputKey1] &= ~1;
		// _inputDirKeyReleased[inputKey1]
	}
	if (inp.lookAtDir & kInputDirLeft) {
		if (_level != 12) {
			_inputDirKeyPressed[inputKey1] |= 2;
		}
	}
	if (inp.lookAtDir & kInputDirDown) {
		if (_level != 12) {
			_inputDirKeyPressed[inputKey1] |= 4;
		}
	} else {
		_inputDirKeyPressed[inputKey1] &= ~4;
		// _inputDirKeyReleased[inputKey1]
	}
	if (inp.lookAtDir & kInputDirUp) {
		if (_level != 12) {
			_inputDirKeyPressed[inputKey1] |= 8;
		}
	} else {
		_inputDirKeyPressed[inputKey1] &= ~8;
		// _inputDirKeyReleased[inputKey1]
	}

	_inputButtonKey[0] |= _inputButtonMouse;
	_inputDirKeyPressed[0] |= _inputDirMouse;

	for (int i = 0; i < _inputsCount; ++i) {
		_inputsTable[i].sysmaskPrev = _inputsTable[i].sysmask;
		if (currentInput == i) {
			_inputsTable[i].sysmask = _inputButtonKey[0] | (_inputDirKeyPressed[0] << 4) | (_inputButtonKey[1] << 8) | (_inputDirKeyPressed[1] << 12);
			updateInputKeyMask(i);
		} else {
			_inputsTable[i].sysmask = 0;
			_inputsTable[i].keymask = 0;
			_inputsTable[i].keymaskToggle = 0;
		}
	}
	readInputEvents();
}

void Game::updateMouseInput() {
	_inputButtonMouse = 0;
	_inputDirMouse = 0;
	inp.footStepKey = false;
	inp.backStepKey = false;
	for (int i = 0; i < kPlayerInputPointersCount; ++i) {
		if (!inp.pointers[i][0].down) {
			continue;
		}
		for (int j = 0; j < _iconsCount; ++j) {
			if (_iconsTable[j].isCursorOver(inp.pointers[i][0].x, inp.pointers[i][0].y)) {
				switch (_iconsTable[j].action) {
				case kIconActionRun:
					_inputDirMouse |= 8;
					break;
				case kIconActionJump:
					inp.jumpKey = true;
					break;
				case kIconActionDuck:
					_inputDirMouse |= 4;
					break;
				case kIconActionLoad:
					_inputButtonMouse |= 4;
					break;
				case kIconActionGun:
					_inputButtonMouse |= 1;
					break;
				case kIconActionHand:
					_inputButtonMouse |= 8;
					break;
				case kIconActionHandUse:
					inp.spaceKey = true;
					break;
				case kIconActionDirTurn180:
					// shift+down
					_inputButtonMouse |= 2;
					_inputDirMouse |= 4;
					break;
				case kIconActionDirUp:
					// shift+up
					_inputButtonMouse |= 2;
					_inputDirMouse |= 8;
					break;
				case kIconActionDirDown:
					_inputDirMouse |= 4;
					break;
				case kIconActionDirLeft:
					_inputDirMouse |= 2;
					break;
				case kIconActionDirRight:
					_inputDirMouse |= 1;
					break;
				case kIconActionInventory:
					inp.inventoryKey = true;
					break;
				case kIconActionOptions:
					inp.escapeKey = true;
					break;
				}
			}
		}
	}
}

void Game::updateGameInput() {
	for (int i = 0; i < _inputsCount; ++i) {
		_inputDirKeyReleased[_inputsTable[i].inputKey0] = 0;
		_inputDirKeyReleased[_inputsTable[i].inputKey1] = 0;
	}
	if (_res._demoInputDataSize != 0 && _demoInput < _res._demoInputDataSize) {
		while (_ticks == _res._demoInputData[_demoInput].ticks) {
			const ResDemoInput *input = &_res._demoInputData[_demoInput];
			switch (input->key) {
			case 0:
				break;
			case 5:
				inp.shiftKey = input->pressed;
				break;
			case 7: // escape
				break;
			case 22:
				inp.numKeys[4] = true;
				break;
			case 23:
				inp.numKeys[5] = true;
				break;
			case 33:
				inp.useKey = true;
				break;
			case 34:
				inp.jumpKey = true;
				break;
			case 51:
				inp.enterKey = input->pressed;
				break;
			case 62: // del
				break;
			case 64:
				if (input->pressed) {
					inp.lookAtDir |= kInputDirDown;
				} else {
					inp.lookAtDir &= ~kInputDirDown;
				}
				break;
			case 70:
			case 75:
				if (input->pressed) {
					inp.lookAtDir |= kInputDirRight;
				} else {
					inp.lookAtDir &= ~kInputDirRight;
				}
				break;
			case 73:
				if (input->pressed) {
					inp.dirMask |= kInputDirLeft;
				} else {
					inp.dirMask &= ~kInputDirLeft;
				}
				break;
			case 74:
				if (input->pressed) {
					inp.dirMask |= kInputDirDown;
				} else {
					inp.dirMask &= ~kInputDirDown;
				}
				break;
			case 80:
				if (input->pressed) {
					inp.dirMask |= kInputDirRight;
				} else {
					inp.dirMask &= ~kInputDirRight;
				}
				break;
			case 81:
				if (input->pressed) {
					inp.dirMask |= kInputDirUp;
				} else {
					inp.dirMask &= ~kInputDirUp;
				}
				break;
			case 83:
				inp.spaceKey = input->pressed;
				break;
			case 144:
				inp.altKey = input->pressed;
				break;
			case 145:
				inp.ctrlKey = input->pressed;
				break;
			case 154:
				inp.farNear = true;
				break;
			case 163:
				inp.footStepKey = input->pressed;
				break;
			case 164:
				inp.backStepKey = input->pressed;
				break;
			default:
				warning("Game::updateGameInput() unhandled demo input key %d", input->key);
				break;
			}
			++_demoInput;
			if (_demoInput >= _res._demoInputDataSize) {
				break;
			}
		}
	}
	if (_params.mouseMode || _params.touchMode) {
		updateMouseInput();
	}
	const uint8_t dirMask = inp.dirMask;
	const bool altKey = inp.altKey;
	bool ctrlKey = inp.ctrlKey;
	bool shiftKeyMouseLook = inp.shiftKey;
	const bool backStepKey = inp.backStepKey;
	const bool footStepKey = inp.footStepKey;
	if (isMouseLookActive()) {
		updateMouseLookInput();
	}
	if ((_params.cheats & kCheatActivateButtonToShoot) != 0) {
		if (isConradInShootingPos()) {
			if (inp.spaceKey) {
				inp.ctrlKey = true;
				inp.spaceKey = false;
			}
		}
	}
	if ((_params.cheats & kCheatShootButtonToStep) != 0) {
		if (!isConradInShootingPos()) {
			if (inp.ctrlKey && (inp.dirMask & (kInputDirLeft | kInputDirRight)) == 0) {
				inp.footStepKey = (inp.dirMask & kInputDirUp) != 0;
				inp.dirMask &= ~kInputDirUp;
				inp.backStepKey = (inp.dirMask & kInputDirDown) != 0;
				inp.dirMask &= ~kInputDirDown;
				inp.ctrlKey = false;
			}
		}
	}
	bool enterKey = inp.enterKey;
	if ((_params.cheats & kCheatAutoReloadGun) != 0) {
		if (_objectsPtrTable[kObjPtrGun]->customData[0] == 0) {
			if (inp.ctrlKey) {
				inp.enterKey = true;
				inp.ctrlKey = false;
			}
		}
	}
	bool shiftKey = inp.shiftKey;
	if ((_params.cheats & kCheatStepWithUpDownInShooting) != 0) {
		if (isConradInShootingPos()) {
			if (inp.shiftKey && (inp.dirMask & (kInputDirLeft | kInputDirRight)) == 0) {
				inp.footStepKey = (inp.dirMask & kInputDirUp) != 0;
				inp.dirMask &= ~kInputDirUp;
				inp.backStepKey = (inp.dirMask & kInputDirDown) != 0;
				inp.dirMask &= ~kInputDirDown;
				inp.shiftKey = false;
			}
		}
	}
	updateInput();
	inp.ctrlKey = ctrlKey;
	inp.enterKey = enterKey;
	inp.shiftKey = shiftKey;
	if (isMouseLookActive()) {
		// undo the per-tick translations made by updateMouseLookInput
		inp.dirMask = dirMask;
		inp.altKey = altKey;
		inp.shiftKey = shiftKeyMouseLook;
		inp.backStepKey = backStepKey;
		inp.footStepKey = footStepKey;
	}
}

// Hostile object types (GameObject::specialData[1][21]) - see playDeathCutscene()
static bool isHostileObjectType(int type) {
	switch (type) {
	case 8:
	case 16:
	case 0x100:
	case 0x800:
	case 0x8000:
	case 0x10000:
	case 0x20000:
	case 0x40000:
	case 0x80000:
	case 0x100000:
	case 0x200000:
	case 0x800000:
	case 0x1000000:
	case 0x2000000:
		return true;
	}
	return false;
}

// Interactables for the mouse look scheme: the objects the action key would reach right
// now. The action key sends message 50 to the objects overlapping the player (see
// sendMessage), an object takes it if the message list of its current script state
// has it: door controls, locks, cupboards, switches, terminals, teleporters... (and it
// changes with the state, a used switch may not take it any more).
static const int kMessageAction = 50;

bool Game::isInteractableObject(const GameObject *o, const GameObject *o_ply) {
	if (o == o_ply || o->scriptKey == 0 || !o->scriptStateData) {
		return false;
	}
	const int type = o->specialData[1][21];
	if (type == 2 || isHostileObjectType(type)) {
		return false;
	}
	// controllers of hostile objects (morph guns...)
	if (o->o_parent && isHostileObjectType(o->o_parent->specialData[1][21])) {
		return false;
	}
	if ((o->specialData[1][8] & o_ply->specialData[1][8]) == 0) {
		return false; // sendMessage skips it
	}
	const int count = o->scriptStateData[3];
	const int num = o->scriptStateData[2];
	if (count == 0) {
		// takes every message: action triggers ('contact' objects, chests...), except the
		// ones on door cells: those doors open as the player walks in, no prompt
		if ((o->flags[1] & 0xe0) != 0xe0) {
			return false;
		}
		const int ox = o->xPosParent + o->xPos, oz = o->zPosParent + o->zPos;
		for (int x = (ox + o->xFrm1) >> 19; x <= (ox + o->xFrm2) >> 19; ++x) {
			for (int z = (oz + o->zFrm1) >> 19; z <= (oz + o->zFrm2) >> 19; ++z) {
				if (x >= 0 && x < kMapSizeX && z >= 0 && z < kMapSizeZ && _sceneCellMap[x][z].isDoor) {
					return false;
				}
			}
		}
		return true;
	}
	if (num >= _res._msgOffsetsTableCount) {
		return false;
	}
	const uint8_t *msgList = _res.getMsgData(num);
	for (int i = 0; i < count; ++i) {
		if (msgList[i] == kMessageAction) {
			return true;
		}
	}
	return false;
}

// true if no solid wall cell lies between the two points
bool Game::hasLineOfSight(int x0, int z0, int x1, int z1) const {
	const int dx = (x1 - x0) >> kPosShift;
	const int dz = (z1 - z0) >> kPosShift;
	const int steps = (ABS(dx) > ABS(dz) ? ABS(dx) : ABS(dz)) / 2 + 1;
	const int xTarget = x1 >> (4 + kPosShift);
	const int zTarget = z1 >> (4 + kPosShift);
	for (int i = 1; i < steps; ++i) {
		const int x = (x0 + (int)((int64_t)(x1 - x0) * i / steps)) >> (4 + kPosShift);
		const int z = (z0 + (int)((int64_t)(z1 - z0) * i / steps)) >> (4 + kPosShift);
		if (x < 0 || x >= kMapSizeX || z < 0 || z >= kMapSizeZ) {
			return false;
		}
		if (x == xTarget && z == zTarget) {
			return true;
		}
		if (_sceneCellMap[x][z].type == 1) {
			return false;
		}
	}
	return true;
}

int Game::collectInteractables(Interactable *list, int max) {
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply) {
		return 0;
	}
	static const int kRadius = 3; // cells
	const int x0 = o_ply->xPosParent + o_ply->xPos;
	const int z0 = o_ply->zPosParent + o_ply->zPos;
	const int cx = x0 >> (4 + kPosShift);
	const int cz = z0 >> (4 + kPosShift);
	int count = 0;
	for (int x = cx - kRadius; x <= cx + kRadius; ++x) {
		for (int z = cz - kRadius; z <= cz + kRadius; ++z) {
			if (x < 0 || x >= kMapSizeX || z < 0 || z >= kMapSizeZ) {
				continue;
			}
			CellMap *cell = &_sceneCellMap[x][z];
			for (CollisionSlot *slot = cell->colSlot; slot; slot = slot->next) {
				GameObject *o = slot->o;
				if (!o || !isInteractableObject(o, o_ply)) {
					continue;
				}
				bool dup = false;
				for (int i = 0; i < count && !dup; ++i) {
					dup = (list[i].o == o);
				}
				if (!dup && count < max) {
					Interactable *it = &list[count];
					it->o = o;
					it->x = o->xPosParent + o->xPos + (o->xFrm1 + o->xFrm2) / 2;
					it->z = o->zPosParent + o->zPos + (o->zFrm1 + o->zFrm2) / 2;
					++count;
				}
			}
		}
	}
	// distance, angle to the aim direction and visibility
	int n = 0;
	for (int i = 0; i < count; ++i) {
		Interactable it = list[i];
		const int dx = (it.x - x0) >> kPosShift;
		const int dz = (it.z - z0) >> kPosShift;
		it.dist = fixedSqrt(dx * dx + dz * dz);
		int a = (getAngleFromPos(it.x - x0, it.z - z0) - getAimYaw(o_ply)) & 1023;
		if (a >= 512) {
			a -= 1024;
		}
		it.angle = a;
		if (it.dist <= kRadius * 16 && hasLineOfSight(x0, z0, it.x, it.z)) {
			list[n++] = it;
		}
	}
	return n;
}

// the interactable the crosshair points at, within reach: E activates it
bool Game::isAimingAtInteractiveObject(GameObject **found) {
	if (found) {
		*found = 0;
	}
	Interactable list[kInteractablesMax];
	const int count = collectInteractables(list, kInteractablesMax);
	const int best = getTargetedInteractable(list, count);
	if (best >= 0 && found) {
		*found = list[best].o;
	}
	return best >= 0;
}

int Game::getTargetedInteractable(const Interactable *list, int count) const {
	static const int kReach = kInteractReach;
	static const int kMaxAngle = 90; // ~32 degrees either side of the crosshair
	int best = -1;
	for (int i = 0; i < count; ++i) {
		if (list[i].dist <= kReach && ABS(list[i].angle) <= kMaxAngle) {
			if (best < 0 || ABS(list[i].angle) < ABS(list[best].angle)) {
				best = i;
			}
		}
	}
	return best;
}

// E key prompt on each interactable near the player, the one E uses is highlighted.
// The screen positions are taken here (game projection of the view just drawn), the
// prompts are drawn with the HUD (drawInteractPrompts).
void Game::drawInteractableMarkers() {
	_promptsCount = 0;
	if (!isMouseLookActive() || isConradInShootingPos()) {
		return;
	}
	Interactable list[kInteractablesMax];
	const int count = collectInteractables(list, kInteractablesMax);
	const int best = getTargetedInteractable(list, count);
	_render->setupProjection(kProjGame);
	static const float kPos = 1.f / (1 << kPosShift);
	for (int i = 0; i < count && _promptsCount < kInteractablesMax; ++i) {
		if (list[i].dist > kInteractReach) {
			continue; // only the ones near the player
		}
		float u, v;
		if (_render->projectToOverlay(list[i].x * kPos, kGroundY - 30, list[i].z * kPos, &u, &v)) {
			_prompts[_promptsCount].u = u;
			_prompts[_promptsCount].v = v;
			_prompts[_promptsCount].highlight = (i == best);
			++_promptsCount;
		}
	}
}

void Game::drawInteractPrompts() {
	if (!isMouseLookActive()) {
		return;
	}
	for (int i = 0; i < _promptsCount; ++i) {
		_render->drawKeyPrompt(_prompts[i].u, _prompts[i].v, _prompts[i].highlight);
	}
}

// Minimap (mouse look): the cells seen from near the player are remembered for the
// level, the map shows their walls in green, turned with the aim (forward is up).
void Game::updateMapSeen() {
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply) {
		return;
	}
	static const int kRadius = 7; // cells
	const int x0 = o_ply->xPosParent + o_ply->xPos;
	const int z0 = o_ply->zPosParent + o_ply->zPos;
	const int cx = x0 >> (4 + kPosShift);
	const int cz = z0 >> (4 + kPosShift);
	for (int x = cx - kRadius; x <= cx + kRadius; ++x) {
		for (int z = cz - kRadius; z <= cz + kRadius; ++z) {
			if (x < 0 || x >= kMapSizeX || z < 0 || z >= kMapSizeZ || _mapSeen[x][z]) {
				continue;
			}
			if ((x - cx) * (x - cx) + (z - cz) * (z - cz) > kRadius * kRadius) {
				continue;
			}
			const int xc = ((x << 4) + 8) << kPosShift;
			const int zc = ((z << 4) + 8) << kPosShift;
			if (hasLineOfSight(x0, z0, xc, zc)) {
				_mapSeen[x][z] = true;
			}
		}
	}
}

// Liang-Barsky clip of a segment to a rectangle
static bool clipSegment(float &x0, float &y0, float &x1, float &y1, float xmin, float ymin, float xmax, float ymax) {
	float t0 = 0, t1 = 1;
	const float dx = x1 - x0, dy = y1 - y0;
	const float p[4] = { -dx, dx, -dy, dy };
	const float q[4] = { x0 - xmin, xmax - x0, y0 - ymin, ymax - y0 };
	for (int i = 0; i < 4; ++i) {
		if (p[i] == 0) {
			if (q[i] < 0) {
				return false;
			}
		} else {
			const float t = q[i] / p[i];
			if (p[i] < 0) {
				if (t > t1) return false;
				if (t > t0) t0 = t;
			} else {
				if (t < t0) return false;
				if (t < t1) t1 = t;
			}
		}
	}
	const float nx0 = x0 + t0 * dx, ny0 = y0 + t0 * dy;
	x1 = x0 + t1 * dx;
	y1 = y0 + t1 * dy;
	x0 = nx0;
	y0 = ny0;
	return true;
}

struct MinimapEdge {
	float ax, az, bx, bz;
	bool door;
};

static void addEdge(MinimapEdge *edges, int &count, float ax, float az, float bx, float bz, bool door = false) {
	MinimapEdge *e = &edges[count++];
	e->ax = ax; e->az = az; e->bx = bx; e->bz = bz;
	e->door = door;
}

// Ammo wheel (mouse look): hold Tab, point at an ammo type with the mouse, release Tab.
// The ammo types are the children of the first inventory category, the current one
// first (kObjPtrGun); the game's own ammo key (4, see readInputEvents) moves the
// current one to the end of the list.
int Game::getAmmoList(GameObject **list, int max) {
	int count = 0;
	if (!_objectsPtrTable[kObjPtrInventaire] || !_objectsPtrTable[kObjPtrInventaire]->o_child) {
		return 0;
	}
	for (GameObject *o = _objectsPtrTable[kObjPtrInventaire]->o_child->o_child; o && count < max; o = o->o_next) {
		list[count++] = o;
	}
	return count;
}

// the ammo types in a fixed order for the wheel (the game turns its list on each
// change, the wheel keeps each type at the same place)
static int getAmmoWheelSlots(Game *g, GameObject **list, int max) {
	const int count = g->getAmmoList(list, max);
	for (int i = 1; i < count; ++i) {
		for (int j = i; j > 0 && list[j]->objKey < list[j - 1]->objKey; --j) {
			GameObject *tmp = list[j];
			list[j] = list[j - 1];
			list[j - 1] = tmp;
		}
	}
	return count;
}

// the slice the pointer is in, slice 0 at the top then clockwise
int Game::getAmmoWheelHovered(int count) const {
	static const int kDeadZone = 24; // mouse units
	if (count <= 0 || _ammoWheelX * _ammoWheelX + _ammoWheelY * _ammoWheelY < kDeadZone * kDeadZone) {
		return -1;
	}
	float a = atan2f((float)_ammoWheelX, (float)-_ammoWheelY); // 0 up, clockwise
	if (a < 0) {
		a += 2 * M_PI;
	}
	const float slice = 2 * M_PI / count;
	return ((int)((a + slice / 2) / slice)) % count;
}

void Game::openAmmoWheel(bool open) {
	if (open == _ammoWheelOpen) {
		return;
	}
	if (open) {
		_ammoWheelOpen = true;
		_ammoWheelX = _ammoWheelY = 0;
		return;
	}
	_ammoWheelOpen = false;
	GameObject *list[kAmmoWheelMax];
	const int count = getAmmoWheelSlots(this, list, kAmmoWheelMax);
	const int hovered = getAmmoWheelHovered(count);
	if (hovered >= 0 && list[hovered] != _objectsPtrTable[kObjPtrGun]) {
		_ammoWheelPick = list[hovered]; // selected on the next tick (selectAmmo)
	}
}

// make o the current ammo: turn the list as the game's ammo key does
void Game::selectAmmo(GameObject *o) {
	GameObject *list[kAmmoWheelMax];
	const int count = getAmmoList(list, kAmmoWheelMax);
	bool found = false;
	for (int i = 0; i < count && !found; ++i) {
		found = (list[i] == o);
	}
	if (!found) {
		return;
	}
	for (int i = 0; i < count && _objectsPtrTable[kObjPtrGun] && _objectsPtrTable[kObjPtrGun] != o; ++i) {
		GameObject *gun = _objectsPtrTable[kObjPtrGun];
		if (!gun->o_next) {
			break;
		}
		GameObject *tmpObj = gun;
		while (tmpObj->o_next) {
			tmpObj = tmpObj->o_next;
		}
		tmpObj->o_next = gun;
		_objectsPtrTable[kObjPtrInventaire]->o_child->o_child = gun->o_next;
		gun->o_next = 0;
		_objectsPtrTable[kObjPtrTargetCommand]->specialData[1][16] = 1;
		_objectsPtrTable[kObjPtrGun] = _objectsPtrTable[kObjPtrInventaire]->o_child->o_child;
		if (_objectsPtrTable[kObjPtrGun]) {
			_varsTable[15] = _objectsPtrTable[kObjPtrGun]->objKey;
			if (getMessage(_objectsPtrTable[kObjPtrGun]->objKey, 0, &_tmpMsg) && _tmpMsg.data) {
				_objectsPtrTable[kObjPtrGun]->text = (const char *)_tmpMsg.data;
			}
		}
	}
}

void Game::drawAmmoWheel() {
	if (!_ammoWheelOpen || !isMouseLookActive()) {
		return;
	}
	GameObject *list[kAmmoWheelMax];
	const int count = getAmmoWheelSlots(this, list, kAmmoWheelMax);
	if (count == 0) {
		return;
	}
	const int hovered = getAmmoWheelHovered(count);
	const float ratio = _render->getOverlayUnitRatio(); // round on screen
	const float cx = kScreenWidth / 2, cy = kScreenHeight / 2;
	static const float kRadius = 52; // overlay x units
	// ring
	static const int kSegments = 48;
	for (int i = 0; i < kSegments; ++i) {
		const float a0 = 2 * M_PI * i / kSegments, a1 = 2 * M_PI * (i + 1) / kSegments;
		_render->drawLine2D(cx + sinf(a0) * kRadius, cy - cosf(a0) * kRadius * ratio,
			cx + sinf(a1) * kRadius, cy - cosf(a1) * kRadius * ratio, 70, 255, 100, 160);
	}
	// pointer
	if (_ammoWheelX != 0 || _ammoWheelY != 0) {
		const float len = sqrtf((float)(_ammoWheelX * _ammoWheelX + _ammoWheelY * _ammoWheelY));
		const float r = MIN(len / 4, kRadius - 6);
		_render->drawLine2D(cx, cy, cx + _ammoWheelX / len * r, cy + _ammoWheelY / len * r * ratio, 255, 255, 255, 220);
	}
	// one label per ammo type: name and rounds (clip / spare)
	for (int i = 0; i < count; ++i) {
		GameObject *o = list[i];
		const float a = 2 * M_PI * i / count;
		const float lx = cx + sinf(a) * kRadius, ly = cy - cosf(a) * kRadius * ratio;
		// the name (the game's text ends with ': ' for the count it adds), then the
		// rounds left: clip and spare, none for the unlimited ones
		char name[48];
		snprintf(name, sizeof(name), "%s", o->text ? o->text : "?");
		for (int n = strlen(name); n > 0 && (name[n - 1] == ':' || name[n - 1] == ' '); --n) {
			name[n - 1] = 0;
		}
		char buf[64];
		const int type = o->specialData[1][22];
		const int rounds = o->customData[0] + o->customData[1];
		static const int kUnlimited = 1 << 24;
		if (type != 4096 && rounds >= 0 && rounds < kUnlimited) {
			snprintf(buf, sizeof(buf), "%s %d", name, rounds);
		} else {
			snprintf(buf, sizeof(buf), "%s", name);
		}
		int tw, th;
		getStringRect(buf, kFontNameCart, &tw, &th);
		const bool current = (o == _objectsPtrTable[kObjPtrGun]);
		const bool hl = (i == hovered);
		const float bx = lx - tw / 2 - 3, by = ly - 6;
		_render->drawRect2D(bx, by, tw + 6, 12, hl ? 90 : 0, hl ? 70 : 0, 0, hl ? 230 : 190);
		const int lr = hl ? 255 : (current ? 120 : 60), lg = hl ? 220 : 255, lb = hl ? 60 : 100;
		_render->drawLine2D(bx, by, bx + tw + 6, by, lr, lg, lb, 220);
		_render->drawLine2D(bx + tw + 6, by, bx + tw + 6, by + 12, lr, lg, lb, 220);
		_render->drawLine2D(bx + tw + 6, by + 12, bx, by + 12, lr, lg, lb, 220);
		_render->drawLine2D(bx, by + 12, bx, by, lr, lg, lb, 220);
		memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
		drawString((int)(lx - tw / 2), (int)(ly - 4), buf, kFontNameCart, 0);
	}
	// the centre: what releasing Tab selects
	const char *centre = (hovered >= 0) ? "RELEASE TO SELECT" : "AMMO";
	int tw, th;
	getStringRect(centre, kFontNameCart, &tw, &th);
	memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
	drawString((int)(cx - tw / 2), (int)(cy + 6), centre, kFontNameCart, 0);
}

// Controls help (F1): keyboard and mouse on the left, controller on the right
struct HelpLine {
	const char *key;
	const char *action;
};

static const HelpLine kHelpMouseLook[] = {
	{ "MOUSE", "AIM AND LOOK" },
	{ "WHEEL", "CAMERA ZOOM" },
	{ "MIDDLE", "RESET CAMERA" },
	{ "W A S D", "MOVE AND STRAFE" },
	{ "SHIFT", "WALK" },
	{ "SPACE", "JUMP" },
	{ "C  F", "DUCK  ROLL" },
	{ "2X W A D", "ROLL THAT WAY" },
	{ "R CLICK  Q", "DRAW OR HOLSTER GUN" },
	{ "L CLICK", "SHOOT" },
	{ "R", "RELOAD" },
	{ "E", "USE OR ACTION" },
	{ "HOLD TAB", "AMMO WHEEL" },
	{ "I", "INVENTORY" },
	{ "U  1 TO 5", "USE ITEM" },
	{ "ESC", "SAVE AND LOAD MENU" },
	{ "F5  F9", "QUICK SAVE  LOAD" },
	{ "ALT ENTER", "FULLSCREEN" },
	{ "F3", "FOG ON OR OFF" },
	{ 0, 0 }
};

static const HelpLine kHelpClassic[] = {
	{ "ARROWS", "MOVE" },
	{ "SHIFT", "WALK" },
	{ "J", "JUMP" },
	{ "ALT  V", "GUN MODE" },
	{ "CTRL  B", "SHOOT" },
	{ "ENTER", "RELOAD" },
	{ "SPACE", "ACTION" },
	{ "TAB", "ITEM CATEGORY" },
	{ "I", "INVENTORY" },
	{ "U", "USE ITEM" },
	{ "1 TO 5", "USE ITEM NUMBER" },
	{ "ESC", "SAVE AND LOAD MENU" },
	{ "S  L", "SAVE  LOAD" },
	{ "ALT ENTER", "FULLSCREEN" },
	{ "F3", "FOG ON OR OFF" },
	{ 0, 0 }
};

// the controller buttons go through the same game keys (see setupKeyMap)
static const HelpLine kHelpController[] = {
	{ "STICK", "MOVE" },
	{ "DPAD", "MOVE" },
	{ "RB  R3", "WALK" },
	{ "LB  L3", "JUMP" },
	{ "A", "GUN" },
	{ "X", "SHOOT" },
	{ "B", "USE" },
	{ "Y", "USE ITEM" },
	{ "START", "INVENTORY" },
	{ "BACK", "MENU" },
	{ 0, 0 }
};

void Game::drawHelpColumn(const char *title, const void *linesTable, int x, int y, int w) {
	const HelpLine *lines = (const HelpLine *)linesTable;
	static const int kLineH = 8;
	int tw, th;
	memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
	drawString(x, y, title, kFontNameCart, 0);
	_render->drawLine2D(x, y + kLineH + 1, x + w, y + kLineH + 1, 70, 255, 100, 200);
	int keyW = 0;
	for (int i = 0; lines[i].key; ++i) {
		getStringRect(lines[i].key, kFontNameCart, &tw, &th);
		if (tw > keyW) {
			keyW = tw;
		}
	}
	y += kLineH + 5;
	for (int i = 0; lines[i].key; ++i, y += kLineH) {
		memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
		drawString(x, y, lines[i].key, kFontNameCart, 0);
		memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
		drawString(x + keyW + 8, y, lines[i].action, kFontNameCart, 0);
	}
}

void Game::drawHelp() {
	if (!_helpVisible) {
		return;
	}
	_render->drawRect2D(4, 4, kScreenWidth - 8, kScreenHeight - 8, 0, 0, 0, 255);
	_render->drawLine2D(4, 4, kScreenWidth - 4, 4, 40, 160, 60, 220);
	_render->drawLine2D(kScreenWidth - 4, 4, kScreenWidth - 4, kScreenHeight - 4, 40, 160, 60, 220);
	_render->drawLine2D(kScreenWidth - 4, kScreenHeight - 4, 4, kScreenHeight - 4, 40, 160, 60, 220);
	_render->drawLine2D(4, kScreenHeight - 4, 4, 4, 40, 160, 60, 220);
	int tw, th;
	static const char *kTitle = "CONTROLS";
	getStringRect(kTitle, kFontNameCart, &tw, &th);
	memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
	drawString(12, 9, kTitle, kFontNameCart, 0);
	if (_params.mouseLook) {
		drawHelpColumn("KEYBOARD AND MOUSE", kHelpMouseLook, 12, 24, 162);
	} else {
		drawHelpColumn("KEYBOARD", kHelpClassic, 12, 24, 162);
	}
	drawHelpColumn("CONTROLLER", kHelpController, 196, 24, 112);
	static const char *kClose = "F1 OR ESC TO CLOSE";
	getStringRect(kClose, kFontNameCart, &tw, &th);
	memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
	drawString(kScreenWidth - 12 - tw, 9, kClose, kFontNameCart, 0);
}

void Game::drawMinimap() {
	if (!isMouseLookActive() || !_params.minimap) {
		return;
	}
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply) {
		return;
	}
	static const float kSize = 64;   // overlay units (the screen is 320x200)
	static const float kCell = 3.5f; // overlay units per map cell
	const float ratio = _render->getOverlayUnitRatio(); // keep the map square on screen
	const float kSizeV = kSize * ratio;
	const float x0 = (float)kScreenWidth - kSize - 4, y0 = (float)kScreenHeight - kSizeV - 4 * ratio;
	const float x1 = x0 + kSize, y1 = y0 + kSizeV;
	const float cu = x0 + kSize / 2, cv = y0 + kSizeV / 2;
	_render->drawRect2D(x0, y0, kSize, kSizeV, 0, 16, 0, 120);
	// map cell coordinates to the map square: forward (aim) up, right to the right
	static const float kAngle = 2 * M_PI / 1024;
	const float a = getAimYaw(o_ply) * kAngle;
	const float fx = sinf(a), fz = cosf(a);                       // forward
	const float rx = sinf(a + M_PI / 2), rz = cosf(a + M_PI / 2); // right
	const float px = (o_ply->xPosParent + o_ply->xPos) / (float)(16 << kPosShift);
	const float pz = (o_ply->zPosParent + o_ply->zPos) / (float)(16 << kPosShift);
	const int range = (int)(kSize / kCell * 0.75f) + 1;
	const int pcx = (int)px, pcz = (int)pz;
	for (int x = pcx - range; x <= pcx + range; ++x) {
		for (int z = pcz - range; z <= pcz + range; ++z) {
			if (x < 0 || x >= kMapSizeX || z < 0 || z >= kMapSizeZ || !_mapSeen[x][z]) {
				continue;
			}
			const CellMap *cell = &_sceneCellMap[x][z];
			if (cell->type == 1) {
				continue;
			}
			MinimapEdge edges[6];
			int edgesCount = 0;
			// walls around the open cell
			if (x == 0 || _sceneCellMap[x - 1][z].type == 1) addEdge(edges, edgesCount, x, z, x, z + 1);
			if (x == kMapSizeX - 1 || _sceneCellMap[x + 1][z].type == 1) addEdge(edges, edgesCount, x + 1, z, x + 1, z + 1);
			if (z == 0 || _sceneCellMap[x][z - 1].type == 1) addEdge(edges, edgesCount, x, z, x + 1, z);
			if (z == kMapSizeZ - 1 || _sceneCellMap[x][z + 1].type == 1) addEdge(edges, edgesCount, x, z + 1, x + 1, z + 1);
			// thin walls, grids and doors inside the cell
			switch (cell->type) {
			case 3:
				addEdge(edges, edgesCount, x, z, x + 1, z);
				break;
			case 10:
				addEdge(edges, edgesCount, x + 1, z, x + 1, z + 1);
				break;
			case 11:
				addEdge(edges, edgesCount, x, z + .5f, x + 1, z + .5f);
				break;
			case 4: case 5: case 16: case 17:
				addEdge(edges, edgesCount, x + .8f, z, x + .8f, z + 1, true);
				break;
			case 6: case 7: case 18: case 19:
				addEdge(edges, edgesCount, x, z + .5f, x + 1, z + .5f, true);
				break;
			}
			for (int i = 0; i < edgesCount; ++i) {
				const float ax = edges[i].ax - px, az = edges[i].az - pz;
				const float bx = edges[i].bx - px, bz = edges[i].bz - pz;
				float u0 = cu + (ax * rx + az * rz) * kCell, v0 = cv - (ax * fx + az * fz) * kCell * ratio;
				float u1 = cu + (bx * rx + bz * rz) * kCell, v1 = cv - (bx * fx + bz * fz) * kCell * ratio;
				if (clipSegment(u0, v0, u1, v1, x0 + 1, y0 + ratio, x1 - 1, y1 - ratio)) {
					if (edges[i].door) {
						_render->drawLine2D(u0, v0, u1, v1, 255, 210, 80, 220);
					} else {
						_render->drawLine2D(u0, v0, u1, v1, 70, 255, 100, 230);
					}
				}
			}
		}
	}
	// the player: arrow pointing up (the aim)
	_render->drawTriangle2D(cu, cv - 3.5f * ratio, cu - 2.5f, cv + 2.5f * ratio, cu, cv + ratio, 255, 255, 255, 240);
	_render->drawTriangle2D(cu, cv - 3.5f * ratio, cu, cv + ratio, cu + 2.5f, cv + 2.5f * ratio, 255, 255, 255, 240);
	// frame
	_render->drawLine2D(x0, y0, x1, y0, 40, 160, 60, 200);
	_render->drawLine2D(x1, y0, x1, y1, 40, 160, 60, 200);
	_render->drawLine2D(x1, y1, x0, y1, 40, 160, 60, 200);
	_render->drawLine2D(x0, y1, x0, y0, 40, 160, 60, 200);
}

// Translate the mouse look scheme into the original game inputs for this tick:
//   W            run forward (up)
//   S            walk backward (repeated back steps)
//   C            duck (down)
//   A/D          side step (shift + left/right), mouse steers when running
//   left click   gun out: shoot (ctrl)
//   right click  draw / holster the gun (alt), like Q
void Game::updateMouseLookInput() {
	if (_ammoWheelPick) {
		selectAmmo(_ammoWheelPick); // chosen on the ammo wheel
		_ammoWheelPick = 0;
	}
	const bool forward = (inp.dirMask & kInputDirUp) != 0;
	const bool backward = inp.backStepKey;
	const uint8_t sideMask = inp.dirMask & (kInputDirLeft | kInputDirRight);
	const bool shiftKeyWalk = inp.shiftKey; // the walk key, before A/D add the side step
	if (sideMask == kInputDirLeft || sideMask == kInputDirRight) {
		if (forward || backward) {
			// the mouse is steering, ignore the turn keys
			inp.dirMask &= ~(kInputDirLeft | kInputDirRight);
		} else {
			inp.shiftKey = true;
		}
	}
	// strafe running: A/D while running (or slowing down) or backing up push the player
	// sideways each tick (applyStrafePush), he keeps facing the aim. Standing still A/D
	// are the side step of the game.
	_strafeDir = 0;
	_strafeOffset = _strafeTarget = 0;
	_userMoving = forward || backward;
	if (!isConradInShootingPos() && (sideMask == kInputDirLeft || sideMask == kInputDirRight) && (forward || backward || _plyMoving)) {
		_strafeDir = (sideMask == kInputDirLeft) ? -1 : 1;
		_strafeTarget = (backward ? -1 : 1) * _strafeDir * 72; // drawn twist, ~25 degrees
		_userMoving = true;
		inp.dirMask &= ~(kInputDirLeft | kInputDirRight);
		inp.shiftKey = shiftKeyWalk;
	}
	if (backward) {
		// the back step triggers on key press, re-press it every other tick to keep walking
		inp.backStepKey = (_ticks & 1) == 0;
	}
	const bool aiming = isConradInShootingPos();
	if (forward && aiming) {
		// gun out: creep forward with the steps of the game (like the back steps of S),
		// the gun stays out. The step triggers on key press, re-press every other tick.
		inp.dirMask &= ~kInputDirUp;
		inp.footStepKey = (_ticks & 1) == 0;
	}
	_forwardPrev = forward;
	// left click fires (gun out), right click (or Q) draws and holsters the gun. E on a
	// marked thing walks the player to it and uses it, otherwise E is the action key.
	if (_mouseRightPressed && _mouseGunToggleTicks == 0) {
		_mouseGunToggleTicks = 2; // the gun mode key of the game, held for 2 ticks
	}
	_mouseLeftPressed = _mouseRightPressed = false;
	GameObject *target = 0;
	if (inp.spaceKey && !aiming && isAimingAtInteractiveObject(&target) && target) {
		inp.spaceKey = false; // pressed by updateAutoUse once there
		_autoUseTarget = target;
		_autoUseTicks = 0;
		_autoUseStuckTicks = 0;
		// face this way when using it: the triggers expect the player to face the object
		GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
		const int dx = target->xPosParent + target->xPos + (target->xFrm1 + target->xFrm2) / 2 - (o_ply->xPosParent + o_ply->xPos);
		const int dz = target->zPosParent + target->zPos + (target->zFrm1 + target->zFrm2) / 2 - (o_ply->zPosParent + o_ply->zPos);
		_autoUseYaw = getAngleFromPos(dx, dz) & 1023;
	}
	updateAutoUse();
	if (_mouseLeftDown && aiming) {
		inp.ctrlKey = true; // fire
		_fireOverrideTicks = 8;
	}
	if (_mouseGunToggleTicks > 0) {
		--_mouseGunToggleTicks;
		inp.altKey = true;
	}
	// combat roll (see applyRollPush): forward, or the way A / D / S are held
	if (_rollRequest) {
		_rollRequest = false;
		GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
		if (_rollTicks == 0 && o_ply) {
			int dir = 0; // relative to the aim, 1024 per turn
			_rollSideways = 0;
			int side = 0;
			if (_rollRequestDir != 2) {
				side = _rollRequestDir; // double tap
			} else if (sideMask == kInputDirLeft) {
				side = -1; // F with A / D / S held
			} else if (sideMask == kInputDirRight) {
				side = 1;
			} else if (backward) {
				dir = 512;
			}
			if (side != 0) {
				dir = side * 256;
				_rollSideways = side;
			}
			_rollBackward = (dir == 512);
			_rollYaw = (getAimYaw(o_ply) + dir) & 1023;
			_rollTicks = kRollTicks;
		}
	}
	if (_rollTicks > 0) {
		// crouched for the whole roll, no other move
		inp.dirMask = kInputDirDown;
		inp.shiftKey = false;
		inp.footStepKey = false;
		inp.backStepKey = false;
		inp.ctrlKey = false;
		inp.jumpKey = false;
		_strafeDir = 0;
	}
}

// The game's action button only reaches triggers whose box overlaps the player (see
// sendMessage), so a click on a trigger walks the player into it, then presses action.
// Ray from the camera through the crosshair (the aim yaw): the first enemy before a
// wall is the target of the player's shot, otherwise the point on the wall.
static bool isShootableTarget(const GameObject *o) {
	if (o->state != 1 || (o->xFrm1 == o->xFrm2 && o->zFrm1 == o->zFrm2)) {
		return false;
	}
	const int type = o->specialData[1][21];
	return type != 8 && isHostileObjectType(type); // 8 are the shots
}

void Game::updateCrosshairTarget() {
	_crossTarget = 0;
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply || !_mouseLookOverride) {
		_aimConvergence = 0;
		return;
	}
	const int aim = getAimYaw(o_ply);
	const int sinA = g_sin[aim];
	const int cosA = g_cos[aim];
	const int xPly = o_ply->xPosParent + o_ply->xPos;
	const int zPly = o_ply->zPosParent + o_ply->zPos;
	// along the ray, from the camera to far away or a wall
	static const int kStep = 2;     // units
	static const int kRange = 400;  // units
	int xHit = _mainCam.x + sinA * kRange, zHit = _mainCam.z + cosA * kRange;
	for (int d = 4; d <= kRange; d += kStep) {
		const int x = _mainCam.x + sinA * d;
		const int z = _mainCam.z + cosA * d;
		if (isBehindCameraClip(x, z)) {
			continue; // the camera is behind a wall: the ray starts at the cut
		}
		const int cx = x >> (4 + kPosShift);
		const int cz = z >> (4 + kPosShift);
		if (cx < 0 || cx >= kMapSizeX || cz < 0 || cz >= kMapSizeZ) {
			xHit = x;
			zHit = z;
			break;
		}
		CellMap *cell = &_sceneCellMap[cx][cz];
		bool found = false;
		for (CollisionSlot *slot = cell->colSlot; slot && !found; slot = slot->next) {
			GameObject *o = slot->o;
			if (o == o_ply || !isShootableTarget(o)) {
				continue;
			}
			const int ox = o->xPosParent + o->xPos;
			const int oz = o->zPosParent + o->zPos;
			const int m = 2 << kPosShift;
			if (x >= ox + o->xFrm1 - m && x <= ox + o->xFrm2 + m && z >= oz + o->zFrm1 - m && z <= oz + o->zFrm2 + m) {
				_crossTarget = o;
				found = true;
			}
		}
		if (found) {
			xHit = _crossTarget->xPosParent + _crossTarget->xPos;
			zHit = _crossTarget->zPosParent + _crossTarget->zPos;
			break;
		}
		if (cell->type == 1) {
			xHit = x;
			zHit = z;
			break;
		}
	}
	_crossX = xHit;
	_crossZ = zHit;
	int a = (getAngleFromPos(xHit - xPly, zHit - zPly) - aim) & 1023;
	if (a >= 512) {
		a -= 1024;
	}
	_aimConvergence = CLIP(a, -64, 64);
}

// The shot of the player (hitscan to the locked target, or a bullet flying straight)
// goes to the enemy under the crosshair, or straight to the crosshair point.
void Game::applyFireOverride() {
	if (_fireOverrideTicks <= 0) {
		return;
	}
	--_fireOverrideTicks;
	if (_crossTarget) {
		_varsTable[12] = _crossTarget->objKey;
		if (_varsTable[13] < 16) {
			_varsTable[13] = 16;
		}
	} else {
		_varsTable[12] = 0;
		_varsTable[13] = 0;
	}
}

// Strafe running: move the player sideways (relative to the aim) after the game logic
// moved him for this tick, if the place is free (same collision test as the game).
void Game::applyStrafePush(int xBefore, int zBefore) {
	GameObject *o = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o) {
		_plyMoving = false;
		return;
	}
	// moving: the game moved him this tick (running, slowing down, stepping)
	const int moved = (ABS(o->xPosParent + o->xPos - xBefore) + ABS(o->zPosParent + o->zPos - zBefore)) >> kPosShift;
	// the run animation moves the player in bursts (a stride is 4 ticks): moving if he
	// moved in one of the last 4 ticks
	if (moved > 0) {
		_plyMovingTicks = 4;
	} else if (_plyMovingTicks > 0) {
		--_plyMovingTicks;
	}
	_plyMoving = (_plyMovingTicks > 0);
	if (_strafeDir == 0 || !isMouseLookActive() || isConradInShootingPos() || _rollTicks > 0) {
		return;
	}
	static const int kStrafeStep = 3 << 14; // 1.5 units per tick
	pushPlayer(o, (getAimYaw(o) + _strafeDir * 256) & 1023, kStrafeStep);
}

// Move the player by step (15 bit fixed point units) towards a (object yaw), or by half
// of it, if the place is free (the collision test of the game). false if blocked.
bool Game::pushPlayer(GameObject *o, int a, int fullStep) {
	for (int step = fullStep; step >= fullStep / 2; step /= 2) {
		const int dx = (int)(((int64_t)g_sin[a] * step) >> 15);
		const int dz = (int)(((int64_t)g_cos[a] * step) >> 15);
		const int x = o->xPosParent + o->xPos + dx;
		const int z = o->zPosParent + o->zPos + dz;
		// the test writes variables the scripts read: keep them
		const int32_t var21 = _varsTable[21], var32 = _varsTable[32];
		GameObject *refObject = _updateGlobalPosRefObject;
		GameObject *o_current = _currentObject;
		_currentObject = o;
		CollisionSlot2 slots2[65];
		slots2[0].box = -1;
		const bool free = setCollisionSlotsUsingCallback2(o, x, z, &Game::collisionSlotCb3, ~1, slots2);
		_varsTable[21] = var21;
		_varsTable[32] = var32;
		_updateGlobalPosRefObject = refObject;
		if (free) {
			o->xPos += dx;
			o->zPos += dz;
			o->xPosWorld += dx;
			o->zPosWorld += dz;
			resetCollisionSlot(o);
			setCollisionSlotsUsingCallback1(x, z, &Game::collisionSlotCb2);
			CellMap *cell = getCellMapShr19(x, z);
			const int room = (cell->room != 0) ? cell->room : cell->room2;
			if (room != 0) {
				o->room = room;
			}
			_currentObject = o_current;
			return true;
		}
		_currentObject = o_current;
	}
	return false;
}

// Combat roll (mouse look, F): the game has no roll animation. The player crouches (the
// duck input is held), the crouched model turns over once (drawn, see getRollAngle) and
// he is pushed along the roll each tick, with the collision test of the game.
void Game::applyRollPush() {
	if (_rollTicks <= 0) {
		return;
	}
	GameObject *o = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (o && _rollTicks <= kRollTicks - 1) { // the first tick crouches
		static const int kRollStep = 2 << 15; // units per tick
		pushPlayer(o, _rollYaw, kRollStep);
	}
	--_rollTicks;
}

// The animation frame an object is drawn with: its current one, or for the rolling
// player a tucked pose (the game has no roll: running or slowing down it would show the
// run with the legs out). The tuck is the most compact crouch frame of the player's
// model in the level, found once.
int16_t Game::getDrawnFrameKey(GameObject *o) {
	const int16_t key = _res.getChild(kResType_ANI, o->anim.currentAnimKey);
	if (_rollTicks <= 0 || !isMouseLookActive() || o->objKey != _varsTable[kVarPlayerObject] || key == 0) {
		return key;
	}
	if (_rollTuckFrame == 0) {
		_rollTuckFrame = findTuckFrame(key);
	}
	return (_rollTuckFrame > 0) ? _rollTuckFrame : key;
}

int16_t Game::findTuckFrame(int16_t currentFrame) {
	const uint8_t *p_cur = _res.getData(kResType_ANI, currentFrame, "ANIFRAM");
	if (!p_cur || p_cur[2] != 9) {
		return -1;
	}
	const uint8_t *f_cur = _res.getData(kResType_F3D, READ_LE_UINT16(p_cur), "FORM3D");
	if (!f_cur) {
		return -1;
	}
	const int polyKey = READ_LE_UINT16(f_cur + 16);
	int16_t best = -1;
	float bestRadius = 1e9f;
	for (int node = 1; node < _res._treesTableCount[kResType_ANI]; ++node) {
		const int16_t frame = _res.getChild(kResType_ANI, node);
		if (frame <= 0 || frame >= _res._treesTableCount[kResType_ANI] || !_res._treesTable[kResType_ANI][frame].data) {
			continue;
		}
		const uint8_t *p_anifram = _res.getData(kResType_ANI, frame, "ANIFRAM");
		if (!p_anifram || p_anifram[2] != 9 || p_anifram[3] != 0) {
			continue; // a mesh, facing straight
		}
		const int16_t f3dKey = READ_LE_UINT16(p_anifram);
		if (f3dKey <= 0 || f3dKey >= _res._treesTableCount[kResType_F3D] || !_res._treesTable[kResType_F3D][f3dKey].data) {
			continue;
		}
		const uint8_t *p_form3d = _res.getData(kResType_F3D, f3dKey, "FORM3D");
		const uint8_t *p_vertices = _res.getData(kResType_F3D, f3dKey, "F3DDATA");
		if (!p_form3d || !p_vertices || READ_LE_UINT16(p_form3d + 16) != polyKey) {
			continue;
		}
		const int count = READ_LE_UINT16(p_form3d + 18);
		if (count <= 0) {
			continue;
		}
		// crouched (low) and compact: the smallest radius around the mass centre, in the
		// true proportions (mesh x, z 1/8 of a unit, y 1/4 on screen)
		float cx = 0, cy = 0, cz = 0;
		int ymin = 1 << 20, ymax = -(1 << 20);
		for (int i = 0; i < count; ++i) {
			const Vertex v = READ_VERTEX32(p_vertices + i * 4);
			cx += v.x / 8.f;
			cy += v.y / 4.f;
			cz += v.z / 8.f;
			ymin = MIN(ymin, v.y);
			ymax = MAX(ymax, v.y);
		}
		if (ymax - ymin < 40 || ymax - ymin > 50 || ymax < 120) {
			continue; // crouched only: not standing, not lying, the feet on the floor (126)
		}
		cx /= count;
		cy /= count;
		cz /= count;
		float radius = 0;
		for (int i = 0; i < count; ++i) {
			const Vertex v = READ_VERTEX32(p_vertices + i * 4);
			const float dx = v.x / 8.f - cx, dy = v.y / 4.f - cy, dz = v.z / 8.f - cz;
			radius = MAX(radius, dx * dx + dy * dy + dz * dz);
		}
		if (radius < bestRadius) {
			bestRadius = radius;
			best = frame;
		}
	}
	return best;
}

// The player model is turned over while rolling, around his mass centre (the mean of
// its vertices). Returns how much higher to draw him (world units, 15 bit fixed point)
// so no part goes below the floor during the turn.
int Game::setSceneObjectRoll(const SceneObject *so) {
	if ((_rollTicks <= 0 && _debugRollAngle < 0) || !isMouseLookActive() || _drawingInset || so->o->objKey != _varsTable[kVarPlayerObject]) {
		return 0;
	}
	const float angle = (_debugRollAngle >= 0) ? _debugRollAngle : getRollAngle();
	if (angle <= 0.f || angle >= 360.f || so->verticesCount <= 0) {
		return 0;
	}
	int sx = 0, sy = 0, sz = 0;
	for (int i = 0; i < so->verticesCount; ++i) {
		const Vertex v = so->blendVertices ? so->blendVertices[i] : READ_VERTEX32(so->verticesData + i * 4);
		sx += v.x;
		sy += v.y;
		sz += v.z;
	}
	// mesh x and z are 1/8 of a world unit, y 1/2 (see Render::beginObjectDraw)
	const float n = (float)so->verticesCount;
	const float px = sx / n / 8.f, py = sy / n / 2.f, pz = sz / n / 8.f;
	// forward or backward: around the side axis, sideways: around the forward axis
	if (_rollSideways != 0) {
		_render->setObjectRoll(_rollSideways * angle, 0.f, 1.f, px, py, pz);
	} else {
		_render->setObjectRoll(_rollBackward ? angle : -angle, 1.f, 0.f, px, py, pz); // head first, forward
	}
	// the lowest point of the turned model, in the true proportions (y is halved on
	// screen): lift the model so it stays on the floor (mesh y 126 is the floor)
	const float a = angle * (float)M_PI / 180.f;
	const float c = cosf(a), s = sinf(a);
	float lowest = 0.f; // true units below the pivot
	for (int i = 0; i < so->verticesCount; ++i) {
		const Vertex v = so->blendVertices ? so->blendVertices[i] : READ_VERTEX32(so->verticesData + i * 4);
		const float dy = (v.y / 2.f - py) * .5f;
		const float dh = (_rollSideways != 0) ? (v.x / 8.f - px) : (v.z / 8.f - pz);
		const float y = dy * c + dh * s * ((_rollSideways != 0) ? 1.f : -1.f);
		const float y2 = dy * c - dh * s * ((_rollSideways != 0) ? 1.f : -1.f);
		lowest = MAX(lowest, MAX(y, y2)); // either way round, keep the deepest
	}
	const float floor = (63.f - py) * .5f; // true units from the pivot down to the floor
	const float lift = MAX(0.f, lowest - floor) * 2.f; // world units
	return (int)(lift * (1 << kPosShift));
}

// the turn of the rolling model, 0..360 degrees, smooth between the ticks
float Game::getRollAngle() const {
	if (_rollTicks <= 0) {
		return 0.f;
	}
	// the first ticks crouch (the game takes 2 ticks to tuck the player), then the turn
	static const int kTuckTicks = 2;
	const float t = (_interFrameT >= 0) ? _interFrameT / 256.f : 0.f;
	const float done = (kRollTicks - _rollTicks) + t - kTuckTicks;
	return CLIP(done / (float)(kRollTicks - kTuckTicks), 0.f, 1.f) * 360.f;
}

void Game::updateAutoUse() {
	if (_autoUseSettleTicks > 0) {
		// stand still so the player is back to idle (action is ignored while walking)
		if (--_autoUseSettleTicks == 0) {
			inp.spaceKey = true;
		}
		return;
	}
	if (!_autoUseTarget) {
		return;
	}
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	const bool playerMoves = (inp.dirMask != 0) || inp.backStepKey || isConradInShootingPos();
	if (!o_ply || playerMoves || _autoUseTicks > 60) {
		_autoUseTarget = 0; // cancelled: the player moved, drew the gun or could not get there
		return;
	}
	GameObject *o = _autoUseTarget;
	const int xPly = o_ply->xPosParent + o_ply->xPos;
	const int zPly = o_ply->zPosParent + o_ply->zPos;
	if (testCollisionSlotRect2(o_ply, o, xPly, zPly)) {
		o_ply->pitch = _autoUseYaw;
		_autoUseSettleTicks = (_autoUseTicks == 0) ? 1 : 4;
		_autoUseTarget = 0;
		return;
	}
	const int xTarget = o->xPosParent + o->xPos + (o->xFrm1 + o->xFrm2) / 2;
	const int zTarget = o->zPosParent + o->zPos + (o->zFrm1 + o->zFrm2) / 2;
	if (_autoUseTicks != 0 && ABS(xPly - _autoUseLastX) < (1 << 13) && ABS(zPly - _autoUseLastZ) < (1 << 13)) {
		if (++_autoUseStuckTicks > 6) {
			// blocked before reaching the trigger box (furniture on the way): when the
			// box is close, step into its nearest point, like the game itself aligns the
			// player when using something, then press action
			const int x1 = o->xPosParent + o->xPos + o->xFrm1 + (1 << kPosShift);
			const int x2 = o->xPosParent + o->xPos + o->xFrm2 - (1 << kPosShift);
			const int z1 = o->zPosParent + o->zPos + o->zFrm1 + (1 << kPosShift);
			const int z2 = o->zPosParent + o->zPos + o->zFrm2 - (1 << kPosShift);
			const int xNew = (x1 < x2) ? CLIP(xPly, x1, x2) : xTarget;
			const int zNew = (z1 < z2) ? CLIP(zPly, z1, z2) : zTarget;
			const int dist = (ABS(xNew - xPly) + ABS(zNew - zPly)) >> kPosShift;
			const int cx = xNew >> (4 + kPosShift);
			const int cz = zNew >> (4 + kPosShift);
			if (dist <= 24 && cx >= 0 && cx < kMapSizeX && cz >= 0 && cz < kMapSizeZ && _sceneCellMap[cx][cz].type != 1 && hasLineOfSight(xPly, zPly, xNew, zNew)) {
				o_ply->xPos = xNew - o_ply->xPosParent;
				o_ply->zPos = zNew - o_ply->zPosParent;
				resetCollisionSlot(o_ply);
				GameObject *o_current = _currentObject;
				_currentObject = o_ply;
				setCollisionSlotsUsingCallback1(xNew, zNew, &Game::collisionSlotCb2);
				_currentObject = o_current;
			}
			o_ply->pitch = _autoUseYaw;
			_autoUseSettleTicks = 4;
			_autoUseTarget = 0;
			return;
		}
	} else {
		_autoUseStuckTicks = 0;
	}
	_autoUseLastX = xPly;
	_autoUseLastZ = zPly;
	++_autoUseTicks;
	o_ply->pitch = getAngleFromPos(xTarget - xPly, zTarget - zPly) & 1023;
	inp.dirMask |= kInputDirUp; // walk (shift + up) towards the trigger
	inp.shiftKey = true;
}

// The mouse sets the aim yaw (camera, crosshair). The player faces the aim plus the
// strafe offset (running diagonally with W/S + A/D). Changes the game makes to the
// player yaw (scripts, alignment when using something) are carried into the aim.
int Game::getAimYaw(const GameObject *o_ply) const {
	return _aimYawValid ? _aimYaw : o_ply->pitch;
}

void Game::applyMouseLook() {
	if (!isMouseLookActive()) {
		_mouseLookDx = 0;
		_mouseLookDy = 0;
		_aimYawValid = false;
		_strafeOffset = _strafeTarget = 0;
		return;
	}
	// vertical: camera tilt only, clamped to about +/-60 degrees
	const int deltaY = _mouseLookDy / 100;
	if (deltaY != 0) {
		_mouseLookDy -= deltaY * 100;
		_mouseLookTilt -= deltaY;
		if (_mouseLookTilt > kMouseLookTiltMax) {
			_mouseLookTilt = kMouseLookTiltMax;
		} else if (_mouseLookTilt < -kMouseLookTiltMax) {
			_mouseLookTilt = -kMouseLookTiltMax;
		}
	}
	const int delta = _mouseLookDx / 100;
	_mouseLookDx -= delta * 100;
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply || (o_ply->flags[1] & 0x10000) == 0) {
		_aimYawValid = false;
		return;
	}
	if (!_aimYawValid || o_ply->objKey != _aimYawObjKey) {
		_aimYaw = o_ply->pitch;
		_aimYawObjKey = o_ply->objKey;
		_strafeOffset = 0;
		_aimYawValid = true;
	} else if (o_ply->pitch != _lastPlayerPitch) {
		int d = (o_ply->pitch - _lastPlayerPitch) & 1023;
		if (d >= 512) {
			d -= 1024;
		}
		// while the player runs or strafes with the keys, the game turns are it steering him
		// along walls (updateGlobalPos +/-48, run scripts): the aim stays where the mouse
		// put it. Other turns (aligning to use something) carry into the aim.
		if (!_userMoving && ABS(d) != 48) {
			_aimYaw = (_aimYaw + d) & 1023;
		}
	}
	_aimYaw = (_aimYaw + delta) & 1023;
	// the twist is only drawn: ease it per frame so the body turns smoothly
	if (_twistDraw < _strafeTarget) {
		_twistDraw = MIN(_twistDraw + 6, _strafeTarget);
	} else if (_twistDraw > _strafeTarget) {
		_twistDraw = MAX(_twistDraw - 6, _strafeTarget);
	}
	// gun out: turn the player so the shot meets the crosshair point (the camera is
	// over the shoulder, its centre ray does not start at the gun)
	const int convergence = isConradInShootingPos() ? _aimConvergence : 0;
	o_ply->pitch = (_aimYaw + _strafeOffset + convergence) & 1023;
	_lastPlayerPitch = o_ply->pitch;
}

// Remember where each object was drawn on this game tick (the scene is drawn before
// the objects run): the render-only frames glide from there to the new positions.
static void recordDrawnObject(GameObject *o, int tick) {
	o->xPosWorldDrawn = o->xPosParent + o->xPos;
	o->yPosWorldDrawn = o->yPosParent + o->yPos;
	o->zPosWorldDrawn = o->zPosParent + o->zPos;
	o->pitchDrawn = o->pitch;
	o->drawnTick = tick;
}

void Game::recordDrawnObjects() {
	for (int i = 0; i < _objectsDrawCount; ++i) {
		recordDrawnObject(_objectsDrawList[i], _ticks + 1);
	}
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (o_ply) {
		recordDrawnObject(o_ply, _ticks + 1);
	}
}

// Glide the objects drawn in a render-only frame. The drawn position of an object is
// its anchor (xPosWorld, which may only move once per animation cycle) plus the
// offset baked in the current animation frame, so the logical position (xPos) is what
// moves on screen: draw the current frame shifted back by the part of the logical move
// not done yet, t/256 of the way from the last tick. Long jumps (teleports) are not
// glided. The game values are saved for restoreGlidedObjects.
int Game::glideDrawnObjects(int t, GameObject **list, int *saved, int max) {
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	GameObject *candidates[kObjectsDrawListSize + 1];
	int candidatesCount = 0;
	for (int i = 0; i < _objectsDrawCount; ++i) {
		candidates[candidatesCount++] = _objectsDrawList[i];
	}
	if (o_ply) {
		candidates[candidatesCount++] = o_ply;
	}
	int count = 0;
	for (int i = 0; i < candidatesCount && count < max; ++i) {
		GameObject *o = candidates[i];
		if (o->drawnTick != _ticks) { // recorded on the last tick, before ++_ticks
			continue;
		}
		const int dx = o->xPosParent + o->xPos - o->xPosWorldDrawn;
		const int dy = o->yPosParent + o->yPos - o->yPosWorldDrawn;
		const int dz = o->zPosParent + o->zPos - o->zPosWorldDrawn;
		if (ABS(dx) > (32 << kPosShift) || ABS(dz) > (32 << kPosShift) || ABS(dy) > (64 << kPosShift)) {
			continue;
		}
		bool dup = false;
		for (int j = 0; j < count && !dup; ++j) {
			dup = (list[j] == o);
		}
		if (dup) {
			continue;
		}
		list[count] = o;
		saved[count * 4 + 0] = o->xPosWorld;
		saved[count * 4 + 1] = o->yPosWorld;
		saved[count * 4 + 2] = o->zPosWorld;
		saved[count * 4 + 3] = o->pitch;
		++count;
		o->glideShiftX = (int)((int64_t)dx * t >> 8) - dx;
		o->glideShiftY = (int)((int64_t)dy * t >> 8) - dy;
		o->glideShiftZ = (int)((int64_t)dz * t >> 8) - dz;
		o->xPosWorld += o->glideShiftX;
		o->yPosWorld += o->glideShiftY;
		o->zPosWorld += o->glideShiftZ;
		if (o == o_ply) {
			continue; // the player yaw follows the mouse
		}
		int da = (o->pitch - o->pitchDrawn) & 1023;
		if (da >= 512) {
			da -= 1024;
		}
		if (ABS(da) < 256) {
			const int pitch = o->pitchDrawn + da * t / 256;
			o->glideShiftPitch = pitch - o->pitch;
			o->pitch = pitch & 1023;
		}
	}
	return count;
}

void Game::restoreGlidedObjects(GameObject **list, const int *saved, int count) {
	for (int i = 0; i < count; ++i) {
		GameObject *o = list[i];
		o->xPosWorld = saved[i * 4 + 0];
		o->yPosWorld = saved[i * 4 + 1];
		o->zPosWorld = saved[i * 4 + 2];
		o->pitch = saved[i * 4 + 3];
		o->glideShiftX = o->glideShiftY = o->glideShiftZ = 0;
		o->glideShiftPitch = 0;
	}
}

// Rotation of the mesh drawing (Render::beginObjectDraw: glRotatef around y)
static void rotateMeshPoint(float a, float x, float z, float *rx, float *rz) {
	const float c = cosf(a), s = sinf(a);
	*rx =  x * c + z * s;
	*rz = -x * s + z * c;
}

// Render-only frames: the animations are meshes per frame, switched on the game ticks
// (20 per second). Blend the pose drawn on the last tick with the current frame, t/256
// of the way. Only frames of the same model (same polygons, same vertex count) blend.
// Objects blend in world space (the move from the anchor jumps of the animations is
// smooth too). The player blends around his body centre in his current yaw: the camera
// follows that centre and the yaw follows the mouse, the pose must not lag behind.
void Game::blendSceneObjectPose(SceneObject *so, GameObject *o, int frameYaw, int polyKey) {
	++_blendStatMeshes;
	if (o->blendTick != _ticks || o->blendPolyKey != polyKey) {
		return;
	}
	const uint8_t *p_form3d = _res.getData(kResType_F3D, o->blendF3dKey, "FORM3D");
	const uint8_t *p_vertices = _res.getData(kResType_F3D, o->blendF3dKey, "F3DDATA");
	const int count = so->verticesCount;
	if (!p_form3d || !p_vertices || READ_LE_UINT16(p_form3d + 18) != count || count <= 0) {
		return;
	}
	if (_blendVertexPoolUsed + count > kBlendVertexPoolSize) {
		return;
	}
	static const float kAngle = 2 * M_PI / 1024;
	static const float kPos = 1.f / (1 << kPosShift);
	const float t = _interFrameT / 256.f;
	Vertex *dst = &_blendVertexPool[_blendVertexPoolUsed];
	if (o->objKey == _varsTable[kVarPlayerObject]) {
		// pose only, in the frame of the current mesh: the previous frame turned by the
		// difference of the frame yaw offsets, both centred on their body centre
		const float a = (o->blendFrameYaw - frameYaw) * kAngle;
		float cxA = 0, czA = 0, cxB = 0, czB = 0;
		for (int i = 0; i < count; ++i) {
			const Vertex vA = READ_VERTEX32(p_vertices + i * 4);
			const Vertex vB = READ_VERTEX32(so->verticesData + i * 4);
			float x, z;
			rotateMeshPoint(a, vA.x, vA.z, &x, &z);
			cxA += x; czA += z;
			cxB += vB.x; czB += vB.z;
		}
		cxA /= count; czA /= count; cxB /= count; czB /= count;
		for (int i = 0; i < count; ++i) {
			const Vertex vA = READ_VERTEX32(p_vertices + i * 4);
			const Vertex vB = READ_VERTEX32(so->verticesData + i * 4);
			float x, z;
			rotateMeshPoint(a, vA.x, vA.z, &x, &z);
			x -= cxA; z -= czA;
			dst[i] = vB;
			dst[i].x = (int)lrintf(cxB + (x + (vB.x - cxB - x) * t));
			dst[i].z = (int)lrintf(czB + (z + (vB.z - czB - z) * t));
			dst[i].y = (int)lrintf(vA.y + (vB.y - vA.y) * t);
		}
	} else {
		// world positions of the two poses (mesh units: x, z 1/8, y 1/2 of a unit)
		const int glideX = (o->flags[1] & 0x100) ? 0 : o->glideShiftX;
		const int glideY = (o->flags[1] & 0x100) ? 0 : o->glideShiftY;
		const int glideZ = (o->flags[1] & 0x100) ? 0 : o->glideShiftZ;
		const float xA = o->blendX * kPos, yA = o->blendY * kPos, zA = o->blendZ * kPos;
		const float xB = (so->x - glideX) * kPos, yB = (so->y - glideY) * kPos, zB = (so->z - glideZ) * kPos;
		if (fabsf(xB - xA) > 32 || fabsf(zB - zA) > 32 || fabsf(yB - yA) > 64) {
			return; // teleport
		}
		const float aA = o->blendPitch * kAngle;
		const float aB = (so->pitch - o->glideShiftPitch) * kAngle;
		const float aD = so->pitch * kAngle; // drawn with
		const float xD = so->x * kPos, yD = so->y * kPos, zD = so->z * kPos;
		for (int i = 0; i < count; ++i) {
			const Vertex vA = READ_VERTEX32(p_vertices + i * 4);
			const Vertex vB = READ_VERTEX32(so->verticesData + i * 4);
			float wxA, wzA, wxB, wzB;
			rotateMeshPoint(aA, vA.x / 8.f, vA.z / 8.f, &wxA, &wzA);
			rotateMeshPoint(aB, vB.x / 8.f, vB.z / 8.f, &wxB, &wzB);
			wxA += xA; wzA += zA;
			wxB += xB; wzB += zB;
			const float wx = wxA + (wxB - wxA) * t;
			const float wz = wzA + (wzB - wzA) * t;
			const float wyA = yA + vA.y / 2.f, wyB = yB + vB.y / 2.f;
			const float wy = wyA + (wyB - wyA) * t;
			float lx, lz;
			rotateMeshPoint(-aD, wx - xD, wz - zD, &lx, &lz);
			dst[i] = vB;
			dst[i].x = (int)lrintf(lx * 8);
			dst[i].z = (int)lrintf(lz * 8);
			dst[i].y = (int)lrintf((wy - yD) * 2);
		}
	}
	so->blendVertices = dst;
	_blendVertexPoolUsed += count;
	++_blendStatBlended;
}

void Game::drawFps() {
	if (_fpsDisplay <= 0) {
		return;
	}
	char buf[16];
	snprintf(buf, sizeof(buf), "%d FPS", _fpsDisplay);
	int w, h;
	getStringRect(buf, kFontNameCart, &w, &h);
	memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
	drawString(kScreenWidth - w - 3, 2, buf, kFontNameCart, 0);
}

// Centre of the vertices of the current animation frame of the object, in world units
// relative to its anchor before the rotation (and the yaw it is drawn with)
bool Game::getPoseCentre(GameObject *o, int *cx, int *cz, int *pitch) {
	const int16_t key = getDrawnFrameKey(o);
	if (key == 0) {
		return false;
	}
	const uint8_t *p_anifram = _res.getData(kResType_ANI, key, "ANIFRAM");
	if (!p_anifram || p_anifram[2] != 9) {
		return false;
	}
	const int16_t f3dKey = READ_LE_UINT16(p_anifram);
	const uint8_t *p_form3d = _res.getData(kResType_F3D, f3dKey, "FORM3D");
	const uint8_t *p_vertices = _res.getData(kResType_F3D, f3dKey, "F3DDATA");
	if (!p_form3d || !p_vertices) {
		return false;
	}
	const int count = READ_LE_UINT16(p_form3d + 18);
	if (count <= 0) {
		return false;
	}
	int sx = 0, sz = 0;
	for (int i = 0; i < count; ++i) {
		const Vertex v = READ_VERTEX32(p_vertices + i * 4);
		sx += v.x;
		sz += v.z;
	}
	// mesh vertices are 1/8 of a world unit (see Render::beginObjectDraw)
	*cx = (sx << (kPosShift - 3)) / count;
	*cz = (sz << (kPosShift - 3)) / count;
	*pitch = (o->pitch + ((int8_t)p_anifram[3] * 16)) & 1023;
	return true;
}

// Where the body of the player is drawn (anchor + centre of the animation frame): the
// run animation moves the body away from the anchor, the camera follows the body
void Game::getPlayerBodyPos(GameObject *o, int *x, int *z) {
	int cx, cz, p;
	if (!getPoseCentre(o, &cx, &cz, &p)) {
		*x = o->xPosParent + o->xPos;
		*z = o->zPosParent + o->zPos;
		return;
	}
	const int cosy =  g_cos[p];
	const int siny = -g_sin[p];
	*x = o->xPosWorld + (int)(((int64_t)cosy * cx - (int64_t)siny * cz) >> 15);
	*z = o->zPosWorld + (int)(((int64_t)siny * cx + (int64_t)cosy * cz) >> 15);
}

void Game::setPlayerBodyDrawPos(GameObject *o, int x, int z) {
	_plyBodyDraw = true;
	_plyBodyX = x;
	_plyBodyZ = z;
}

// HUD for the render-only frames: same drawing as a game tick, without the state updates
void Game::drawHud(bool update) {
	_render->setupProjection(kProj2D);
	_render->setIgnoreDepth(true);
	if (!_params.touchMode) {
		drawInfoPanel();
	}
	displayTarget(kScreenWidth / 2, kScreenHeight / 2, update);
	if (isMouseLookActive()) {
		const int mode = isConradInShootingPos() ? (_crossTarget ? 2 : 0) : (isAimingAtInteractiveObject() ? 1 : 0);
		_render->drawCrosshair(kScreenWidth / 2, kScreenHeight / 2, mode);
	}
	drawInteractPrompts();
	drawMinimap(); // over the prompts
	drawFps();
	for (int i = 0; i < kPlayerMessagesTableSize; ++i) {
		GamePlayerMessage *msg = &_playerMessagesTable[i];
		if (msg->desc.duration > 0 && msg->visible && msg->desc.data) {
			memset(&_drawCharBuf, 0, sizeof(_drawCharBuf));
			drawString(msg->desc.xPos, msg->desc.yPos, (const char *)msg->desc.data, msg->desc.font, 0);
		}
	}
	drawAmmoWheel();
	drawHelp(); // on top of everything
}

// Mouse look runs at the display rate: between two game ticks (50ms) the scene is
// redrawn with the player's latest yaw and the camera tilt. Game logic does not run,
// the camera is orbited around the player from its position on the last tick and all
// the state touched by the drawing is restored afterwards.
bool Game::drawInterFrame(int msSinceTick) {
	if (!isMouseLookActive() || !_mouseLookCamValid || _changeLevel || _endGame || _viewportSize != 0) {
		return false;
	}
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply || !_plyPrevValid || _plyPrevKey != o_ply->objKey) {
		return false;
	}
	applyMouseLook();
	// The tick frame drew the player where the previous game tick left him (the scene
	// is drawn before the objects run), the logic then moved him. Glide from there to
	// the current position until the next tick, the camera follows the glide.
	const int t = CLIP(msSinceTick * 256 / kTickDurationMs, 0, 256);
	// the body centre glides from where it was drawn on the last tick to where the
	// current animation frame puts it (no glide for long jumps)
	int xBody, zBody;
	getPlayerBodyPos(o_ply, &xBody, &zBody);
	int xPivot = xBody, zPivot = zBody;
	if (ABS(xBody - _plyBodyPrevX) < (32 << kPosShift) && ABS(zBody - _plyBodyPrevZ) < (32 << kPosShift)) {
		xPivot = _plyBodyPrevX + (int)((int64_t)(xBody - _plyBodyPrevX) * t >> 8);
		zPivot = _plyBodyPrevZ + (int)((int64_t)(zBody - _plyBodyPrevZ) * t >> 8);
	}
	const int xBodyTick = _plyBodyX, zBodyTick = _plyBodyZ;
	setPlayerBodyDrawPos(o_ply, xPivot, zPivot);

	_yRotObserver = (-getAimYaw(o_ply) - _debugCamYaw) & 1023; // _debugCamYaw: headless tests only
	placeShoulderCamera(xPivot, zPivot);
	updateObserverSinCos();
	const int dz = (_zTransform * _mainCam.focal) << kPosShift;
	_render->setCameraPos(_xPosObserver, _yPosObserver, _zPosObserver + dz, kPosShift);
	_render->setCameraPitch(_yRotObserver);
	_render->setCameraTilt(_mouseLookTilt);
	_render->setCenteredProjection(true);

	++_rayCastCounter;
	redrawSceneGroundWalls();
	// the objects seen glide too (the raycast above listed them), the player included
	GameObject *glided[kObjectsDrawListSize + 1];
	int glidedSaved[(kObjectsDrawListSize + 1) * 4];
	const int glidedCount = glideDrawnObjects(t, glided, glidedSaved, kObjectsDrawListSize + 1);
	_interFrameT = t;
	_blendStatBlended = _blendStatMeshes = 0;
	addObjectsToScene();
	drawInteractableMarkers();
	if (_mouseLookInset) {
		drawForcedViewInset();
	}
	_interFrameT = -1;
	restoreGlidedObjects(glided, glidedSaved, glidedCount); // back to the game positions
	_plyBodyX = xBodyTick; // the next tick glides from what the tick frame drew
	_plyBodyZ = zBodyTick;
	clearObjectsDrawList();
	restoreGameCamera(); // back to the camera of the last game tick
	drawHud(false);
	// the viewpoint (set while adding the objects) keeps the player's latest position
	// and yaw, so the next tick places the camera from the yaw the player now has
	return true;
}

bool Game::testInputKeyMask(int num, int dir, int button, int index) const {
	GameInput *inp = &_inputsTable[index];
	if (num == 0) {
		return (((inp->sysmask >> 4) & dir) == dir) && ((inp->sysmask & button) == button);
	} else if (num == 1) {
		return (((inp->sysmask >> 12) & dir) == dir) && (((inp->sysmask >> 8) & button) == button);
	}
	return false;
}

bool Game::testInputKeyMaskEq(int num, int dir, int button, int index) const {
	const uint32_t mask = (dir << 4) | button;
	GameInput *inp = &_inputsTable[index];
	if (num == 0) {
		return (inp->sysmask & 255) == mask;
	} else if (num == 1) {
		return ((inp->sysmask >> 8) & 255) == mask;
	}
	return false;
}

bool Game::testInputKeyMaskPrev(int num, int dir, int button, int index) const {
	GameInput *inp = &_inputsTable[index];
	if (num == 0) {
		return (((inp->sysmaskPrev >> 4) & dir) == dir) && ((inp->sysmaskPrev & button) == button);
	} else if (num == 1) {
		return (((inp->sysmaskPrev >> 12) & dir) == dir) && (((inp->sysmaskPrev >> 8) & button) == button);
	}
	return false;
}

void Game::updateInputKeyMask(int inputIndex) {
	_inputsTable[inputIndex].keymaskPrev = _inputsTable[inputIndex].keymask;

	uint32_t keymaskToggle = _inputsTable[inputIndex].keymaskToggle;
	uint32_t keymask = 0;
	const int num0 = 0;
	const int num1 = 1;

	if (testInputKeyMask(num0, 2, 0, inputIndex)) {
		keymask |= 0x1000000;
	}
	if (testInputKeyMask(num0, 1, 0, inputIndex)) {
		keymask |= 0x2000000;
	}
	if (testInputKeyMask(num0, 8, 0, inputIndex)) {
		keymask |= 0x8000000;
	}
	if (testInputKeyMask(num0, 4, 0, inputIndex)) {
		keymask |= 0x10000000;
	}
	if (testInputKeyMask(num0, 0, 1, inputIndex)) {
		keymask |= 0x4000000;
	}
	if (testInputKeyMask(num0, 0, 2, inputIndex)) {
		keymask |= 0x20000000;
	}
	if (inp.footStepKey) {
		keymask |= 1;
	}
	if (testInputKeyMaskEq(num0, 8, 2, inputIndex) || testInputKeyMaskEq(num0, 8 | 2, 2, inputIndex) || testInputKeyMaskEq(num0, 8 | 1, 2, inputIndex)) {
		keymask |= 2;
	}
	if (testInputKeyMask(num0, 2, 0, inputIndex)) {
		keymask |= 0x40;
	}
	if (testInputKeyMask(num0, 1, 0, inputIndex)) {
		keymask |= 0x20;
	}
	if (_inputKeyJump) {
		keymask |= 8;
	}
	if (testInputKeyMaskEq(num0, 8, 0, inputIndex) || testInputKeyMaskEq(num0, 8 | 2, 0, inputIndex) || testInputKeyMaskEq(num0, 8 | 1, 0, inputIndex)) {
		keymask |= 4;
	}
	if (testInputKeyMask(num0, 4, 0, inputIndex)) {
		keymask |= 0x10;
	}
	if (testInputKeyMask(num0, 4, 2, inputIndex)) {
		keymask |= 0x800000;
	}
	if (inp.backStepKey) {
		keymask |= 0x400;
	}
	if (!testInputKeyMaskPrev(num0, 0, 8, inputIndex) && testInputKeyMask(num0, 0, 8, inputIndex)) {
		keymask |= 0x200;
	}
	if (testInputKeyMask(0, 0, 8, inputIndex)) {
		keymask |= 0x40000000;
	}
	if (testInputKeyMask(num0, 0, 8, inputIndex) && _objectsPtrTable[kObjPtrProj] && _objectsPtrTable[kObjPtrProj]->customData[0] > 0) {
		keymask |= 0x80000;
	}
	if (testInputKeyMask(num0, 0, 1, inputIndex)) {
		keymask |= 0x80;
	} else if ((_inputsTable[inputIndex].keymaskPrev & 0x80) == 0x80) {
		keymaskToggle &= ~0x80;
	}
	if (testInputKeyMask(num1, 2, 0, inputIndex)) {
		keymask |= 0x4000;
	}
	if (testInputKeyMask(num1, 1, 0, inputIndex)) {
		keymask |= 0x8000;
	}
	if (testInputKeyMask(num1, 4, 0, inputIndex)) {
		keymask |= 0x10000;
	}
	if (testInputKeyMask(num1, 8, 0, inputIndex)) {
		keymask |= 0x20000;
	}
	if (_cameraDefaultDist) {
		keymask |= 0x40000;
	}
	if (testInputKeyMask(num0, 0, 4, inputIndex)) {
		keymask |= 0x100000;
	}
	if (_inputKeyAction) {
		keymask |= 0x800;
	}
	if (_inputKeyUse) {
		keymask |= 0x80000000;
	}
	if (!testInputKeyMask(num0, 8, 0, inputIndex)) {
		if (testInputKeyMask(num0, 1, 2, inputIndex)) {
			keymask |= 0x200000;
		}
		if (testInputKeyMask(num0, 2, 2, inputIndex)) {
			keymask |= 0x400000;
		}
	}

	_inputsTable[inputIndex].keymask = keymask;
	_inputsTable[inputIndex].keymaskToggle = keymaskToggle;
}

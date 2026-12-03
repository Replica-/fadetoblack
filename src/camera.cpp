/*
 * Fade To Black engine rewrite
 * Copyright (C) 2006-2012 Gregory Montoir (cyx@users.sourceforge.net)
 */

#include "trigo.h"
#include "game.h"
#include "render.h"

void Game::updateObserverSinCos() {
	_yRotObserver &= 1023;
	_yInvRotObserver = (-_yRotObserver) & 1023;
	_yCosObserver = g_cos[_yRotObserver] * 2;
	_ySinObserver = g_sin[_yRotObserver] * 2;
	_yInvCosObserver = g_cos[_yInvRotObserver] * 2;
	_yInvSinObserver = g_sin[_yInvRotObserver] * 2;
}

void Game::rotateObserver(int ix, int iz, int *rx, int *rz) {
	const int xPos = (ix - _xPosObserver) >> 15;
	const int zPos = (iz - _zPosObserver) >> 15;
	const int rRot = -_yInvCosObserver * xPos - _yInvSinObserver * zPos;
	const int zRot =  _yInvSinObserver * xPos + _yInvCosObserver * zPos;
	*rx = rRot >> 18;
	*rz = zRot;
}

int Game::getClosestAngle(int a, int x, int z, int l, int r, int fl) {
	int x1, z1;
	if (fl == 0) {
		rotateObserver(x, z, &x1, &z1);
	} else {
		const int angle = a;
		int counter = 0;
		do {
			rotateObserver(x, z, &x1, &z1);
			if (z1 < 0) {
				a += 512;
			} else {
				if (x1 > 0) {
					a += 4;
				} else {
					a -= 4;
				}
			}
			_yRotObserver = a & 1023;
			_yCosObserver = g_cos[_yRotObserver] * 2;
			_ySinObserver = g_sin[_yRotObserver] * 2;
			_yInvSinObserver = -_ySinObserver;
			_yInvCosObserver =  _yCosObserver;
			++counter;
		} while (ABS(x1) > 4 && counter < 8);
		if (counter == 8) {
			warning("getClosestAngle() too many iterations for x1 %d angle %d,%d", x1, angle, a);
		}
	}
	a += x1;
	a &= 1023;
	l &= 1023;
	r &= 1023;
	if (l >= r) {
		if (a > l) {
			a = l;
		} else if (a < r) {
			a = r;
		}
	} else {
		if (a <= 512) {
			if (a > l) {
				a = l;
			}
		} else {
			if (a < r) {
				a = r;
			}
		}
	}
	return a;
}

void Game::setCameraPos(int xPos, int zPos) {
	int fl = 0;
	CellMap *cm = getCellMapShr19(xPos, zPos);
	if ((_currentCamera != cm->camera && _currentCamera != cm->camera2) || _prevCameraState != 4) {
		_prevCameraState = 4;
		_currentCamera = cm->camera;
		fl = 1;
	} else {
		_currentCamera = (_currentCamera == 255) ? 0 : _currentCamera;
	}
	const CameraPosMap *camera = &_sceneCameraPosTable[_currentCamera];
	_xPosObserver = camera->x;
	_zPosObserver = camera->z;
	if (fl == 1) {
		_yRotObserver = camera->ry;
	}
	_yRotObserver = getClosestAngle(_yRotObserver, xPos, zPos, camera->l_ry, camera->r_ry, fl);
}

void Game::getFixedCameraPos(int xPos, int zPos, int *xPosCam, int *zPosCam, int *yRotCam) {
	const CellMap *cm = getCellMapShr19(xPos, zPos);
	switch (_cameraNum) {
	case 1:
		_currentCamera = cm->camera;
		_cameraNum = 0;
		break;
	case 2:
		_currentCamera = cm->camera2;
		_cameraNum = 0;
		break;
	default:
		_currentCamera = cm->camera;
		break;
	}
	if (_currentCamera == 255 || (cm->camera != _currentCamera && cm->camera2 != _currentCamera)) {
		_currentCamera = cm->camera;
	}
	if (_currentCamera == 255) {
		_currentCamera = 0;
	}
	*xPosCam = _sceneCameraPosTable[_currentCamera].x;
	*zPosCam = _sceneCameraPosTable[_currentCamera].z;
	*yRotCam = _sceneCameraPosTable[_currentCamera].ry;
}

bool Game::setCameraObject(GameObject *o, int16_t *cameraObjKey) {
	*cameraObjKey = 0;
	for (int i = 0; i < kSceneObjectsTableSize; ++i) {
		if (_sceneObjectsTable[i].o == o) {
			*cameraObjKey = i;
			break;
		}
	}
	if (o->flags[1] & 0x84) {
		return false;
	}
	for (GameObject *o_tmp = o; o_tmp != _objectsPtrTable[kObjPtrWorld]; o_tmp = o_tmp->o_parent) {
		const int state = (o_tmp->state == 1 || o_tmp->state == 3);
		if (!state) {
			return false;
		}
	}
	const int prevCameraDefaultDist = _cameraDefaultDist;
	GameObject *o_camera = getObjectByKey(_cameraViewKey);
	if ((o_camera->flags[1] & 0x10000) != 0 && o_camera->customData[11] < _inputsCount) {
		//
	}
	_cameraViewKey = o->objKey;
	_xPosViewpoint = _x0PosViewpoint = o->xPosParent + o->xPos;
	_yPosViewpoint = _y0PosViewpoint = o->yPosParent + o->yPos;
	_zPosViewpoint = _z0PosViewpoint = o->zPosParent + o->zPos;
	_yRotViewpoint = o->pitch;
	_varsTable[31] = _cameraViewKey;
	if ((o->flags[1] & 0x10000) != 0 && o->customData[11] < _inputsCount) {
		//
	}
	_animDx = 0;
	_animDz = 0;
	if (_cameraDefaultDist != prevCameraDefaultDist) {
		_cameraDefaultDist = !_cameraDefaultDist;
		fixCamera();
	}
	return true;
}

void Game::fixCamera() {
	GameObject *o = getObjectByKey(_cameraViewKey);
	if ((_cameraViewKey == _objectsPtrTable[kObjPtrConrad]->objKey) || (o && o->specialData[1][21] == 2 && o->specialData[1][22] == 0x8000000)) {
		if (_cameraDefaultDist) {
			_cameraDeltaRotY = _cameraDeltaRotYValue2;
			_cameraDistValue = _cameraDistValue2;
			_yPosObserverValue = _yPosObserverValue2;
			_cameraDistTicks = 1;
			_yPosObserverTicks = 1;
			_cameraDeltaRotYTicks = 1;
			if (!isConradInShootingPos()) {
				_cameraDistValue = (16 * 2) << 15;
				_focalDistance = 0;
				_yPosObserverValue = _yPosObserver = 0;
			}
		} else {
			_cameraDeltaRotYValue2 = _cameraDeltaRotY;
			_cameraDistValue2 = _cameraDistValue;
			_yPosObserverValue2 = _yPosObserverValue;
			_cameraDistTicks = 2;
			_yPosObserverTicks = 2;
			_cameraDeltaRotYTicks = 2;
		}
		_cameraDistInitDone = true;
		_cameraDefaultDist = !_cameraDefaultDist;
		_cameraFixDist = _cameraDefaultDist;
		_yRotObserverPrev2 = _yRotObserverPrev = _yRotObserver;
	}
}

void Game::updateSceneCameraPos() {
	CollisionSlot2 slots2[65];
	int deltaPitch;
	int direction;
	int camsiny, camcosy;

	GameObject *o_cam = getObjectByKey(_cameraViewKey);
	GameObject *o_inp = getObjectByKey(_varsTable[kVarPlayerObject]);
	int input = getCurrentInput();

	const bool flag = o_inp != 0 && o_inp->specialData[1][21] == 2 && o_inp->specialData[1][22] == 0x8000000;
	// Mouse look: the game camera is the main view only where the over the shoulder
	// camera is not used (see below), it then follows the mouse rigidly. Elsewhere it
	// only shows in the inset (forced views) and moves as in the original game.
	const bool rigidGameCam = isMouseLookActive() && (flag || _level == 6 || _level == 12);

	if (_yRotObserverPrev != _yRotObserver) {
		_yRotObserverPrev2 = _yRotObserverPrev;
	}
	if (_cameraState == 2) {
		_yPosObserverValue = _yPosObserver = 0;
	} else if (_cameraState == 0 && !_cameraDefaultDist) {
		if (!flag && _level != 6 && !isConradInShootingPos()) {
			_cameraDistValue = _cameraDist = (16 * 2) << 15;
			_focalDistance = 0;
			_yPosObserverValue = _yPosObserver = -1;
			_yPosObserverPrev = 0;
		}
	}
	if (_cameraState == 0 && _cameraDefaultDist) {
		_xPosObserverPrev = _xPosObserver;
		_yPosObserverPrev = _yPosObserver;
		_zPosObserverPrev = _zPosObserver;
		_yRotObserverPrev = _yRotObserver;
		if (_cameraState == 0) {
			if (isConradInShootingPos() && isInputKeyDown(16384, input)) {
				int angle = (-o_cam->pitch) & 1023;
				const int y2CosTemp =  g_cos[angle & 1023];
				const int y2SinTemp = -g_sin[angle & 1023];
				angle = (-o_cam->pitch + 256) & 1023;
				const int y1CosTemp =  g_cos[angle & 1023];
				const int y1SinTemp = -g_sin[angle & 1023];
				int xTmp = _xPosViewpoint + fixedMul(y1SinTemp, 16 << 15, 15) + fixedMul(y2SinTemp, 6 << 15, 15);
				int zTmp = _zPosViewpoint + fixedMul(y1CosTemp, 16 << 15, 15) + fixedMul(y2CosTemp, 6 << 15, 15);
				_yRotObserver = angle;
				camcosy = y1CosTemp;
				camsiny = y1SinTemp;
				const CellMap *cell = getCellMapShr19(xTmp, zTmp);
				if (cell->type == 0) {
					_xPosObserver = xTmp;
					_zPosObserver = zTmp;
				} else {
					_xPosObserver = xTmp - fixedMul(y2SinTemp, 6 << 15, 15);
					_zPosObserver = zTmp - fixedMul(y2CosTemp, 6 << 15, 15);
				}
				return;
			}
			if (isConradInShootingPos() && isInputKeyDown(32768, input)) {
				int angle = (-o_cam->pitch) & 1023;
				const int y2CosTemp =  g_cos[angle & 1023];
				const int y2SinTemp = -g_sin[angle & 1023];
				angle = (-o_cam->pitch - 256) & 1023;
				const int y1CosTemp =  g_cos[angle & 1023];
				const int y1SinTemp = -g_sin[angle & 1023];
				int xTmp = _xPosViewpoint + fixedMul(y1SinTemp, 16 << 15, 15) + fixedMul(y2SinTemp, 6 << 15, 15);
				int zTmp = _zPosViewpoint + fixedMul(y1CosTemp, 16 << 15, 15) + fixedMul(y2CosTemp, 6 << 15, 15);
				_yRotObserver = angle;
				camcosy = y1CosTemp;
				camsiny = y1SinTemp;
				const CellMap *cell = getCellMapShr19(xTmp, zTmp);
				if (cell->type == 0) {
					_xPosObserver = xTmp;
					_zPosObserver = zTmp;
				} else {
					_xPosObserver = xTmp - fixedMul(y2SinTemp, 6 << 15, 15);
					_zPosObserver = zTmp - fixedMul(y2CosTemp, 6 << 15, 15);
				}
				return;
			}
			if (isConradInShootingPos() && isInputKeyDown(65536, input)) {
				_yRotObserver = (-o_cam->pitch - 512) & 1023;
				camcosy =  g_cos[_yRotObserver & 1023];
				camsiny = -g_sin[_yRotObserver & 1023];
				_xPosObserver = _xPosViewpoint + fixedMul(camsiny, 16 << 15, 15);
				_zPosObserver = _zPosViewpoint + fixedMul(camcosy, 16 << 15, 15);
				return;
			}
			if (isConradInShootingPos() && isInputKeyDown(131072, input)) {
				_yRotObserver = (-o_cam->pitch) & 1023;
				camcosy =  g_cos[_yRotObserver & 1023];
				camsiny = -g_sin[_yRotObserver & 1023];
				_xPosObserver = _xPosViewpoint + fixedMul(camsiny, 16 << 15, 15);
				_zPosObserver = _zPosViewpoint + fixedMul(camcosy, 16 << 15, 15);
				return;
			}
		}
		if (_cameraState >= 6) {
			_cameraState = 0;
		}
		int _yRotObserver_dest = -_yRotViewpoint + _cameraDeltaRotY;
		_yRotObserver_dest &= 1023;
		if (_cameraDistInitDone || rigidGameCam) {
			_yRotObserver = _yRotObserver_dest;
		} else {
			deltaPitch = getAngleDiff(_yRotObserver_dest, _yRotObserver) / _cameraDeltaRotYTicks;
			if (ABS(deltaPitch) < 4) {
				deltaPitch = 0;
			}
			_yRotObserver += deltaPitch;
			_yRotObserver &= 1023;
		}
		int _cameraDist_max;
		if (!flag && _level != 6) {
			_cameraDist_max = (32 + 16) << 15;
			_cameraDistTicks = 15;
		} else {
			_cameraDist_max = 16 << 15;
			_cameraDistTicks = 8;
		}
		_cameraDistValue = updateCameraDist(_xPosViewpoint, _zPosViewpoint, (-_yRotObserver + 512) & 1023, _cameraDist_max) - ((16 - 1) << 15);
		if (_cameraDistInitDone) {
			_cameraDist = _cameraDistValue;
		} else {
			if (_cameraDistValue > _cameraDist) {
				if (ABS(_cameraDistValue - _cameraDist) >> 12 < _cameraDistTicks) {
					_cameraDist = _cameraDistValue;
				} else {
					_cameraDist += (_cameraDistValue - _cameraDist) / _cameraDistTicks;
				}
			} else {
				_cameraDist = _cameraDistValue;
			}
		}
		int decal_y;
		if (flag) {
			decal_y = 0;
		} else if (_level == 6) {
			decal_y = 8;
		} else if (_varsTable[9] == 8 || _varsTable[9] == 7) {
			decal_y = 29;
		} else if (_varsTable[9] == 1) {
			decal_y = 21;
		} else {
			decal_y = 20;
		}
		if (!flag && _level != 6) {
			if (_cameraDist > ((kWallWidth * 2) << 15)) {
				_cameraDist = ((kWallWidth * 2) << 15);
			}
			const int tmp = fixedDiv(decal_y << 15, 15, (kWallWidth * 2) << 15);
			_yPosObserverValue = fixedMul(tmp, _cameraDist, 15) - (decal_y << 15);
		} else {
			_yPosObserverValue -= (decal_y << 15);
			if ((_yPosObserverValue >> 15) < -60) {
				_yPosObserverValue = -(60 << 15);
				_cameraDistInitDone = true;
			}
		}
		if (_cameraDistInitDone) {
			_yPosObserver = _yPosObserverValue;
			_observerColMask = getCollidingHorizontalMask(-_yPosObserver - (64 << 15), 1, 1);
		} else if (_yPosObserver != _yPosObserverValue) {
			if (ABS(_yPosObserverValue - _yPosObserver) >> 5 < _yPosObserverTicks) {
				_yPosObserver = _yPosObserverValue;
			} else {
				_yPosObserver += (_yPosObserverValue - _yPosObserver) / _yPosObserverTicks;
			}
			_observerColMask = getCollidingHorizontalMask (-_yPosObserver - (64 << 15), 1, 1);
		}
		if (!flag && _level != 6 && _cameraDist < -(12 << 15)) {
			_cameraDist = -(12 << 15);
		}
		camcosy =  g_cos[_yRotObserver & 1023];
		camsiny = -g_sin[_yRotObserver & 1023];
		_xPosObserver = _xPosViewpoint - fixedMul(camsiny, _cameraDist, 15);
		_zPosObserver = _zPosViewpoint - fixedMul(camcosy, _cameraDist, 15);
		_cameraDistInitDone = false;
		if (!rigidGameCam) {
			_xPosObserver = (_xPosObserver + _xPosObserverPrev) / 2;
			_zPosObserver = (_zPosObserver + _zPosObserverPrev) / 2;
		}
	} else {
		_cameraDistInitDone = true;
		_xPosObserverPrev = _xPosObserver;
		_yPosObserverPrev = _yPosObserver;
		_zPosObserverPrev = _zPosObserver;
		_yRotObserverPrev = _yRotObserver;
		if (!_cameraDefaultDist && _yPosObserver != _yPosObserverValue) {
			if (ABS(_yPosObserverValue - _yPosObserver) >> 5 < _yPosObserverTicks) {
				_yPosObserver = _yPosObserverValue;
			} else {
				_yPosObserver += (_yPosObserverValue - _yPosObserver) / _yPosObserverTicks;
			}
			_observerColMask = getCollidingHorizontalMask (-_yPosObserver - (64 << 15), 1, 1);
		}
		if (!_cameraDefaultDist && isInputKeyDown(16384, input)) {
			int angle = (-o_cam->pitch) & 1023;
			const int y2CosTemp =  g_cos[angle & 1023];
			const int y2SinTemp = -g_sin[angle & 1023];
			angle = (-o_cam->pitch + 256) & 1023;
			const int y1CosTemp =  g_cos[angle & 1023];
			const int y1SinTemp = -g_sin[angle & 1023];
			int xTmp = _xPosViewpoint + fixedMul(y1SinTemp, 16 << 15, 15) + fixedMul(y2SinTemp, 6 << 15, 15);
			int zTmp = _zPosViewpoint + fixedMul(y1CosTemp, 16 << 15, 15) + fixedMul(y2CosTemp, 6 << 15, 15);
			_yRotObserver = angle;
			camcosy = y1CosTemp;
			camsiny = y1SinTemp;
			const CellMap *cell = getCellMapShr19(xTmp, zTmp);
			if (cell->type == 0) {
				_xPosObserver = xTmp;
				_zPosObserver = zTmp;
			} else {
				_xPosObserver = xTmp - fixedMul(y2SinTemp, 6 << 15, 15);
				_zPosObserver = zTmp - fixedMul(y2CosTemp, 6 << 15, 15);
			}
			_yRotObserverPrev2 = _yRotObserver - 1;
			return;
		}
		if (!_cameraDefaultDist && isInputKeyDown(32768, input)) {
			int angle = (-o_cam->pitch) & 1023;
			const int y2CosTemp =  g_cos[angle & 1023];
			const int y2SinTemp = -g_sin[angle & 1023];
			angle = (-o_cam->pitch - 256) & 1023;
			const int y1CosTemp =  g_cos[angle & 1023];
			const int y1SinTemp = -g_sin[angle & 1023];
			int xTmp = _xPosViewpoint + fixedMul(y1SinTemp, 16 << 15, 15) + fixedMul(y2SinTemp, 6 << 15, 15);
			int zTmp = _zPosViewpoint + fixedMul(y1CosTemp, 16 << 15, 15) + fixedMul(y2CosTemp, 6 << 15, 15);
			_yRotObserver = angle;
			camcosy = y1CosTemp;
			camsiny = y1SinTemp;
			const CellMap *cell = getCellMapShr19(xTmp, zTmp);
			if (cell->type == 0) {
				_xPosObserver = xTmp;
				_zPosObserver = zTmp;
			} else {
				_xPosObserver = xTmp - fixedMul(y2SinTemp, 6 << 15, 15);
				_zPosObserver = zTmp - fixedMul(y2CosTemp, 6 << 15, 15);
			}
			_yRotObserverPrev2 = _yRotObserver - 1;
			return;
		}
		if (!_cameraDefaultDist && isInputKeyDown(65536, input)) {
			_yRotObserver = (-o_cam->pitch - 512) & 1023;
			camcosy =  g_cos[_yRotObserver & 1023];
			camsiny = -g_sin[_yRotObserver & 1023];
			_xPosObserver = _xPosViewpoint + fixedMul(camsiny, 16 << 15, 15);
			_zPosObserver = _zPosViewpoint + fixedMul(camcosy, 16 << 15, 15);
			_yRotObserverPrev2 = _yRotObserver - 1;
			return;
		}
		if (!_cameraDefaultDist && isInputKeyDown(131072, input)) {
			_yRotObserver = (-o_cam->pitch) & 1023;
			camcosy =  g_cos[_yRotObserver & 1023];
			camsiny = -g_sin[_yRotObserver & 1023];
			_xPosObserver = _xPosViewpoint + fixedMul(camsiny, 16 << 15, 15);
			_zPosObserver = _zPosViewpoint + fixedMul(camcosy, 16 << 15, 15);
			_yRotObserverPrev2 = _yRotObserver - 1;
			return;
		}
		if (_cameraState >= 6) {
			_cameraState = 0;
		}
		if (_cameraDistValue != _cameraDist) {
			if ((ABS(_cameraDistValue - _cameraDist) >> 5) < _cameraDistTicks) {
				_cameraDist = _cameraDistValue;
			} else {
				_cameraDist += (_cameraDistValue - _cameraDist) / _cameraDistTicks;
			}
		}
		switch (_cameraState) {
		case 0:
			if (_level == 12) {
				_xPosObserver = _xPosViewpoint - fixedMul(-g_sin[_yRotViewpoint & 1023], _cameraDist, 15);
				_zPosObserver = _zPosViewpoint - fixedMul( g_cos[_yRotViewpoint & 1023], _cameraDist, 15);
				_yRotObserver = 0;
				direction = 1;
			} else {
				direction = getCameraAngle(_xPosViewpoint, _zPosViewpoint, -_yRotViewpoint + _cameraDeltaRotY, &_xPosObserver, &_zPosObserver, &_yRotObserver);
			}
			if (_yPosObserver != _yPosObserverValue) {
				if (ABS(_yPosObserverValue - _yPosObserver) >> 5 < _yPosObserverTicks) {
					_yPosObserver = _yPosObserverValue;
				} else {
					_yPosObserver += (_yPosObserverValue - _yPosObserver) / _yPosObserverTicks;
				}
				_observerColMask = getCollidingHorizontalMask (-_yPosObserver - (64 << 15), 1, 1);
			}
			_yRotObserver &= 1023;
			_pitchObserverCamera &= 1023;
			switch (direction) {
			case 0:
				setCameraPos(_xPosViewpoint, _zPosViewpoint);
				_pitchObserverCamera = _yRotObserver;
				break;
			case 1:
			case 2:
				if (_pitchObserverCamera == _yRotObserver) {
					break;
				}
				deltaPitch = getAngleDiff(_yRotObserver, _pitchObserverCamera) / (rigidGameCam ? 1 : _cameraDeltaRotYTicks);
				if (ABS(deltaPitch) < 4) {
					deltaPitch = 0;
				}
				_pitchObserverCamera += deltaPitch;
				_pitchObserverCamera &= 1023;
				slots2[0].box = -1;
				if (testCameraPos(_xPosViewpoint, _zPosViewpoint, _pitchObserverCamera, &_xPosObserver, &_zPosObserver, slots2)) {
					_yRotObserver = _pitchObserverCamera;
				}
				_pitchObserverCamera = _yRotObserver;
				break;
			}
			break;
		case 1:
			_yRotObserver = (-_sceneObjectsTable[_cameraViewObj].pitch + _cameraDeltaRotY) & 1023;
			_yCosObserver =  g_cos[_yRotObserver];
			_ySinObserver = -g_sin[_yRotObserver];
			_xPosObserver = _xPosViewpoint;
			_zPosObserver = _zPosViewpoint;
			_xPosObserver -= _ySinObserver * (_cameraDist >> 15);
			_zPosObserver -= _yCosObserver * (_cameraDist >> 15);
			break;
		case 2:
			_x0PosViewpoint = _xPosViewpoint = o_cam->xPos;
			_y0PosViewpoint = _yPosViewpoint = o_cam->yPos;
			_z0PosViewpoint = _zPosViewpoint = o_cam->zPos;
			_yRotViewpoint = o_cam->pitch;
			_cameraDist = _cameraDistValue;
			_fixedViewpoint = 1;
			deltaPitch = 0;
			getFixedCameraPos(_xPosViewpoint, _zPosViewpoint, &_xPosObserver, &_zPosObserver, &_yRotObserver);
			_xPosObserverPrev = _xPosObserver;
			_yPosObserverPrev = _yPosObserver;
			_zPosObserverPrev = _zPosObserver;
			_yRotObserverPrev = _yRotObserver;
			_yRotViewpoint = _yRotObserver;
			break;
		case 3:
			_yRotObserver = _sceneCameraPosTable[_currentCamera].ry;
			_xPosObserver = _sceneCameraPosTable[_currentCamera].x;
			_zPosObserver = _sceneCameraPosTable[_currentCamera].z;
			break;
		case 4:
			setCameraPos(_xPosViewpoint, _zPosViewpoint);
			break;
		case 5:
			_yRotObserver = (-_sceneObjectsTable[_cameraViewObj].pitch + _cameraDeltaRotY) & 1023;
			_yCosObserver =  g_cos[_yRotObserver];
			_ySinObserver = -g_sin[_yRotObserver];
			_xPosObserver = _xPosViewpoint;
			_zPosObserver = _zPosViewpoint;
			_xPosObserver -= _ySinObserver * (_cameraDist >> 15);
			_zPosObserver -= _yCosObserver * (_cameraDist >> 15);
			break;
		}
	}
	// Mouse look: the main view always uses the over the shoulder camera. When the game
	// forces a camera (fixed camera, or looking at another object), that view is kept in
	// _gameCam and drawn as an inset, see drawForcedViewInset(). _gameCam is restored
	// into the observer after drawing so the game logic still sees its own camera.
	_mouseLookOverride = false;
	_mouseLookInset = false;
	if (isMouseLookActive() && !flag && _level != 6 && _level != 12) {
		GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
		if (o_ply && (o_ply->flags[1] & 0x10000) != 0) {
			_gameCam.x = _xPosObserver;
			_gameCam.y = _yPosObserver;
			_gameCam.z = _zPosObserver;
			_gameCam.ry = _yRotObserver;
			_gameCam.focal = _focalDistance;
			_mouseLookInset = (_cameraState != 0 || o_cam != o_ply || _fixedViewpoint);
			int xPly, zPly;
			getPlayerBodyPos(o_ply, &xPly, &zPly);
			setPlayerBodyDrawPos(o_ply, xPly, zPly);
			_yRotObserver = (-getAimYaw(o_ply) - _debugCamYaw) & 1023; // _debugCamYaw: headless tests only
			placeShoulderCamera(xPly, zPly);
			_mainCam.x = _xPosObserver;
			_mainCam.y = _yPosObserver;
			_mainCam.z = _zPosObserver;
			_mainCam.ry = _yRotObserver;
			_mainCam.focal = _focalDistance;
			_mainCamPivotX = xPly;
			_mainCamPivotZ = zPly;
			_mouseLookCamPitch = getAimYaw(o_ply); // reference for drawInterFrame
			_mouseLookOverride = true;
		}
	}
	_mouseLookCamValid = _mouseLookOverride;
	_render->setCenteredProjection(_mouseLookOverride);
	const int dx = 0;
	const int dz = (_zTransform * _focalDistance) << kPosShift;
	_render->setCameraPos(_xPosObserver + dx, _yPosObserver, _zPosObserver + dz, kPosShift);
	_render->setCameraPitch(_yRotObserver & 1023);
	_render->setCameraTilt(isMouseLookActive() ? _mouseLookTilt : 0);
}

void Game::restoreGameCamera() {
	if (_mouseLookOverride) {
		_xPosObserver = _gameCam.x;
		_yPosObserver = _gameCam.y;
		_zPosObserver = _gameCam.z;
		_yRotObserver = _gameCam.ry;
		_focalDistance = _gameCam.focal;
		updateObserverSinCos();
	}
}

// Draw the camera the game forced (fixed camera, cinematic object camera) as a small
// view in the top right corner, the main view stays on the player.
void Game::drawForcedViewInset() {
	GameObject *mainDrawList[kObjectsDrawListSize];
	const int mainDrawCount = _objectsDrawCount;
	memcpy(mainDrawList, _objectsDrawList, mainDrawCount * sizeof(GameObject *));
	_objectsDrawCount = 0;

	_xPosObserver = _gameCam.x;
	_yPosObserver = _gameCam.y;
	_zPosObserver = _gameCam.z;
	_yRotObserver = _gameCam.ry;
	updateObserverSinCos();
	const int dz = (_zTransform * _gameCam.focal) << kPosShift;
	_render->setCameraPos(_xPosObserver, _yPosObserver, _zPosObserver + dz, kPosShift);
	_render->setCameraPitch(_yRotObserver & 1023);
	_render->setCameraTilt(0);
	_render->setCenteredProjection(false);
	const bool clipActive = _camClipActive;
	_camClipActive = false; // the game camera: no cut away, rays from its own position
	_drawingInset = true;   // drawn as in the original game: no ceiling (see redrawSceneGridCell)
	_render->beginInset();
	++_rayCastCounter;
	redrawSceneGroundWalls();
	addObjectsToScene();
	_render->endInset();
	_drawingInset = false;
	_render->setCenteredProjection(true);
	_camClipActive = clipActive;

	// objects seen by either view are in the draw list (clearObjectsDrawList resets them)
	for (int i = 0; i < mainDrawCount; ++i) {
		bool found = false;
		for (int j = 0; j < _objectsDrawCount && !found; ++j) {
			found = (_objectsDrawList[j] == mainDrawList[i]);
		}
		if (!found && _objectsDrawCount < kObjectsDrawListSize) {
			_objectsDrawList[_objectsDrawCount++] = mainDrawList[i];
		}
	}
}

int Game::testCameraRay (int x, int z, int ry) {
	GameObject tmpObj;
	tmpObj.objKey = _cameraViewKey;
	tmpObj.xPosParent = 0;
	tmpObj.zPosParent = 0;
	tmpObj.xPos = x;
	tmpObj.zPos = z;
	tmpObj.specialData[1][8] = -2;
	tmpObj.pitch = -ry;
	CellMap tmpCell;
	const int rep = rayCastCamera(&tmpObj, 0, &tmpCell, &Game::rayCastCameraCb2);
	return (rep == _cameraViewKey);
}

int Game::updateCameraDist(int x, int z, int ry, int maxDistance) {
	GameObject tmpObj;
	tmpObj.xPosParent = _objectsPtrTable[kObjPtrConrad]->xPosParent;
	tmpObj.zPosParent = _objectsPtrTable[kObjPtrConrad]->zPosParent;
	tmpObj.specialData[1][21] = 1;
	tmpObj.specialData[1][8] = -512;
	tmpObj.pitch = ry;
	tmpObj.o_parent = _objectsPtrTable[kObjPtrConrad];
	tmpObj.xPos = x;
	tmpObj.zPos = z;
	CellMap tmpCell;
	rayCastCamera(&tmpObj, 0, &tmpCell, &Game::rayCastCameraCb1);
	const int xTmp = (x - tmpObj.xPos) >> 15;
	const int zTmp = (z - tmpObj.zPos) >> 15;
	const int dist = fixedSqrt(zTmp * zTmp + xTmp * xTmp);
	if (dist < (maxDistance >> 15)) {
		return dist << 15;
	} else {
		return maxDistance;
	}
}

int Game::testCameraPos(int xRef, int zRef, int pitchRef, int * retx, int * retz, CollisionSlot2 * slots2) {
	const int camcosy =  g_cos[pitchRef & 1023];
	const int camsiny = -g_sin[pitchRef & 1023];
	int distx, distz;
	if (_cameraDist < 0) {
		distx = -fixedMul(camsiny, _cameraDist + (16 << 15) + (0 << 15), 15);
		distz = -fixedMul(camcosy, _cameraDist + (16 << 15) + (0 << 15), 15);
	} else {
		distx = -fixedMul(camsiny, _cameraDist + (16 << 15) + (2 << 15), 15);
		distz = -fixedMul(camcosy, _cameraDist + (16 << 15) + (2 << 15), 15);
	}
	int xstart = xRef;
	int zstart = zRef;
	int camx = xRef + distx;
	int camz = zRef + distz;
	int k = 1 << 4;
	static const int k2 = 1 << (4 - 1);
	int stepx = -(distx >> 4);
	int stepz = -(distz >> 4);
	int x = xstart + distx;
	int z = zstart + distz;
	int m = 0;
	while (k--) {
		if (k == 0) {
			x = xstart;
			z = zstart;
		} else if (k == k2) {
			x = xstart + (distx >> 1);
			z = zstart + (distz >> 1);
		}
		const int cx = x >> 19;
		const int cz = z >> 19;
		int box = cx | (cz << 8);
		if (slots2[m].box != box) {
			for (m = 0; m < 64; m++) {
				if (slots2[m].box == -1) {
					if (!checkCellMap(cx << 19, cz << 19)) {
						return 0;
					}
					slots2[m].box = box;
					CellMap *cell = slots2[m].cell = getCellMap(cx, cz);
					slots2[m].type = cell->type;
					slots2[m + 1].box = -1;
					break;
				} else if (slots2[m].box == box) {
					box = -1;
					break;
				}
			}
		}
		if (slots2[m].type != 0 && slots2[m].type != 32) {
			return 0;
		}
		x += stepx;
		z += stepz;
	}
	if (checkCellMap(camx, camz)) {
		CellMap *cell = getCellMap(camx >> 19, camz >> 19);
		if (cell->type == 0 && testCameraRay (camx, camz, pitchRef)) {
			*retx = xRef - fixedMul(camsiny, _cameraDist, 15);
			*retz = zRef - fixedMul(camcosy, _cameraDist, 15);
			return 1;
		}
	}
	return 0;
}

int Game::getCameraAngle(int xRef, int zRef, int pitchRef, int *x, int *z, int *pitch) {
	CollisionSlot2 slots2[65];
	slots2[0].box = -1;
	int leftPitch = 0;
	int rightPitch = 1;
	int retLeftPitch = -1;
	int retRightPitch = -1;
	do {
		if (testCameraPos(xRef, zRef, pitchRef - leftPitch, x, z, slots2)) {
			retLeftPitch = pitchRef - leftPitch;
		}
		if (testCameraPos(xRef, zRef, pitchRef + rightPitch, x, z, slots2)) {
			retRightPitch = pitchRef + rightPitch;
		}
		if (retLeftPitch != -1 || retRightPitch != -1) {
			if (_yRotObserverPrev2 == (retLeftPitch & 1023)) {
				if (testCameraPos(xRef, zRef, _yRotObserverPrev, x, z, slots2)) {
					*pitch = _yRotObserverPrev;
					return 1;
				}
				retLeftPitch = retRightPitch = -1;
			} else if (_yRotObserverPrev2 == (retRightPitch & 1023)) {
				if (testCameraPos(xRef, zRef, _yRotObserverPrev, x, z, slots2)) {
					*pitch = _yRotObserverPrev;
					return 2;
				}
				retLeftPitch = retRightPitch = -1;
			} else if (retLeftPitch != -1) {
				*pitch = retLeftPitch;
				return 1;
			} else {
				*pitch = retRightPitch;
				return 2;
			}
		}
		++leftPitch;
		++rightPitch;
	} while (leftPitch <= 512);
	return 0;
}
// Third person over the shoulder camera for the mouse look scheme: from the player,
// step sideways to the shoulder, then back, stopping short of walls on both rays.
void Game::placeShoulderCamera(int xPly, int zPly) {
	const bool aiming = isConradInShootingPos();
	// the distance set with the mouse wheel (eases there, this runs every frame)
	const int target = _camDistanceTarget << 8;
	if (_camDistance != target) {
		const int step = (target - _camDistance) / 6;
		_camDistance = (step != 0) ? _camDistance + step : target;
	}
	const int distance = _camDistance >> 8;
	// distances are true distances: the mouse look projection has the eye at the camera
	const int kBack = MAX(6, aiming ? distance * 2 / 3 : distance); // behind the player (a cell is 16 units), closer when aiming
	const int kSide = 4;                // over the right shoulder
	// above the head (larger is higher), the same at every distance
	// (the headless side views are at the height of the crouched player)
	const int kHeight = (_debugCamYaw != 0) ? -52 : -28;
	// object yaw convention: x += sin(a) * d, z += cos(a) * d
	const int backYaw = (-_yRotObserver + 512) & 1023;
	const int sideYaw = (backYaw - 256) & 1023; // to the right of the player
	// Walls never move the camera: it always keeps its place behind the shoulder and
	// goes through walls, what hides the player is sliced away below.
	const int side = (_debugCamYaw != 0) ? 0 : (kSide << 15); // the headless side views are centred on the player
	_camSide = side;
	const int xShoulder = xPly + fixedMul(g_sin[sideYaw], side, 15);
	const int zShoulder = zPly + fixedMul(g_cos[sideYaw], side, 15);
	_camSmoothValid = true;
	const int back = kBack << 15;
	_xPosObserver = xShoulder + fixedMul(g_sin[backYaw], back, 15);
	_zPosObserver = zShoulder + fixedMul(g_cos[backYaw], back, 15);
	_yPosObserver = kHeight << 15;
	_focalDistance = 0;
	// Everything between the camera and the player that hides him (the walls the camera
	// went through, furniture...) is sliced away: the whole view is cut by a vertical
	// plane across it, just past the farthest of them (found along lines from the camera
	// to the player's body). Floors and ceilings are not cut, they never hide him (see
	// redrawSceneGridCell). The visibility rays and the crosshair ray start at the cut.
	const int fwdYaw = (backYaw + 512) & 1023;
	const int fx = g_sin[fwdYaw], fz = g_cos[fwdYaw]; // towards the player
	const int plyDepth = (int)(((int64_t)(xPly - _xPosObserver) * fx + (int64_t)(zPly - _zPosObserver) * fz) >> 15);
	const int cutMax = plyDepth - (4 << 15); // the player stays whole
	int cut = findViewOccluderDepth(_xPosObserver, _zPosObserver, xPly, zPly, sideYaw, fx, fz, cutMax);
	_camClipActive = (cut >= 0 && cutMax > 0);
	if (_camClipActive) {
		cut = MIN(cut + (1 << 15), cutMax);
		_camClipX = _xPosObserver + fixedMul(fx, cut, 15);
		_camClipZ = _zPosObserver + fixedMul(fz, cut, 15);
		_camClipNx = fx;
		_camClipNz = fz;
		// on the line to the player, just past the cut
		const int rayDepth = MIN(cut + (1 << 15), plyDepth);
		const int t = (plyDepth > 0) ? (int)(((int64_t)rayDepth << 15) / plyDepth) : (1 << 15);
		_camRayX = _xPosObserver + fixedMul(xPly - _xPosObserver, t, 15);
		_camRayZ = _zPosObserver + fixedMul(zPly - _zPosObserver, t, 15);
		// more ray origins just past the cut, across the view to its edges (on the
		// player's side of the walls)
		_camRayExtraCount = 0;
		const int tH = (int)(_render->getViewFanTangent() * 32768);
		static const int kAcross[] = { -32768, -16384, 16384, 32768 };
		for (int k = 0; k < 4; ++k) {
			const int across = fixedMul(fixedMul(tH, kAcross[k], 15), rayDepth, 15);
			const int x = _xPosObserver + fixedMul(fx, rayDepth, 15) + fixedMul(g_sin[sideYaw], across, 15);
			const int z = _zPosObserver + fixedMul(fz, rayDepth, 15) + fixedMul(g_cos[sideYaw], across, 15);
			if (!isViewBlockingCell(x >> 19, z >> 19) && isOnPlayerSide(xPly, zPly, x, z)) {
				_camRayExtraX[_camRayExtraCount] = x;
				_camRayExtraZ[_camRayExtraCount] = z;
				++_camRayExtraCount;
			}
		}
	} else {
		_camRayX = _xPosObserver;
		_camRayZ = _zPosObserver;
	}
	const float kPos = 1.f / (1 << kPosShift);
	_render->setViewClip(_camClipActive, _camClipX * kPos, _camClipZ * kPos, _camClipNx / 32768.f, _camClipNz / 32768.f);
}

// Depth (along the view, fx/fz) of the farthest wall or drawn object on the lines from
// the camera to the player's body (centre and both sides), -1 if nothing hides him.
int Game::findViewOccluderDepth(int xCam, int zCam, int xPly, int zPly, int sideYaw, int fx, int fz, int maxDepth) {
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	int best = -1;
	static const int kOffsets[] = { -3, 0, 3 }; // units across the body
	for (int k = 0; k < 3; ++k) {
		const int xT = xPly + fixedMul(g_sin[sideYaw], kOffsets[k] << 15, 15);
		const int zT = zPly + fixedMul(g_cos[sideYaw], kOffsets[k] << 15, 15);
		const int dx = xT - xCam, dz = zT - zCam;
		const int len = MAX(ABS(dx), ABS(dz)) >> 15; // units
		const int steps = len * 2 + 1;               // every half unit
		for (int i = 0; i <= steps; ++i) {
			const int x = xCam + (int)((int64_t)dx * i / steps);
			const int z = zCam + (int)((int64_t)dz * i / steps);
			const int depth = (int)(((int64_t)(x - xCam) * fx + (int64_t)(z - zCam) * fz) >> 15);
			if (depth > maxDepth) {
				break;
			}
			const int cx = x >> 19, cz = z >> 19;
			bool hit = false;
			if (cx < 0 || cx >= kMapSizeX || cz < 0 || cz >= kMapSizeZ) {
				hit = true;
			} else {
				const CellMap *cell = &_sceneCellMap[cx][cz];
				// walls, thin walls, grids and closed doors
				if (cell->type == 1 || (cell->type >= 3 && cell->type != 20 && cell->type != 32)) {
					hit = true;
				} else {
					for (CollisionSlot *slot = cell->colSlot; slot && !hit; slot = slot->next) {
						const GameObject *o = slot->o;
						if (!o || o == o_ply || o->o_parent == o_ply || (o->flags[1] & 8) == 0) {
							continue; // the player, his gun, the invisible triggers
						}
						const int ox = o->xPosParent + o->xPos, oz = o->zPosParent + o->zPos;
						hit = (x >= ox + o->xFrm1 && x <= ox + o->xFrm2 && z >= oz + o->zFrm1 && z <= oz + o->zFrm2);
					}
				}
			}
			if (hit && depth > best) {
				best = depth;
			}
		}
	}
	// The corners of the view: lines from the camera along the left and right edges of
	// the viewport (and halfway). The walls these lines start in or cross before reaching
	// the player's side of the map (the space he can see) are on the camera's side, all
	// of that is cut away too. A line that starts on the player's side (the camera in his
	// room or seeing him through a doorway) goes on through the first wall: if it comes
	// out on the player's side within a cell (a door frame, a pillar), that wall is
	// between them and is cut away. Otherwise it is a wall of the room and stays.
	++_playerSideStamp; // new placement: the cached answers are stale
	const int tH = (int)(_render->getViewFanTangent() * 32768);
	static const int kEdges[] = { -32768, -16384, 16384, 32768 };
	static const int kWallDepth = 20 << 15; // how far through a wall to look for the room
	for (int k = 0; k < 4; ++k) {
		const int t = fixedMul(tH, kEdges[k], 15);
		// direction per unit of depth: forward + t * right
		const int dx = fx + fixedMul(g_sin[sideYaw], t, 15);
		const int dz = fz + fixedMul(g_cos[sideYaw], t, 15);
		int state = -1; // 0 player's side, 1 foreign free space, 2 inside a wall, 3 inside a close wall
		int entry = 0;
		for (int depth = 0; depth <= maxDepth; depth += (1 << 13)) { // every quarter unit
			const int x = xCam + fixedMul(dx, depth, 15);
			const int z = zCam + fixedMul(dz, depth, 15);
			if (isViewBlockingCell(x >> 19, z >> 19)) {
				if (state == 0) {
					state = 3;
					entry = depth;
				} else if (state == 3) {
					if (depth > entry + kWallDepth) {
						break; // a thick wall: part of the room
					}
				} else {
					state = 2;
					best = MAX(best, depth);
				}
				continue;
			}
			if (state == 0) {
				continue;
			}
			if (isOnPlayerSide(xPly, zPly, x, z)) {
				if (state == 2 || state == 3) {
					best = MAX(best, depth); // out of the wall into the player's room
				}
				state = 0;
			} else if (state == 3) {
				break; // the close wall leads elsewhere: a wall of the room
			} else {
				state = 1;
				best = MAX(best, depth);
			}
		}
	}
	return best;
}

// headless tests: the map around the camera, 4 characters per cell (4 units each).
// # wall, . free, o object, C camera, P player, | cut plane, r ray start, x more ray starts
void Game::dumpCameraGrid(FILE *fp) {
	GameObject *o_ply = getObjectByKey(_varsTable[kVarPlayerObject]);
	if (!o_ply) {
		return;
	}
	// the shoulder camera (_xPosObserver is back to the game's camera after drawing)
	const int xCam = _mainCam.x, zCam = _mainCam.z;
	const int xPly = _mainCamPivotX, zPly = _mainCamPivotZ;
	const int kStep = 1 << 17; // 4 units
	const int x0 = ((xCam + xPly) / 2) - 14 * kStep;
	const int z0 = ((zCam + zPly) / 2) - 14 * kStep;
	fprintf(fp, "camgrid cam %d %d ply %d %d clip %d (x to the right, z down)\n", xCam >> 15, zCam >> 15, xPly >> 15, zPly >> 15, _camClipActive ? 1 : 0);
	for (int j = 0; j < 28; ++j) {
		char line[29];
		for (int i = 0; i < 28; ++i) {
			const int x = x0 + i * kStep, z = z0 + j * kStep;
			const int cx = x >> 19, cz = z >> 19;
			char c = isViewBlockingCell(cx, cz) ? '#' : '.';
			if (c == '.') {
				for (CollisionSlot *slot = _sceneCellMap[cx][cz].colSlot; slot; slot = slot->next) {
					const GameObject *o = slot->o;
					if (o && o != o_ply && o->o_parent != o_ply && (o->flags[1] & 8) != 0) {
						const int ox = o->xPosParent + o->xPos, oz = o->zPosParent + o->zPos;
						if (x + kStep / 2 >= ox + o->xFrm1 && x + kStep / 2 <= ox + o->xFrm2 && z + kStep / 2 >= oz + o->zFrm1 && z + kStep / 2 <= oz + o->zFrm2) {
							c = 'o';
						}
					}
				}
			}
			if (_camClipActive) {
				const int64_t d = ((int64_t)(x + kStep / 2 - _camClipX) * _camClipNx + (int64_t)(z + kStep / 2 - _camClipZ) * _camClipNz) >> 15;
				if (ABS(d) < kStep / 2) {
					c = '|';
				}
			}
			const int xc = x + kStep / 2, zc = z + kStep / 2;
#define NEAR_CELL(px, pz) (ABS((px) - xc) <= kStep / 2 && ABS((pz) - zc) <= kStep / 2)
			for (int k = 0; k < _camRayExtraCount && _camClipActive; ++k) {
				if (NEAR_CELL(_camRayExtraX[k], _camRayExtraZ[k])) c = 'x';
			}
			if (_camClipActive && NEAR_CELL(_camRayX, _camRayZ)) c = 'r';
			if (NEAR_CELL(xPly, zPly)) c = 'P';
			if (NEAR_CELL(xCam, zCam)) c = 'C';
#undef NEAR_CELL
			line[i] = c;
		}
		line[28] = 0;
		fprintf(fp, "camgrid %s\n", line);
	}
}

// walls, thin walls, grids, closed doors and outside the map
bool Game::isViewBlockingCell(int cx, int cz) const {
	if (cx < 0 || cx >= kMapSizeX || cz < 0 || cz >= kMapSizeZ) {
		return true;
	}
	const CellMap *cell = &_sceneCellMap[cx][cz];
	return cell->type == 1 || (cell->type >= 3 && cell->type != 20 && cell->type != 32);
}

// no wall on the line from the player to the point (to the centre of its cell: the
// answer is kept per cell for the current camera placement, see _playerSideStamp)
bool Game::isOnPlayerSide(int xPly, int zPly, int x, int z) {
	const int cx = x >> 19, cz = z >> 19;
	if (cx < 0 || cx >= kMapSizeX || cz < 0 || cz >= kMapSizeZ) {
		return false;
	}
	uint32_t &cached = _playerSideCache[cx][cz];
	if ((cached >> 1) == _playerSideStamp) {
		return (cached & 1) != 0;
	}
	const int dx = ((cx << 19) + (1 << 18)) - xPly, dz = ((cz << 19) + (1 << 18)) - zPly;
	const int steps = (MAX(ABS(dx), ABS(dz)) >> 15) * 2 + 1; // every half unit
	bool clear = true;
	for (int i = 0; i <= steps && clear; ++i) {
		const int px = xPly + (int)((int64_t)dx * i / steps);
		const int pz = zPly + (int)((int64_t)dz * i / steps);
		clear = !isViewBlockingCell(px >> 19, pz >> 19);
	}
	cached = (_playerSideStamp << 1) | (clear ? 1 : 0);
	return clear;
}

// a point is behind the camera clip plane (cut away, between the camera and the player)
bool Game::isBehindCameraClip(int x, int z) const {
	if (!_camClipActive) {
		return false;
	}
	const int64_t d = (int64_t)(x - _camClipX) * _camClipNx + (int64_t)(z - _camClipZ) * _camClipNz;
	return d < 0;
}

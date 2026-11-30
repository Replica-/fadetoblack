/*
 * Fade To Black engine rewrite
 * Copyright (C) 2006-2012 Gregory Montoir (cyx@users.sourceforge.net)
 */

#ifndef RENDER_H__
#define RENDER_H__

#include "util.h"

enum {
	kFlatColorRed = 512,
	kFlatColorGreen,
	kFlatColorYellow,
	kFlatColorBlue,
	kFlatColorShadow,
	kFlatColorLight,
	kFlatColorLight9
};

enum {
	kProjGame = 0,
	kProjMenu,
	kProjInstall,
	kProj2D
};

struct Texture;

struct RenderParams {
	bool fog;
	bool gouraud; // enable lighting
	const char *textureFilter;
	const char *textureScaler;
};

struct Render {
	uint8_t _clut[256 * 3];
	int _w, _h;
	float _aspectRatio;
	float _fov;
	uint8_t *_screenshotBuf;
	struct {
		bool rgbTex;
		Texture *tex;
		int x, y, w, h;
		int displayWidth, displayHeight;
		int r, g, b;
	} _overlay;
	struct {
		bool changed;
		int wScale, hScale;
		int x, y, w, h;
	} _viewport;
	bool _paletteGreyScale;
	int _paletteRgbScale;
	bool _fog;
	bool _lighting;
	bool _drawObjectIgnoreDepth;
	int _framesCount;
	int _framesPerSec;

	Render(const RenderParams *params);
	~Render();

	void flushCachedTextures();

	void toggleFog() { _fog = !_fog; }
	void toggleGouraudShading() { _lighting = !_lighting; }

	void setCameraPos(int x, int y, int z, int shift = 0);
	void setCameraPitch(int a);
	void setCameraTilt(int a);
	void setCenteredProjection(bool centered); // mouse look camera
	float getViewFanTangent() const;
	bool isCenteredProjection() const;
	void setViewClip(bool on, float x, float z, float nx, float nz); // world units, keeps the side the normal points to
	void suspendViewClip(bool suspend); // floors and ceilings are not cut
	// the next beginObjectDraw turns the model by angle (degrees) around the axis (in
	// the model's yaw frame) through the pivot point (world units, from its origin)
	void setObjectRoll(float angle, float axisX, float axisZ, float pivotX, float pivotY, float pivotZ); // horizontal half width (tangent) the view covers on the map, tilt included

	bool hasTexture(int16_t key);
	void prepareTextureLut(const uint8_t *data, int w, int h, const uint8_t *clut, int16_t texKey);
	void prepareTextureRgb(const uint8_t *data, int w, int h, int16_t texKey);
	void releaseTexture(int16_t texKey);

	void drawPolygonFlat(const Vertex *vertices, int verticesCount, int color);
	void drawPolygonTexture(const Vertex *vertices, int verticesCount, int primitive, const uint8_t *texData, int texW, int texH, int16_t texKey);
	void drawParticle(const Vertex *pos, int color);
	void drawSprite(int x, int y, const uint8_t *texData, int texW, int texH, int primitive, int16_t texKey, uint8_t transparentScale = 255);
	void drawRectangle(int x, int y, int w, int h, int color);
	void drawCrosshair(int cx, int cy, int mode = 0); // 0 normal, 1 interact (yellow), 2 enemy (red)
	void setTextureTint(int r, int g, int b); // colour multiplied with textured polygons
	void drawMarker(bool highlight); // interactable indicator, inside beginObjectDraw()
	// mouse look HUD: world point (game projection set) to 2D overlay coordinates
	bool projectToOverlay(float x, float y, float z, float *u, float *v) const;
	void drawLine2D(float x0, float y0, float x1, float y1, int r, int g, int b, int a);
	void drawRect2D(float x, float y, float w, float h, int r, int g, int b, int a);
	void drawTriangle2D(float x0, float y0, float x1, float y1, float x2, float y2, int r, int g, int b, int a);
	void drawKeyPrompt(float u, float v, bool highlight); // 'E' key cap centred on u,v
	float getOverlayUnitRatio() const; // overlay y units per x unit for the same pixels

	void setIgnoreDepth(bool ignoreDepth);
	void beginObjectDraw(int x, int y, int z, int ry, int shift = 0);
	void endObjectDraw();

	void setOverlayBlendColor(int r, int g, int b);
	void resizeOverlay(int w, int h, bool rgb = false, int displayWidth = 0, int displayHeight = 0);
	void copyToOverlay(int x, int y, int w, int h, const uint8_t *data, bool rgb = false, const uint8_t *clut = 0);

	void setPaletteScale(bool greyScale, int rgbScale);
	void setPalette(const uint8_t *pal, int offset, int count);
	void clearScreen();
	void beginInset();
	void endInset();
	void setupProjection(int mode);
	void drawOverlay();
	void resizeScreen(int w, int h, float *p, int fov);

	const uint8_t *captureScreen(int *w, int *h);
};

#endif // RENDER_H__

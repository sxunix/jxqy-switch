/*
 * SDL3 -> SDL2 Compatibility Layer for Nintendo Switch port
 * Maps SDL3 API calls to their SDL2 equivalents via macros and inline functions.
 * Assumes SDL2 2.0.18+ (devkitPro) which has SDL_FRect, SDL_FPoint, SDL_Vertex, SDL_RenderGeometry.
 */

#pragma once

#ifdef __SWITCH__

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

// ============================================================
// SDL_IOStream -> SDL_RWops
// ============================================================
typedef SDL_RWops SDL_IOStream;

#define SDL_IOFromFile      SDL_RWFromFile
#define SDL_IOFromMem       SDL_RWFromMem
#define SDL_IOFromConstMem  SDL_RWFromConstMem
#define SDL_CloseIO         SDL_RWclose

// SDL3: SDL_ReadIO(io, buf, size) returns bytes read
// SDL2: SDL_RWread(rw, buf, size, count) returns count of objects read
static inline size_t SDL_ReadIO_Compat(SDL_RWops* rw, void* buf, size_t size) {
    return SDL_RWread(rw, buf, 1, size);
}
#define SDL_ReadIO(rw, buf, size) SDL_ReadIO_Compat(rw, buf, size)

// SDL3: SDL_WriteIO(io, buf, size) returns bytes written
// SDL2: SDL_RWwrite(rw, buf, size, count) returns count of objects written
static inline size_t SDL_WriteIO_Compat(SDL_RWops* rw, const void* buf, size_t size) {
    return SDL_RWwrite(rw, buf, 1, size);
}
#define SDL_WriteIO(rw, buf, size) SDL_WriteIO_Compat(rw, buf, size)

#define SDL_SeekIO          SDL_RWseek
#define SDL_TellIO          SDL_RWtell

#define SDL_IO_SEEK_SET     RW_SEEK_SET
#define SDL_IO_SEEK_CUR     RW_SEEK_CUR
#define SDL_IO_SEEK_END     RW_SEEK_END

// ============================================================
// Event type renames
// ============================================================
#define SDL_EVENT_QUIT                  SDL_QUIT
#define SDL_EVENT_KEY_DOWN              SDL_KEYDOWN
#define SDL_EVENT_KEY_UP                SDL_KEYUP
#define SDL_EVENT_MOUSE_MOTION          SDL_MOUSEMOTION
#define SDL_EVENT_MOUSE_BUTTON_DOWN     SDL_MOUSEBUTTONDOWN
#define SDL_EVENT_MOUSE_BUTTON_UP       SDL_MOUSEBUTTONUP
#define SDL_EVENT_FINGER_DOWN           SDL_FINGERDOWN
#define SDL_EVENT_FINGER_UP             SDL_FINGERUP
#define SDL_EVENT_FINGER_MOTION         SDL_FINGERMOTION
#define SDL_EVENT_TERMINATING           SDL_APP_TERMINATING
#define SDL_EVENT_LOW_MEMORY            SDL_APP_LOWMEMORY
#define SDL_EVENT_WILL_ENTER_BACKGROUND SDL_APP_WILLENTERBACKGROUND
#define SDL_EVENT_DID_ENTER_BACKGROUND  SDL_APP_DIDENTERBACKGROUND
#define SDL_EVENT_WILL_ENTER_FOREGROUND SDL_APP_WILLENTERFOREGROUND
#define SDL_EVENT_DID_ENTER_FOREGROUND  SDL_APP_DIDENTERFOREGROUND

// ============================================================
// Window flags
// ============================================================
#define SDL_WINDOW_HIGH_PIXEL_DENSITY   0  // Not available in SDL2, ignore

// ============================================================
// Rendering
// ============================================================

// SDL2 2.0.18+ has SDL_FRect, SDL_FPoint, SDL_Vertex, SDL_RenderGeometry

// SDL3 uses SDL_FColor (float r,g,b,a 0.0-1.0) in SDL_Vertex
// SDL2 uses SDL_Color (Uint8 r,g,b,a 0-255) in SDL_Vertex
// Define SDL_FColor and a GameVertex that uses floats (matching SDL3 API)
typedef struct SDL_FColor {
    float r, g, b, a;
} SDL_FColor;

struct GameVertex {
    SDL_FPoint position;
    SDL_FColor color;
    SDL_FPoint tex_coord;
};

// SDL3: SDL_RectToFRect(rect, frect) -> copy int rect to float rect
static inline void SDL_RectToFRect(const SDL_Rect* r, SDL_FRect* fr) {
    if (r && fr) {
        fr->x = (float)r->x;
        fr->y = (float)r->y;
        fr->w = (float)r->w;
        fr->h = (float)r->h;
    }
}

// SDL3: SDL_RenderTexture(renderer, tex, src, dst) -> SDL2: SDL_RenderCopy
// Use SDL_RenderCopy (integer) instead of SDL_RenderCopyF (float) to avoid
// known SDL_RenderCopyF issues on Switch's SDL2 implementation.
static inline bool SDL_RenderTexture_Compat(SDL_Renderer* renderer, SDL_Texture* texture,
                                             const SDL_FRect* src, const SDL_FRect* dst) {
    SDL_Rect isrc, idst;
    SDL_Rect* pisrc = nullptr;
    SDL_Rect* pidst = nullptr;
    if (src) {
        isrc = { (int)src->x, (int)src->y, (int)src->w, (int)src->h };
        pisrc = &isrc;
    }
    if (dst) {
        idst = { (int)dst->x, (int)dst->y, (int)dst->w, (int)dst->h };
        pidst = &idst;
    }
    return SDL_RenderCopy(renderer, texture, pisrc, pidst) == 0;
}
#define SDL_RenderTexture(renderer, texture, src, dst) \
    SDL_RenderTexture_Compat((renderer), (texture), (src), (dst))

// SDL3: SDL_RenderTextureRotated -> SDL2: SDL_RenderCopyEx
static inline bool SDL_RenderTextureRotated_Compat(SDL_Renderer* renderer, SDL_Texture* texture,
                                                    const SDL_FRect* src, const SDL_FRect* dst,
                                                    double angle, const SDL_FPoint* center,
                                                    SDL_RendererFlip flip) {
    SDL_Rect isrc, idst;
    SDL_Rect* pisrc = nullptr;
    SDL_Rect* pidst = nullptr;
    SDL_Point icenter;
    SDL_Point* picenter = nullptr;
    if (src) {
        isrc = { (int)src->x, (int)src->y, (int)src->w, (int)src->h };
        pisrc = &isrc;
    }
    if (dst) {
        idst = { (int)dst->x, (int)dst->y, (int)dst->w, (int)dst->h };
        pidst = &idst;
    }
    if (center) {
        icenter = { (int)center->x, (int)center->y };
        picenter = &icenter;
    }
    return SDL_RenderCopyEx(renderer, texture, pisrc, pidst, angle, picenter, flip) == 0;
}
#define SDL_RenderTextureRotated(renderer, texture, src, dst, angle, center, flip) \
    SDL_RenderTextureRotated_Compat((renderer), (texture), (src), (dst), (angle), (center), (flip))

// ============================================================
// Surface
// ============================================================

// SDL3: SDL_CreateSurface(w, h, format) -> SDL2: SDL_CreateRGBSurfaceWithFormat
static inline SDL_Surface* SDL_CreateSurface(int w, int h, Uint32 format) {
    return SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, format);
}

// SDL3: SDL_DestroySurface -> SDL2: SDL_FreeSurface
#define SDL_DestroySurface  SDL_FreeSurface

// SDL3: SDL_ReadSurfacePixel(surface, x, y, r, g, b, a) -> manual pixel read
static inline bool SDL_ReadSurfacePixel(SDL_Surface* surface, int x, int y,
                                         Uint8* r, Uint8* g, Uint8* b, Uint8* a) {
    if (!surface || x < 0 || y < 0 || x >= surface->w || y >= surface->h)
        return false;
    SDL_LockSurface(surface);
    Uint32 pixel = 0;
    int bpp = surface->format->BytesPerPixel;
    Uint8* p = (Uint8*)surface->pixels + y * surface->pitch + x * bpp;
    switch (bpp) {
        case 1: pixel = *p; break;
        case 2: pixel = *(Uint16*)p; break;
        case 3:
            if (SDL_BYTEORDER == SDL_BIG_ENDIAN)
                pixel = (Uint32)p[0] << 16 | (Uint32)p[1] << 8 | (Uint32)p[2];
            else
                pixel = (Uint32)p[0] | (Uint32)p[1] << 8 | (Uint32)p[2] << 16;
            break;
        case 4: pixel = *(Uint32*)p; break;
    }
    SDL_UnlockSurface(surface);
    Uint8 rr, gg, bb, aa;
    SDL_GetRGBA(pixel, surface->format, &rr, &gg, &bb, &aa);
    if (r) *r = rr;
    if (g) *g = gg;
    if (b) *b = bb;
    if (a) *a = aa;
    return true;
}

// SDL3: SDL_WriteSurfacePixel(surface, x, y, r, g, b, a) -> manual pixel write
static inline bool SDL_WriteSurfacePixel(SDL_Surface* surface, int x, int y,
                                          Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (!surface || x < 0 || y < 0 || x >= surface->w || y >= surface->h)
        return false;
    Uint32 pixel = SDL_MapRGBA(surface->format, r, g, b, a);
    SDL_LockSurface(surface);
    int bpp = surface->format->BytesPerPixel;
    Uint8* p = (Uint8*)surface->pixels + y * surface->pitch + x * bpp;
    switch (bpp) {
        case 1: *p = (Uint8)pixel; break;
        case 2: *(Uint16*)p = (Uint16)pixel; break;
        case 3:
            if (SDL_BYTEORDER == SDL_BIG_ENDIAN) {
                p[0] = (pixel >> 16) & 0xFF;
                p[1] = (pixel >> 8) & 0xFF;
                p[2] = pixel & 0xFF;
            } else {
                p[0] = pixel & 0xFF;
                p[1] = (pixel >> 8) & 0xFF;
                p[2] = (pixel >> 16) & 0xFF;
            }
            break;
        case 4: *(Uint32*)p = pixel; break;
    }
    SDL_UnlockSurface(surface);
    return true;
}

// ============================================================
// SDL_RenderReadPixels - SDL3 returns SDL_Surface*, SDL2 writes to buffer
// ============================================================
static inline SDL_Surface* SDL_RenderReadPixels_Compat(SDL_Renderer* renderer, const SDL_Rect* rect) {
    int w, h;
    // Check if rendering to a texture target; if so, use texture size instead of window size
    SDL_Texture* target = SDL_GetRenderTarget(renderer);
    if (target) {
        Uint32 fmt;
        int access;
        SDL_QueryTexture(target, &fmt, &access, &w, &h);
    } else {
        SDL_GetRendererOutputSize(renderer, &w, &h);
    }
    SDL_Rect r = {0, 0, w, h};
    if (rect) r = *rect;
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) return NULL;
    if (SDL_RenderReadPixels(renderer, &r, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) != 0) {
        SDL_FreeSurface(surface);
        return NULL;
    }
    return surface;
}
// Override the SDL3 call pattern where it returns a surface
#define SDL_RenderReadPixels(renderer, rect) SDL_RenderReadPixels_Compat(renderer, rect)

// ============================================================
// Texture
// ============================================================

// SDL3: SDL_GetTextureSize(tex, &w, &h) -> SDL2: SDL_QueryTexture
static inline bool SDL_GetTextureSize(SDL_Texture* tex, float* w, float* h) {
    int iw, ih;
    if (SDL_QueryTexture(tex, NULL, NULL, &iw, &ih) != 0)
        return false;
    if (w) *w = (float)iw;
    if (h) *h = (float)ih;
    return true;
}

// ============================================================
// Cursor
// ============================================================

// SDL3: SDL_ShowCursor()/SDL_HideCursor() -> no-op on Switch
#define SDL_ShowCursor() ((void)0)
#define SDL_HideCursor() ((void)0)

// SDL3: SDL_DestroyCursor(cursor) -> SDL_FreeCursor(cursor)
#define SDL_DestroyCursor SDL_FreeCursor

// ============================================================
// Keyboard / Touch event member name differences
// ============================================================
// SDL3: e.tfinger.fingerID -> SDL2: e.tfinger.fingerId (camelCase difference)
#define fingerID fingerId

// ============================================================
// Window / Display
// ============================================================

// SDL3: SDL_GetWindowSizeInPixels -> SDL2: SDL_GL_GetDrawableSize
#define SDL_GetWindowSizeInPixels SDL_GL_GetDrawableSize

// SDL3: SDL_GetDisplayForWindow -> SDL2: SDL_GetWindowDisplayIndex
#define SDL_GetDisplayForWindow SDL_GetWindowDisplayIndex

// SDL3: SDL_CreateDirectory -> not available in SDL2, use mkdir recursively
#include <sys/stat.h>
static inline bool SDL_CreateDirectory(const char* path) {
    if (!path || !*path) return true;
    std::string p(path);
    for (size_t i = 1; i < p.size(); i++) {
        if (p[i] == '/') {
            p[i] = '\0';
            mkdir(p.c_str(), 0755);
            p[i] = '/';
        }
    }
    mkdir(p.c_str(), 0755);
    return true;
}

// ============================================================
// Mouse state
// ============================================================
// SDL3: SDL_GetMouseState returns float coords; SDL2 returns int
// Handled in EngineBase.cpp via #ifdef

// ============================================================
// IMG
// ============================================================
#define IMG_LoadTexture_IO  IMG_LoadTexture_RW
#define IMG_Load_IO         IMG_Load_RW

// ============================================================
// Misc
// ============================================================

// SDL3: SDL_SetRenderVSync(renderer, vsync) -> no-op on SDL2 (set at renderer creation)
static inline bool SDL_SetRenderVSync(SDL_Renderer* renderer, int vsync) {
    (void)renderer; (void)vsync;
    return true;
}

// SDL3: SDL_StopTextInput(window) -> SDL2: SDL_StopTextInput()
#define SDL_StopTextInput(window) SDL_StopTextInput()

// SDL3: SDL_SetWindowFullscreen(window, bool) handled via #ifdef in EngineBase.cpp
// SDL3: SDL_GetCurrentDisplayMode returns pointer, handled via #ifdef in EngineBase.cpp

#endif // __SWITCH__

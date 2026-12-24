// Stand-in for SDL3_image's header, so RmlUi's SDL renderer backend builds without SDL_image.
// The launcher only loads PNGs. Not SDL_image: only the one function the backend calls (sdl_image_shim.cpp).
#pragma once

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

SDL_Surface* IMG_LoadTyped_IO(SDL_IOStream* src, bool closeio, const char* type);

#ifdef __cplusplus
}
#endif

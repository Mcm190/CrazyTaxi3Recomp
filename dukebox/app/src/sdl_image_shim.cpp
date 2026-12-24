// IMG_LoadTyped_IO for RmlUi's SDL renderer backend: SDL reads PNGs by itself, so SDL_image is not needed.
#include "SDL3_image/SDL_image.h"

extern "C" SDL_Surface* IMG_LoadTyped_IO(SDL_IOStream* src, bool closeio, const char*) { return SDL_LoadPNG_IO(src, closeio); }

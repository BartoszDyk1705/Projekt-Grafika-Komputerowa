
#ifndef DG4_TYPY_H_INCLUDED
#define DG4_TYPY_H_INCLUDED

#include <SDL2/SDL.h>

enum TrybObrazu : Uint8 {
    TRYB_NARZUCONA_KOLOR  = 1,
    TRYB_NARZUCONA_SZARA  = 2,
    TRYB_PALETA_WYKRYTA   = 3,
    TRYB_MEDIANCUT_SZARA  = 4,
    TRYB_MEDIANCUT_KOLOR  = 5
};

enum TrybDitheringu : Uint8 {
    DITHER_BRAK            = 0,
    DITHER_BAYER_4X4       = 1,
    DITHER_FLOYD_STEINBERG = 2
};

#endif // DG4_TYPY_H_INCLUDED

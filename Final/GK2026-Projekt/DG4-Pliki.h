#ifndef DG4_PLIKI_H_INCLUDED
#define DG4_PLIKI_H_INCLUDED

#include <SDL2/SDL.h>
#include <string>

bool konwertujBMPdoDG4(const std::string& plikWe, const std::string& plikWy,
                       Uint8 tryb, Uint8 dithering, bool pokazOknoPodgladu);

bool konwertujDG4doBMP(const std::string& plikWe, const std::string& plikWy,
                       bool pokazOknoPodgladu);

#endif // DG4_PLIKI_H_INCLUDED

#ifndef DG4_GRAFIKA_H_INCLUDED
#define DG4_GRAFIKA_H_INCLUDED

#include <SDL2/SDL.h>
#include <string>

SDL_Surface* utworzPowierzchnieRGB24(int w, int h);
SDL_Surface* wczytajBMP24(const std::string& sciezka);
bool zapiszBMP24(SDL_Surface* powierzchnia, const std::string& sciezka);

SDL_Color pobierzPiksel(SDL_Surface* powierzchnia, int x, int y);
void ustawPiksel(SDL_Surface* powierzchnia, int x, int y, Uint8 r, Uint8 g, Uint8 b);

void pokazPodglad(SDL_Surface* lewy, SDL_Surface* prawy, const std::string& tytul);

#endif // DG4_GRAFIKA_H_INCLUDED

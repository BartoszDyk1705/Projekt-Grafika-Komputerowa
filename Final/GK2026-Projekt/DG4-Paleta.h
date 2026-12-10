#ifndef DG4_PALETA_H_INCLUDED
#define DG4_PALETA_H_INCLUDED

#include <SDL2/SDL.h>
#include <vector>

Uint8 przytnij255(double wartosc);

Uint8 z24Kdo4K(SDL_Color kolor);
SDL_Color z4Kdo24K(Uint8 kolor4bit);
Uint8 z24Kdo4S(SDL_Color kolor);
SDL_Color z4Sdo24K(Uint8 szary4bit);

Uint8 z24Kdo4K_Bayer(SDL_Color kolor, int x, int y);
Uint8 z24Kdo4S_Bayer(SDL_Color kolor, int x, int y);

int znajdzSasiadaKolor(SDL_Color kolor, const SDL_Color paleta[16]);
int znajdzSasiadaSzary(Uint8 szary, const SDL_Color paleta[16]);

bool wykryjPalete16(SDL_Surface* obraz, SDL_Color paleta[16], int& ileUnikalnych);

bool kwantyzujObraz4Bit(SDL_Surface* obraz, Uint8 tryb, Uint8& dithering,
                        SDL_Color paleta[16], std::vector<Uint8>& indeksy);

SDL_Surface* odtworzPowierzchnie(int w, int h, const std::vector<Uint8>& indeksy,
                                 const SDL_Color paleta[16]);

#endif // DG4_PALETA_H_INCLUDED

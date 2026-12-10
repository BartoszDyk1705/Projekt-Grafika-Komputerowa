#include "DG4-MedianCut.h"
#include "DG4-Grafika.h"
#include <vector>
#include <algorithm>
#include <cmath>

using namespace std;

namespace {

void medianCutSzaryRek(vector<Uint8>& piksele, int start, int koniec, int iteracja,
                       SDL_Color paleta[16], int& ileKubelkow) {
    if (iteracja > 0 && start < koniec) {
        int srodek = (start + koniec + 1) / 2;
        medianCutSzaryRek(piksele, start, srodek - 1, iteracja - 1, paleta, ileKubelkow);
        medianCutSzaryRek(piksele, srodek, koniec, iteracja - 1, paleta, ileKubelkow);
    } else {
        long long suma = 0;
        int liczba = koniec - start + 1;
        if (liczba <= 0) {
            if (ileKubelkow < 16) paleta[ileKubelkow++] = {0, 0, 0, 255};
            return;
        }
        for (int i = start; i <= koniec; i++) {
            suma += piksele[i];
        }
        Uint8 srednia = (Uint8)round((double)suma / liczba);
        if (ileKubelkow < 16) {
            paleta[ileKubelkow++] = {srednia, srednia, srednia, 255};
        }
    }
}

Uint8 najwiekszaRoznicaKanalu(const vector<SDL_Color>& piksele, int start, int koniec) {
    Uint8 minR = 255, maxR = 0;
    Uint8 minG = 255, maxG = 0;
    Uint8 minB = 255, maxB = 0;

    for (int i = start; i <= koniec; i++) {
        if (piksele[i].r < minR) minR = piksele[i].r;
        if (piksele[i].r > maxR) maxR = piksele[i].r;
        if (piksele[i].g < minG) minG = piksele[i].g;
        if (piksele[i].g > maxG) maxG = piksele[i].g;
        if (piksele[i].b < minB) minB = piksele[i].b;
        if (piksele[i].b > maxB) maxB = piksele[i].b;
    }

    int dR = maxR - minR;
    int dG = maxG - minG;
    int dB = maxB - minB;

    if (dR >= dG && dR >= dB) return 1; // R
    if (dG >= dR && dG >= dB) return 2; // G
    return 3;                           // B
}

void medianCutKolorRek(vector<SDL_Color>& piksele, int start, int koniec, int iteracja,
                       SDL_Color paleta[16], int& ileKubelkow) {
    if (iteracja > 0 && start < koniec) {
        Uint8 kanal = najwiekszaRoznicaKanalu(piksele, start, koniec);

        sort(piksele.begin() + start, piksele.begin() + koniec + 1,
             [kanal](const SDL_Color& a, const SDL_Color& b) {
                 if (kanal == 1) return a.r < b.r;
                 if (kanal == 2) return a.g < b.g;
                 return a.b < b.b;
             });

        int srodek = (start + koniec + 1) / 2;
        medianCutKolorRek(piksele, start, srodek - 1, iteracja - 1, paleta, ileKubelkow);
        medianCutKolorRek(piksele, srodek, koniec, iteracja - 1, paleta, ileKubelkow);
    } else {
        long long sumaR = 0, sumaG = 0, sumaB = 0;
        int liczba = koniec - start + 1;
        if (liczba <= 0) {
            if (ileKubelkow < 16) paleta[ileKubelkow++] = {0, 0, 0, 255};
            return;
        }
        for (int i = start; i <= koniec; i++) {
            sumaR += piksele[i].r;
            sumaG += piksele[i].g;
            sumaB += piksele[i].b;
        }
        Uint8 srR = (Uint8)round((double)sumaR / liczba);
        Uint8 srG = (Uint8)round((double)sumaG / liczba);
        Uint8 srB = (Uint8)round((double)sumaB / liczba);
        if (ileKubelkow < 16) {
            paleta[ileKubelkow++] = {srR, srG, srB, 255};
        }
    }
}

} // namespace

void generujPaleteMedianCutSzary(SDL_Surface* obraz, SDL_Color paleta[16]) {
    for (int i = 0; i < 16; i++) paleta[i] = {0, 0, 0, 255};
    if (!obraz) return;

    vector<Uint8> piksele;
    piksele.reserve((size_t)obraz->w * obraz->h);

    for (int y = 0; y < obraz->h; y++) {
        for (int x = 0; x < obraz->w; x++) {
            SDL_Color k = pobierzPiksel(obraz, x, y);
            Uint8 szary = (Uint8)round(0.299 * k.r + 0.587 * k.g + 0.114 * k.b);
            piksele.push_back(szary);
        }
    }

    if (piksele.empty()) return;

    sort(piksele.begin(), piksele.end());

    int ileKubelkow = 0;
    medianCutSzaryRek(piksele, 0, (int)piksele.size() - 1, 4, paleta, ileKubelkow);
}

void generujPaleteMedianCutKolor(SDL_Surface* obraz, SDL_Color paleta[16]) {
    for (int i = 0; i < 16; i++) paleta[i] = {0, 0, 0, 255};
    if (!obraz) return;

    vector<SDL_Color> piksele;
    piksele.reserve((size_t)obraz->w * obraz->h);

    for (int y = 0; y < obraz->h; y++) {
        for (int x = 0; x < obraz->w; x++) {
            piksele.push_back(pobierzPiksel(obraz, x, y));
        }
    }

    if (piksele.empty()) return;

    int ileKubelkow = 0;
    medianCutKolorRek(piksele, 0, (int)piksele.size() - 1, 4, paleta, ileKubelkow);
}

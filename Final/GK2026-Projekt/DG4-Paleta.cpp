#include "DG4-Paleta.h"
#include "DG4-Typy.h"
#include "DG4-Grafika.h"
#include "DG4-MedianCut.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace std;

static const int bayer4x4[4][4] = {
    { 6, 14,  8, 16},
    {10,  2, 12,  4},
    { 7, 15,  5, 13},
    {11,  3,  9,  1}
};

Uint8 przytnij255(double wartosc) {
    if (wartosc < 0.0) return 0;
    if (wartosc > 255.0) return 255;
    return (Uint8)round(wartosc);
}

static int kwantyzujBayer4x4(double wartosc, int maxPoziom, int x, int y) {
    if (wartosc >= 255.0) return maxPoziom;
    if (wartosc <= 0.0) return 0;

    double przedzial = 255.0 / maxPoziom;
    int baza = (int)(wartosc / przedzial);
    if (baza >= maxPoziom) return maxPoziom;

    double lokalna = wartosc - baza * przedzial;
    double p = przedzial / 16.0;

    return (lokalna < p * bayer4x4[y % 4][x % 4]) ? baza : (baza + 1);
}

Uint8 z24Kdo4K(SDL_Color kolor) {
    int r = (int)round(kolor.r * 3.0 / 255.0);
    int g = (int)round(kolor.g * 1.0 / 255.0);
    int b = (int)round(kolor.b * 1.0 / 255.0);
    return (Uint8)((r << 2) | (g << 1) | b);
}

SDL_Color z4Kdo24K(Uint8 kolor4bit) {
    SDL_Color k;
    int r = (kolor4bit & 0b00001100) >> 2;
    int g = (kolor4bit & 0b00000010) >> 1;
    int b = (kolor4bit & 0b00000001);
    k.r = (Uint8)(r * 85);  // 0, 85, 170, 255
    k.g = (Uint8)(g * 255); // 0, 255
    k.b = (Uint8)(b * 255); // 0, 255
    k.a = 255;
    return k;
}

Uint8 z24Kdo4S(SDL_Color kolor) {
    double Y = 0.299 * kolor.r + 0.587 * kolor.g + 0.114 * kolor.b;
    return (Uint8)round(Y * 15.0 / 255.0);
}

SDL_Color z4Sdo24K(Uint8 szary4bit) {
    Uint8 Y = (Uint8)((szary4bit & 0x0F) * 17); // 0, 17, 34, ..., 255
    return {Y, Y, Y, 255};
}

Uint8 z24Kdo4K_Bayer(SDL_Color kolor, int x, int y) {
    int r = kwantyzujBayer4x4(kolor.r, 3, x, y);
    int g = kwantyzujBayer4x4(kolor.g, 1, x, y);
    int b = kwantyzujBayer4x4(kolor.b, 1, x, y);
    return (Uint8)((r << 2) | (g << 1) | b);
}

Uint8 z24Kdo4S_Bayer(SDL_Color kolor, int x, int y) {
    double Y = 0.299 * kolor.r + 0.587 * kolor.g + 0.114 * kolor.b;
    return (Uint8)kwantyzujBayer4x4(Y, 15, x, y);
}

int znajdzSasiadaKolor(SDL_Color kolor, const SDL_Color paleta[16]) {
    int minDystans2 = 999999999;
    int minIndeks = 0;

    for (int i = 0; i < 16; i++) {
        int dr = (int)kolor.r - (int)paleta[i].r;
        int dg = (int)kolor.g - (int)paleta[i].g;
        int db = (int)kolor.b - (int)paleta[i].b;
        int dist2 = dr * dr + dg * dg + db * db;
        if (dist2 < minDystans2) {
            minDystans2 = dist2;
            minIndeks = i;
        }
    }
    return minIndeks;
}

int znajdzSasiadaSzary(Uint8 szary, const SDL_Color paleta[16]) {
    int minDystans = 999;
    int minIndeks = 0;

    for (int i = 0; i < 16; i++) {
        int dist = abs((int)szary - (int)paleta[i].r);
        if (dist < minDystans) {
            minDystans = dist;
            minIndeks = i;
        }
    }
    return minIndeks;
}

bool wykryjPalete16(SDL_Surface* obraz, SDL_Color paleta[16], int& ileUnikalnych) {
    ileUnikalnych = 0;
    for (int i = 0; i < 16; i++) paleta[i] = {0, 0, 0, 255};
    if (!obraz) return false;

    for (int y = 0; y < obraz->h; y++) {
        for (int x = 0; x < obraz->w; x++) {
            SDL_Color k = pobierzPiksel(obraz, x, y);
            bool istnieje = false;
            for (int i = 0; i < ileUnikalnych; i++) {
                if (paleta[i].r == k.r && paleta[i].g == k.g && paleta[i].b == k.b) {
                    istnieje = true;
                    break;
                }
            }
            if (!istnieje) {
                if (ileUnikalnych >= 16) {
                    return false;
                }
                paleta[ileUnikalnych++] = k;
            }
        }
    }
    return true;
}

static void zastosujFloydSteinberg(SDL_Surface* obraz, bool skalaSzarosci,
                                   const SDL_Color paleta[16], vector<Uint8>& indeksy) {
    int w = obraz->w;
    int h = obraz->h;

    if (skalaSzarosci) {
        vector<double> errY((size_t)w * h, 0.0);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                SDL_Color orig = pobierzPiksel(obraz, x, y);
                int pos = y * w + x;
                double Y = 0.299 * orig.r + 0.587 * orig.g + 0.114 * orig.b;
                Uint8 kandydat = przytnij255(Y + errY[pos]);

                int idx = znajdzSasiadaSzary(kandydat, paleta);
                indeksy[pos] = (Uint8)idx;

                double dY = (double)kandydat - (double)paleta[idx].r;

                if (x + 1 < w) errY[pos + 1] += dY * (7.0 / 16.0);
                if (y + 1 < h) {
                    if (x - 1 >= 0) errY[pos + w - 1] += dY * (3.0 / 16.0);
                    errY[pos + w] += dY * (5.0 / 16.0);
                    if (x + 1 < w) errY[pos + w + 1] += dY * (1.0 / 16.0);
                }
            }
        }
    } else {
        vector<double> errR((size_t)w * h, 0.0);
        vector<double> errG((size_t)w * h, 0.0);
        vector<double> errB((size_t)w * h, 0.0);

        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                SDL_Color orig = pobierzPiksel(obraz, x, y);
                int pos = y * w + x;

                SDL_Color kandydat = {
                    przytnij255(orig.r + errR[pos]),
                    przytnij255(orig.g + errG[pos]),
                    przytnij255(orig.b + errB[pos]),
                    255
                };

                int idx = znajdzSasiadaKolor(kandydat, paleta);
                indeksy[pos] = (Uint8)idx;

                double dr = (double)kandydat.r - (double)paleta[idx].r;
                double dg = (double)kandydat.g - (double)paleta[idx].g;
                double db = (double)kandydat.b - (double)paleta[idx].b;

                if (x + 1 < w) {
                    errR[pos + 1] += dr * (7.0 / 16.0);
                    errG[pos + 1] += dg * (7.0 / 16.0);
                    errB[pos + 1] += db * (7.0 / 16.0);
                }
                if (y + 1 < h) {
                    if (x - 1 >= 0) {
                        errR[pos + w - 1] += dr * (3.0 / 16.0);
                        errG[pos + w - 1] += dg * (3.0 / 16.0);
                        errB[pos + w - 1] += db * (3.0 / 16.0);
                    }
                    errR[pos + w] += dr * (5.0 / 16.0);
                    errG[pos + w] += dg * (5.0 / 16.0);
                    errB[pos + w] += db * (5.0 / 16.0);
                    if (x + 1 < w) {
                        errR[pos + w + 1] += dr * (1.0 / 16.0);
                        errG[pos + w + 1] += dg * (1.0 / 16.0);
                        errB[pos + w + 1] += db * (1.0 / 16.0);
                    }
                }
            }
        }
    }
}

bool kwantyzujObraz4Bit(SDL_Surface* obraz, Uint8 tryb, Uint8& dithering,
                        SDL_Color paleta[16], vector<Uint8>& indeksy) {
    int w = obraz->w;
    int h = obraz->h;
    indeksy.assign((size_t)w * h, 0);

    if (tryb == TRYB_NARZUCONA_KOLOR) {
        for (int i = 0; i < 16; i++) paleta[i] = z4Kdo24K((Uint8)i);
    } else if (tryb == TRYB_NARZUCONA_SZARA) {
        for (int i = 0; i < 16; i++) paleta[i] = z4Sdo24K((Uint8)i);
    } else if (tryb == TRYB_PALETA_WYKRYTA) {
        int ile = 0;
        if (!wykryjPalete16(obraz, paleta, ile)) {
            cout << "Blad: Obraz ma wiecej niz 16 unikalnych kolorow! "
                 << "Dla tego obrazu wybierz Tryb 5 (MedianCut kolor)." << endl;
            return false;
        }
        cout << "Wykryto palete bezstratna (" << ile << " kolorow <= 16)." << endl;
        if (dithering != DITHER_BRAK) {
            cout << "Uwaga: Tryb 3 (paleta wykryta) jest bezstratny - dithering wylaczony." << endl;
            dithering = DITHER_BRAK;
        }
    } else if (tryb == TRYB_MEDIANCUT_SZARA) {
        cout << "Generowanie 16-stopniowej palety szarosci (MedianCut)..." << endl;
        generujPaleteMedianCutSzary(obraz, paleta);
    } else if (tryb == TRYB_MEDIANCUT_KOLOR) {
        cout << "Generowanie 16-kolorowej palety dedykowanej (MedianCut)..." << endl;
        generujPaleteMedianCutKolor(obraz, paleta);
    } else {
        cout << "Nieznany tryb: " << (int)tryb << endl;
        return false;
    }

    if (dithering == DITHER_FLOYD_STEINBERG) {
        bool czySzary = (tryb == TRYB_NARZUCONA_SZARA || tryb == TRYB_MEDIANCUT_SZARA);
        zastosujFloydSteinberg(obraz, czySzary, paleta, indeksy);
        return true;
    }

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            SDL_Color k = pobierzPiksel(obraz, x, y);
            int pos = y * w + x;

            if (tryb == TRYB_NARZUCONA_KOLOR) {
                indeksy[pos] = (dithering == DITHER_BAYER_4X4)
                               ? z24Kdo4K_Bayer(k, x, y)
                               : z24Kdo4K(k);
            } else if (tryb == TRYB_NARZUCONA_SZARA) {
                indeksy[pos] = (dithering == DITHER_BAYER_4X4)
                               ? z24Kdo4S_Bayer(k, x, y)
                               : z24Kdo4S(k);
            } else if (tryb == TRYB_PALETA_WYKRYTA) {
                indeksy[pos] = (Uint8)znajdzSasiadaKolor(k, paleta);
            } else if (tryb == TRYB_MEDIANCUT_SZARA) {
                double Y = 0.299 * k.r + 0.587 * k.g + 0.114 * k.b;
                if (dithering == DITHER_BAYER_4X4) {
                    double offset = ((bayer4x4[y % 4][x % 4] - 8.5) / 16.0) * 17.0;
                    Y += offset;
                }
                indeksy[pos] = (Uint8)znajdzSasiadaSzary(przytnij255(Y), paleta);
            } else if (tryb == TRYB_MEDIANCUT_KOLOR) {
                SDL_Color kandydat = k;
                if (dithering == DITHER_BAYER_4X4) {
                    double offset = ((bayer4x4[y % 4][x % 4] - 8.5) / 16.0) * 48.0;
                    kandydat.r = przytnij255(k.r + offset);
                    kandydat.g = przytnij255(k.g + offset);
                    kandydat.b = przytnij255(k.b + offset);
                }
                indeksy[pos] = (Uint8)znajdzSasiadaKolor(kandydat, paleta);
            }
        }
    }

    return true;
}

SDL_Surface* odtworzPowierzchnie(int w, int h, const vector<Uint8>& indeksy,
                                 const SDL_Color paleta[16]) {
    SDL_Surface* wynik = utworzPowierzchnieRGB24(w, h);
    if (!wynik) return nullptr;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            Uint8 idx = indeksy[y * w + x] & 0x0F;
            SDL_Color k = paleta[idx];
            ustawPiksel(wynik, x, y, k.r, k.g, k.b);
        }
    }
    return wynik;
}

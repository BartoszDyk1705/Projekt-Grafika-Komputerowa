#include "DG4-Grafika.h"
#include <iostream>

using namespace std;

SDL_Surface* utworzPowierzchnieRGB24(int w, int h) {
    Uint32 rmask, gmask, bmask;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    rmask = 0xff0000;
    gmask = 0x00ff00;
    bmask = 0x0000ff;
#else
    rmask = 0x0000ff;
    gmask = 0x00ff00;
    bmask = 0xff0000;
#endif
    return SDL_CreateRGBSurface(0, w, h, 24, rmask, gmask, bmask, 0);
}

SDL_Surface* wczytajBMP24(const string& sciezka) {
    SDL_Surface* surowy = SDL_LoadBMP(sciezka.c_str());
    if (!surowy) {
        cout << "Blad wczytywania BMP (" << sciezka << "): " << SDL_GetError() << endl;
        return nullptr;
    }

    SDL_Surface* rgb24 = SDL_ConvertSurfaceFormat(surowy, SDL_PIXELFORMAT_RGB24, 0);
    SDL_FreeSurface(surowy);

    if (!rgb24) {
        cout << "Blad konwersji BMP do RGB24: " << SDL_GetError() << endl;
        return nullptr;
    }
    return rgb24;
}

bool zapiszBMP24(SDL_Surface* powierzchnia, const string& sciezka) {
    if (!powierzchnia) return false;
    if (SDL_SaveBMP(powierzchnia, sciezka.c_str()) != 0) {
        cout << "Blad zapisu BMP (" << sciezka << "): " << SDL_GetError() << endl;
        return false;
    }
    return true;
}

SDL_Color pobierzPiksel(SDL_Surface* powierzchnia, int x, int y) {
    SDL_Color kolor = {0, 0, 0, 255};
    if (!powierzchnia || x < 0 || x >= powierzchnia->w || y < 0 || y >= powierzchnia->h) {
        return kolor;
    }

    int bpp = powierzchnia->format->BytesPerPixel;
    Uint8* p = (Uint8*)powierzchnia->pixels + y * powierzchnia->pitch + x * bpp;
    Uint32 pixel = 0;

    switch (bpp) {
        case 1:
            pixel = *p;
            break;
        case 2:
            pixel = *(Uint16*)p;
            break;
        case 3:
            if (SDL_BYTEORDER == SDL_BIG_ENDIAN)
                pixel = (p[0] << 16) | (p[1] << 8) | p[2];
            else
                pixel = p[0] | (p[1] << 8) | (p[2] << 16);
            break;
        case 4:
            pixel = *(Uint32*)p;
            break;
    }

    SDL_GetRGB(pixel, powierzchnia->format, &kolor.r, &kolor.g, &kolor.b);
    return kolor;
}

void ustawPiksel(SDL_Surface* powierzchnia, int x, int y, Uint8 r, Uint8 g, Uint8 b) {
    if (!powierzchnia || x < 0 || x >= powierzchnia->w || y < 0 || y >= powierzchnia->h) {
        return;
    }

    Uint32 pixel = SDL_MapRGB(powierzchnia->format, r, g, b);
    int bpp = powierzchnia->format->BytesPerPixel;
    Uint8* p = (Uint8*)powierzchnia->pixels + y * powierzchnia->pitch + x * bpp;

    switch (bpp) {
        case 1:
            *p = (Uint8)pixel;
            break;
        case 2:
            *(Uint16*)p = (Uint16)pixel;
            break;
        case 3:
            if (SDL_BYTEORDER == SDL_BIG_ENDIAN) {
                p[0] = (pixel >> 16) & 0xff;
                p[1] = (pixel >> 8) & 0xff;
                p[2] = pixel & 0xff;
            } else {
                p[0] = pixel & 0xff;
                p[1] = (pixel >> 8) & 0xff;
                p[2] = (pixel >> 16) & 0xff;
            }
            break;
        case 4:
            *(Uint32*)p = pixel;
            break;
    }
}

void pokazPodglad(SDL_Surface* lewy, SDL_Surface* prawy, const string& tytul) {
    if (!lewy && !prawy) return;

    int w = 0, h = 0;
    if (lewy && prawy) {
        w = lewy->w + prawy->w;
        h = (lewy->h > prawy->h) ? lewy->h : prawy->h;
    } else if (lewy) {
        w = lewy->w;
        h = lewy->h;
    } else {
        w = prawy->w;
        h = prawy->h;
    }

    int skala = (w <= 640 && h <= 400) ? 2 : 1;
    int oknoW = w * skala;
    int oknoH = h * skala;
    if (oknoW > 1280) oknoW = 1280;
    if (oknoH > 720) oknoH = 720;

    SDL_Window* okno = SDL_CreateWindow(
        (tytul + " [wcisnij dowolny klawisz lub zamknij okno]").c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        oknoW, oknoH, SDL_WINDOW_SHOWN
    );
    if (!okno) {
        cout << "Nie udalo sie otworzyc okna podgladu: " << SDL_GetError() << endl;
        return;
    }

    SDL_Surface* ekran = SDL_GetWindowSurface(okno);
    SDL_FillRect(ekran, nullptr, SDL_MapRGB(ekran->format, 24, 24, 24));

    if (lewy && prawy) {
        SDL_Rect rLewy = {0, 0, oknoW / 2, oknoH};
        SDL_Rect rPrawy = {oknoW / 2, 0, oknoW / 2, oknoH};
        SDL_BlitScaled(lewy, nullptr, ekran, &rLewy);
        SDL_BlitScaled(prawy, nullptr, ekran, &rPrawy);
    } else {
        SDL_Surface* jedyny = lewy ? lewy : prawy;
        SDL_Rect rPelny = {0, 0, oknoW, oknoH};
        SDL_BlitScaled(jedyny, nullptr, ekran, &rPelny);
    }

    SDL_UpdateWindowSurface(okno);
    cout << "Otwarto podglad SDL2 (zamknij okno lub nacisnij klawisz w oknie podgladu)..." << endl;

    bool zamknij = false;
    SDL_Event ev;
    while (!zamknij && SDL_WaitEvent(&ev)) {
        if (ev.type == SDL_QUIT || ev.type == SDL_KEYDOWN) {
            zamknij = true;
        }
    }

    SDL_DestroyWindow(okno);
}

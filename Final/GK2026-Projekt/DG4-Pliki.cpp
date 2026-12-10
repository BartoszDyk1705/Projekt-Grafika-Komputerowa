#include "DG4-Pliki.h"
#include "DG4-Typy.h"
#include "DG4-Grafika.h"
#include "DG4-Paleta.h"
#include <fstream>
#include <iostream>
#include <vector>

using namespace std;

static bool trybWymagaPalety(Uint8 tryb) {
    return (tryb == TRYB_PALETA_WYKRYTA ||
            tryb == TRYB_MEDIANCUT_SZARA ||
            tryb == TRYB_MEDIANCUT_KOLOR);
}

bool konwertujBMPdoDG4(const string& plikWe, const string& plikWy,
                       Uint8 tryb, Uint8 dithering, bool pokazOknoPodgladu) {
    SDL_Surface* oryginal = wczytajBMP24(plikWe);
    if (!oryginal) return false;

    Uint16 w = (Uint16)oryginal->w;
    Uint16 h = (Uint16)oryginal->h;
    char id[2] = {'D', 'G'};

    SDL_Color paleta[16];
    vector<Uint8> indeksy;

    if (!kwantyzujObraz4Bit(oryginal, tryb, dithering, paleta, indeksy)) {
        SDL_FreeSurface(oryginal);
        return false;
    }

    Uint32 liczbaPasow = (w + 7) / 8;
    Uint32 rozmiarDanych = liczbaPasow * (Uint32)h * 4;

    ofstream wyjscie(plikWy, ios::binary);
    if (!wyjscie.is_open()) {
        cout << "Blad otwarcia pliku do zapisu: " << plikWy << endl;
        SDL_FreeSurface(oryginal);
        return false;
    }

    wyjscie.write(id, 2);
    wyjscie.write((char*)&w, sizeof(Uint16));
    wyjscie.write((char*)&h, sizeof(Uint16));
    wyjscie.write((char*)&tryb, sizeof(Uint8));
    wyjscie.write((char*)&dithering, sizeof(Uint8));
    wyjscie.write((char*)&rozmiarDanych, sizeof(Uint32));

    if (trybWymagaPalety(tryb)) {
        for (int i = 0; i < 16; i++) {
            Uint8 rgb[3] = {paleta[i].r, paleta[i].g, paleta[i].b};
            wyjscie.write((char*)rgb, 3);
        }
    }

    // 3. Zapis danych obrazu (offset 12 lub 60):
    //    pasy pionowe po 8 kolumn, pakowanie 8 pikseli 4-bit (A..H) -> 4 bajty
    for (int xBase = 0; xBase < w; xBase += 8) {
        for (int y = 0; y < h; y++) {
            Uint8 blok[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            for (int i = 0; i < 8; i++) {
                if (xBase + i < w) {
                    blok[i] = indeksy[y * w + (xBase + i)] & 0x0F;
                }
            }

            Uint8 spakowane[4] = {0, 0, 0, 0};
            for (int b = 0; b < 4; b++) {
                Uint8 bajt = 0;
                for (int i = 0; i < 8; i++) {
                    Uint8 bit = (blok[i] >> b) & 1;
                    bajt |= (Uint8)(bit << (7 - i));
                }
                spakowane[b] = bajt;
            }
            wyjscie.write((char*)spakowane, 4);
        }
    }

    long long calkowityRozmiar = wyjscie.tellp();
    wyjscie.close();

    cout << "Zapisano '" << plikWy << "' -> wymiary: " << w << "x" << h
         << ", tryb: " << (int)tryb
         << ", dithering: " << (int)dithering
         << ", dane: " << rozmiarDanych << " B"
         << ", caly plik: " << calkowityRozmiar << " B." << endl;

    if (pokazOknoPodgladu) {
        SDL_Surface* podglad = odtworzPowierzchnie(w, h, indeksy, paleta);
        pokazPodglad(oryginal, podglad, "BMP -> DG4 (Oryginal | Wynik 4-bit)");
        SDL_FreeSurface(podglad);
    }

    SDL_FreeSurface(oryginal);
    return true;
}

bool konwertujDG4doBMP(const string& plikWe, const string& plikWy, bool pokazOknoPodgladu) {
    ifstream wejscie(plikWe, ios::binary);
    if (!wejscie.is_open()) {
        cout << "Blad otwarcia pliku do odczytu: " << plikWe << endl;
        return false;
    }

    wejscie.seekg(0, ios::end);
    long long rozmiarPlikuNaDysku = wejscie.tellg();
    wejscie.seekg(0, ios::beg);

    if (rozmiarPlikuNaDysku < 12) {
        cout << "Blad: Plik jest uszkodzony (za maly na naglowek DG4)." << endl;
        wejscie.close();
        return false;
    }

    char id[2] = {0, 0};
    Uint16 w = 0, h = 0;
    Uint8 tryb = 0, dithering = 0;
    Uint32 rozmiarDanych = 0;

    wejscie.read(id, 2);
    wejscie.read((char*)&w, sizeof(Uint16));
    wejscie.read((char*)&h, sizeof(Uint16));
    wejscie.read((char*)&tryb, sizeof(Uint8));
    wejscie.read((char*)&dithering, sizeof(Uint8));
    wejscie.read((char*)&rozmiarDanych, sizeof(Uint32));

    if (id[0] != 'D' || id[1] != 'G') {
        cout << "Blad: Nieprawidlowy identyfikator pliku (oczekiwano 'DG')." << endl;
        wejscie.close();
        return false;
    }
    if (tryb < 1 || tryb > 5 || dithering > 2) {
        cout << "Blad: Nieprawidlowe metadane w naglowku (tryb/dithering)." << endl;
        wejscie.close();
        return false;
    }

    Uint32 rozmiarPalety = trybWymagaPalety(tryb) ? 48 : 0;
    Uint32 oczekiwaneDane = ((w + 7) / 8) * (Uint32)h * 4;
    long long oczekiwanyPlik = 12LL + rozmiarPalety + rozmiarDanych;

    if (rozmiarDanych != oczekiwaneDane || rozmiarPlikuNaDysku != oczekiwanyPlik) {
        cout << "Blad: Plik jest uszkodzony lub niekompletny!" << endl;
        cout << "  Naglowek wskazuje: " << rozmiarDanych << " B danych (oczekiwano: "
             << oczekiwaneDane << " B)." << endl;
        cout << "  Rozmiar pliku na dysku: " << rozmiarPlikuNaDysku
             << " B (oczekiwano: " << oczekiwanyPlik << " B)." << endl;
        wejscie.close();
        return false;
    }

    cout << "Naglowek poprawny -> id: DG, wymiary: " << w << "x" << h
         << ", tryb: " << (int)tryb
         << ", dithering: " << (int)dithering
         << ", rozmiar danych: " << rozmiarDanych << " B." << endl;

    SDL_Color paleta[16];
    if (trybWymagaPalety(tryb)) {
        for (int i = 0; i < 16; i++) {
            Uint8 rgb[3] = {0, 0, 0};
            wejscie.read((char*)rgb, 3);
            paleta[i] = {rgb[0], rgb[1], rgb[2], 255};
        }
    } else if (tryb == TRYB_NARZUCONA_KOLOR) {
        for (int i = 0; i < 16; i++) paleta[i] = z4Kdo24K((Uint8)i);
    } else {
        for (int i = 0; i < 16; i++) paleta[i] = z4Sdo24K((Uint8)i);
    }

    vector<Uint8> indeksy((size_t)w * h, 0);

    for (int xBase = 0; xBase < w; xBase += 8) {
        for (int y = 0; y < h; y++) {
            Uint8 spakowane[4] = {0, 0, 0, 0};
            wejscie.read((char*)spakowane, 4);

            for (int i = 0; i < 8; i++) {
                if (xBase + i < w) {
                    Uint8 wartosc4bit = 0;
                    for (int b = 0; b < 4; b++) {
                        Uint8 bit = (spakowane[b] >> (7 - i)) & 1;
                        wartosc4bit |= (Uint8)(bit << b);
                    }
                    indeksy[y * w + (xBase + i)] = wartosc4bit;
                }
            }
        }
    }
    wejscie.close();

    SDL_Surface* obraz = odtworzPowierzchnie(w, h, indeksy, paleta);
    if (!obraz) return false;

    bool ok = zapiszBMP24(obraz, plikWy);
    if (ok) {
        cout << "Pomyslnie zapisano plik BMP: '" << plikWy << "'." << endl;
    }

    if (pokazOknoPodgladu) {
        pokazPodglad(obraz, nullptr, "DG4 -> BMP (Odczytany obraz)");
    }

    SDL_FreeSurface(obraz);
    return ok;
}

#include <SDL2/SDL.h>
#include <iostream>
#include <limits>
#include <string>
#include "DG4-Typy.h"
#include "DG4-Pliki.h"

using namespace std;

static int wczytajLiczbe(const string& komunikat, int minWart, int maxWart) {
    int val = 0;
    while (true) {
        cout << komunikat;
        if (cin >> val && val >= minWart && val <= maxWart) {
            return val;
        }
        cout << "Niepoprawna wartosc. Podaj liczbe od " << minWart << " do " << maxWart << "." << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        cout << "Blad inicjalizacji SDL2: " << SDL_GetError() << endl;
        return 1;
    }

    int wybor = -1;
    while (wybor != 0) {
        cout << "\n================================================\n";
        cout << "  KONWERTER GRAFICZNY DG4 (TEMAT Z14 - 4-BIT)\n";
        cout << "================================================\n";
        cout << "1. Konwersja BMP -> DG4\n";
        cout << "2. Konwersja DG4 -> BMP\n";
        cout << "0. Wyjscie\n";
        wybor = wczytajLiczbe("Wybor: ", 0, 2);

        if (wybor == 1) {
            string plikWe, plikWy;
            cout << "Plik wejsciowy BMP (np. obrazek1.bmp): ";
            cin >> plikWe;
            cout << "Plik wyjsciowy DG4 (np. obrazek1.dg4): ";
            cin >> plikWy;

            cout << "\nTryb koloru (alfabet 4-bitowy / 16 barw):\n";
            cout << "  1 - Narzucona paleta kolorowa (RRGB 2-1-1)\n";
            cout << "  2 - Narzucona skala szarosci (16 odcieni)\n";
            cout << "  3 - Paleta wykryta (bezstratna, maks. 16 kolorow)\n";
            cout << "  4 - Dedykowana skala szarosci (MedianCut)\n";
            cout << "  5 - Dedykowana paleta kolorowa (MedianCut)\n";
            Uint8 tryb = (Uint8)wczytajLiczbe("Tryb [1-5]: ", 1, 5);

            Uint8 dithering = DITHER_BRAK;
            if (tryb != TRYB_PALETA_WYKRYTA) {
                cout << "\nDithering:\n";
                cout << "  0 - Brak ditheringu\n";
                cout << "  1 - Tablica Bayera 4x4\n";
                cout << "  2 - Algorytm Floyda-Steinberga\n";
                dithering = (Uint8)wczytajLiczbe("Dithering [0-2]: ", 0, 2);
            }

            int podglad = wczytajLiczbe("Pokazac podglad w oknie SDL2? (1=TAK, 0=NIE): ", 0, 1);

            konwertujBMPdoDG4(plikWe, plikWy, tryb, dithering, podglad != 0);
        } else if (wybor == 2) {
            string plikWe, plikWy;
            cout << "Plik wejsciowy DG4 (np. obrazek1.dg4): ";
            cin >> plikWe;
            cout << "Plik wyjsciowy BMP (np. wynik.bmp): ";
            cin >> plikWy;

            int podglad = wczytajLiczbe("Pokazac podglad w oknie SDL2? (1=TAK, 0=NIE): ", 0, 1);

            konwertujDG4doBMP(plikWe, plikWy, podglad != 0);
        }
    }

    SDL_Quit();
    return 0;
}

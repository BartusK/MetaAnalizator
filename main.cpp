#include <iostream>
#include <fstream>
#include <vector>

using namespace std;

int main() {
    // 1. Pobranie nazwy pliku od użytkownika
    string sciezkaDoPliku;
    cout << "Podaj nazwe pliku lub sciezke do zdjecia: ";
    cin >> sciezkaDoPliku;

    // 2. Otwarcie pliku w trybie binarnym
    ifstream plik(sciezkaDoPliku, ios::binary);

    // 3. Sprawdzenie, czy plik w ogóle istnieje
    if (!plik) {
        cout << "[BŁĄD] Nie mozna otworzyc pliku! Sprawdz nazwe.\n";
        return 1;
    }

    // 4. Pomiar rozmiaru pliku przy pomocy kursora
    plik.seekg(0, ios::end);
    streamsize rozmiarPliku = plik.tellg();
    plik.seekg(0, ios::beg); // Powrót kursora na początek przed czytaniem

    // 5. Przygotowanie wektora w RAM i wczytanie surowych bajtów
    vector<unsigned char> bajty(rozmiarPliku);
    plik.read(reinterpret_cast<char*>(bajty.data()), rozmiarPliku);
    plik.close(); // Bezpieczne odłączenie pliku z dysku

    cout << "[SUKCES] Wczytano " << bajty.size() << " bajtow do pamieci RAM.\n";

    // 6. Test bezpieczeństwa: Czy plik nie jest za mały
    if (bajty.size() < 4) {
        cout << "[BŁĄD] Plik jest za maly, aby byc poprawnym zdjeciem!\n";
        return 1;
    }

    // 7. Sprawdzenie Magic Number formatu JPEG (FF D8)
    if (bajty[0] == 0xFF && bajty[1] == 0xD8) {
        cout << "[INFO] Wykryto naglowek formatu JPEG (SOI: FF D8).\n";

        cout << "\n--- ROZPOCZYNAMY SKANOWANIE MARKEROW ---\n";

        // 8. Pętla przeszukująca strukturę pliku bajt po bajcie
        for (size_t i = 2; i < bajty.size() - 1; i++) {
            // Szukamy bajtu 0xFF, ignorując wypychające zera (0x00) i podwójne FF
            if (bajty[i] == 0xFF && bajty[i + 1] != 0x00 && bajty[i + 1] != 0xFF) {

                unsigned char marker = bajty[i + 1];
                cout << "Pozycja: " << i << " -> Marker: FF " << hex << (int)marker << dec << " | Znaczenie: ";

                // 9. Analiza i interpretacja znalezionych markerów
                switch (marker) {
                case 0xE0: cout << "APP0 (Sekcja wymiany JFIF / Informacje o pliku)\n"; break;
                case 0xE1: cout << "APP1 (Sekcja EXIF / Metadane aparatu, GPS, data)\n"; break;
                case 0xC0: {
                    cout << "SOF0 (Start of Frame / Rozmiar obrazu - Baseline)\n";
                    // Wyciąganie rozdzielczości za pomocą przesunięć bitowych
                    if (i + 8 < bajty.size()) {
                        int wysokosc = (bajty[i + 5] << 8) | bajty[i + 6];
                        int szerokosc = (bajty[i + 7] << 8) | bajty[i + 8];
                        cout << "          ---> WYMIARY: " << szerokosc << "x" << wysokosc << " pikseli\n";
                    }
                    break;
                }
                case 0xC2: cout << "SOF2 (Start of Frame / Kompresja Progressive)\n"; break;
                case 0xC4: cout << "DHT (Definicja tablic Huffmana - tabele kodowania)\n"; break;
                case 0xDB: cout << "DQT (Definicja tablic kwantyzacji - jakosc kompresji)\n"; break;
                case 0xDA: cout << "SOS (Start of Scan / Poczatek skompresowanych danych pikseli)\n"; break;
                case 0xD9: cout << "EOI (End of Image / Koniec pliku JPEG)\n"; break;
                default:   cout << "Inny marker (Nieznany lub rzadki)\n"; break;
                }
            }
        }
        cout << "--- ZAKONCZONO SKANOWANIE ---\n\n";

    }
    else {
        cout << "[OSTRZEŻENIE] To nie jest poprawny plik JPEG (brak naglowka FF D8)!\n";
    }

    return 0;
}
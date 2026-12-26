# AGA po r13, 26 grudnia 2026

Wersja robocza SDL 1.2.15 na bazie `d837113`. Testy wykonano na Workbenchu 3.1 w WinUAE 6.0.2, z wyłączonym JIT. [Sterownik](../../video/amigaos/SDL_aga.c) · [Test odczytu pikseli](../../tests/aga.c) · [Odtworzenie testów](../../docs/Classic-68k.md)

## Zmiany

- Kalms przelicza także częściowe aktualizacje. Na krawędziach sterownik zachowuje bity spoza zgłoszonego prostokąta.
- Opcja `Set SDL_AMIGA_C2P bm_040` włącza pętlę z odczytem wyprzedzającym na 68040/060. Ostatnie 32 piksele są odczytywane bez wyprzedzenia. Domyślna pozostaje pętla `bm`.
- Na żądanie `SDL_DOUBLEBUF` sterownik próbuje przydzielić dwie strony Intuition i dwa bufory aplikacji. Po zamianie czeka na komunikaty wyświetlenia i bezpiecznego ponownego użycia poprzedniej strony.
- Testy obejmują zmianę trybu, odmowę zamiany stron przy zablokowanej powierzchni oraz zasłonięcie okna i ponowienie prezentacji.
- Profil NTSC sprawdza także 640×200 bez przeplotu.

## Pełna klatka w PAL

[Czasy wszystkich siedmiu trybów](c2p.csv) · [Metoda pomiaru](../../docs/C2P.md) · [Klient](../../tests/c2p-modes.c)

Mediany pięciu wywołań `SDL_Flip` po rozgrzaniu w ms. Jeden plik C2PBench z biblioteką statyczną SoftFloat, pojedyncza strona, 8 bitów, źródło w Fast RAM i płaszczyzny w Chip RAM. Profile z ustawieniem 50 MHz, `cpu_speed=real`, dokładnym taktowaniem CPU, pamięci i blittera.

| Profil | Obraz | bm | bm_040 | Spadek czasu |
|---|---|---:|---:|---:|
| 68040 | 320×200 | 35,60 | 34,17 | 4,03% |
| 68040 | 640×400 | 156,68 | 153,96 | 1,74% |
| 68060 | 320×200 | 35,56 | 34,73 | 2,35% |
| 68060 | 640×400 | 156,41 | 154,03 | 1,52% |

W czternastu porównaniach różnica median wyniosła od 0,55% do 4,03%. Rozrzut części próbek jest porównywalny z różnicą między pętlami. W [badaniu r13](../2026-12-26-c2p/) zegary 040 i 060 w WinUAE nie skalowały się wiarygodnie. Do decyzji o automatycznym wyborze nadal potrzebne są pomiary na kartach fizycznych.

## Częściowe aktualizacje

[Wszystkie przebiegi](updates.csv) · [Domyślna ścieżka](classic-AGA/aga-static.log) · [Ścieżka systemowa](classic-AGA/aga-system-static.log)

Przykład z profilu 68060 z FPU, PAL 320×200, `cpu_speed=max`, bez dokładnego taktowania, klient statyczny. Czasy w ms na jedno wywołanie `SDL_UpdateRects` z oczekiwaniem na blitter. Każda seria trwała co najmniej 200 ms. Wynik obliczono jako czas serii podzielony przez liczbę wywołań. Tempo profilu zależy od obciążenia hosta.

| Prostokąt | Początek | bm | system | Iloraz system / bm |
|---|---|---:|---:|---:|
| 320×64 | 0, 16 | 1,56 | 4,26 | 2,73 |
| 128×64 | 32, 32 | 0,93 | 1,86 | 2,00 |
| 259×64 | 7, 16 | 2,48 | 3,56 | 1,44 |

Test kontroluje indeksy kolorów w RPort dla 36 wierszy z różnymi granicami, pikseli poza aktualizacją, prostokątów przyciętych na krawędzi i zasłoniętego okna. Sprawdza też format, pitch, paletę oraz powrót z 640×400 do 320×200.

## Dwie strony i regresja

Klienci static i shared uruchamiali się w trzech konfiguracjach z wyłączoną kartą RTG. [PAL 68060 z FPU](classic-AGA/aga-shared.log), [NTSC 68060 z FPU](classic-AGA-NTSC/aga-shared.log) i [PAL 68020 SoftFloat](classic-AGA-Soft/aga-shared.log) używały ustawienia `cpu_speed=max`. Na 68020 żądanie `bm_040` pozostawia zwykły `bm`. Logi NTSC pokazują identyfikatory 00011000, 00019000 oraz 00019004.

Każdy przebieg testu AGA sprawdza po dziewięć zamian w 320×200 i 640×400. Klient odczytuje widoczny piksel, ostatni piksel, wskaźnik bitmapy w ViewPort oraz poprzednią zawartość strony aplikacji. Czas tych prób obejmuje wypełnienie, odczyt, konwersję i synchronizację. Nie jest to pomiar FPS gry. Dla 319×199 z pitch 320 klient sprawdza powrót do pojedynczego bufora.

[Regresja RTG](comparison.json) obejmuje 1910 przypadków i dziewięć zgodnych sum pikseli. Wspólne funkcje zamiany stron przeszły próby [static](page-flip-static.log) i [shared](page-flip-shared.log). [Regresja SoftFloat](classic-Soft/sdl-tests.log) została wykonana na profilu 68020 bez FPU.

Zestaw do pomiarów sprzętowych powstaje poleceniem `python tests/package-classic.py`. [Instrukcja dla testerów](../../tests/classic-readme.txt) opisuje ustawienia i zapis logów. Testy nie obejmują fizycznego toru wideo, pełnej gry, kontrolerów USB ani pomiarów na PiStorm lub Vampire.

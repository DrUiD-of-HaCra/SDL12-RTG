# Gry na AGA i pomiary RTG po r13

26 grudnia 2026. Lokalna wersja rozwojowa SDL 1.2.15. [Instrukcja odtworzenia](../../docs/Classic-68k.md) · [Dane gier](games.csv) · [Porównanie RTG](rtg.csv)

## Zmiany

- Biblioteka kopiuje zgodne powierzchnie o ciągłych wierszach w jednym wywołaniu. Dla różnych odstępów między wierszami zachowuje kopiowanie wierszami. Nakładające się prostokąty na jednej powierzchni obsługuje dotychczasowy kod.
- Konwersja RGB565 → BGRX w wersji 68k korzysta z dwóch tablic po 256 słów 32-bitowych. Weryfikacja obejmuje wszystkie 65 536 kolorów i sprawdza piksele poza prostokątem.
- Opcja `-AMMX` tworzy osobny zestaw bibliotek. Wyrównane bloki po 32 bajty można kopiować instrukcjami LOAD i STORE na AC68080 z AMMX.
- Testy sprzętowe sprawdzają 14 kombinacji rozmiaru i wyrównania, w tym początek obszaru, końcówkę i sąsiednie bajty. Oddzielny pomiar używa dwóch wyrównanych buforów 320×200×32.

## Gry na AGA

Kod dwóch gier Jasona Pepasa na licencji MIT pochodzi z [Snake](https://gist.github.com/cellularmitosis/6e54ea6d0965bff16ac947c19bc06d3c) i [Gravity](https://gist.github.com/cellularmitosis/3249c675314c97f97e60ea6546f21354). [Skrypt](../../tests/build-aga-games.ps1) sprawdza sumy źródeł. [Klient](../../tests/aga-games.c) używa funkcji gier `init`, `update` i `draw` z trybami pełnoekranowymi AGA 8 bitów. Rozmiar planszy i pozycja startowa Snake są dobrane do testu. Gravity zachowuje oryginalną fizykę i restart po opuszczeniu ekranu. W kolejce SDL umieszczono syntetyczne zdarzenia klawiatury i myszy.

WinUAE 6.0.2, Workbench 3.1, PAL, bez RTG, JIT wyłączony, `cpu_speed=max`. Klienci statyczni skompilowani z `-O2 -mcpu=68020 -mcrt=nix20`, z FPU dla profilu 68060 i SoftFloat dla profilu 68020. Kod gier spoza repozytorium pozostaje lokalnie w katalogu budowania. Logi i sumy są w [katalogu 68060](classic-AGA-Games/) i [katalogu 68020](classic-AGA-Soft-Games/).

Ważne ograniczenie w Gravity. Wariant SoftFloat z oryginalnym typem `float` zatrzymywał się przy pierwszym kroku ruchu. W diagnostycznym programie przed `SDL_Init` ostatnim komunikatem było wejście do mnożenia dwóch zmiennych `volatile float` o wartości 159. Ślad obejmuje [wcześniejszą próbę w grze](first-math.log) i [próbę przed inicjalizacją SDL](basic-math.log). Nie rozstrzygają one przyczyny w systemie lub runtime. W końcowym teście 68020 tylko dla Gravity zastosowano `GAME_SOFT_DOUBLE`, który przełącza współrzędne, arytmetykę i trygonometrię tej gry na `double`. Biblioteka SDL i Snake pozostały bez tej zmiany.

Średnia liczba iteracji na sekundę po rozgrzewce, bez ogranicznika tempa. Pomiar obejmuje 48 wywołań logiki i rysowania wraz z prezentacją. Dwie strony oznaczają także czekanie na Intuition. Wynik przy jednej stronie może przekroczyć częstotliwość odświeżania PAL. Nie jest to liczba kompletnych klatek widzianych na monitorze. Wartości zależą od obciążenia hosta i nie odpowiadają zegarom fizycznych procesorów.

| CPU w WinUAE | Gra | 320×200 jedna | 320×200 dwie | 640×400 jedna | 640×400 dwie |
|---|---|---:|---:|---:|---:|
| 68060 | Snake | 142,01 | 25,13 | 46,47 | 19,83 |
| 68060 | Gravity | 191,24 | 25,09 | 45,98 | 21,81 |
| 68020 | Snake | 200,00 | 25,13 | 53,99 | 21,07 |
| 68020 | Gravity | 150,94 | 25,09 | 50,42 | 25,28 |

Dla każdej gry i rozdzielczości sumy zgadzały się również między profilami CPU. W każdej parze sprawdzono sumy obrazu w RAM i próbki pikseli w RPort dla czterech klatek rozgrzewki i ostatniej klatki. Odczyty wykonano poza pomiarem. [Porównanie logów](../../tests/compare_aga_games.py) odrzuca błędne pary, zły tryb i niepełny przebieg.

## Optymalizacje wspólne dla PiStorm i Vampire

Przed i po zmianie użyto tego samego klienta [accelerator](../../tests/accelerator.c) z osobnymi pętlami kopiowania, prezentacji i obu operacji razem. Dodatkowe testy wyrównania dodano po serii porównawczej. Każda pętla trwała co najmniej 400 ms. Poniżej podano wynik dla kopii i prezentacji razem, w ms na operację dla 320×200, w oknie Workbencha z P96 BGRA32. Liczby obliczono bezpośrednio z liczby iteracji i czasu tej pętli.

| Profil | Klient | RGB565 przed | RGB565 po | 32 bity przed | 32 bity po |
|---|---|---:|---:|---:|---:|
| PiStorm3 | static | 24,47 | 17,57 | 3,13 | 2,82 |
| PiStorm3 | shared | 24,35 | 17,65 | 3,13 | 2,82 |
| PiStorm4B | static | 23,88 | 17,29 | 3,11 | 2,80 |
| PiStorm4B | shared | 24,24 | 17,57 | 3,11 | 2,80 |
| V4 | static | 19,76 | 16,64 | 2,95 | 2,71 |
| V4 | shared | 18,82 | 16,83 | 2,96 | 2,72 |

Zapisano [przebiegi wyjściowe](before/) i [przebiegi po zmianie](after/). W każdej parze zastosowano zwykły kod 68k bez AMMX. Trzy konfiguracje WinUAE korzystają z 68060 z FPU, JIT 0, `cpu_speed=max` i różnych ustawień `cpu_throttle`. Są to pojedyncze serie czasowe. Drobne różnice mogą wynikać z tempa hosta. Przykładowo sama prezentacja RGB565 w V4 shared wzrosła z 16,16 do 16,36 ms. Pełny przebieg z kopią skrócił się o 10,55%. Zmiany czasu samej prezentacji 32-bitowej mieściły się między spadkiem o 1,35% a wzrostem o 2,18%.

## Granice weryfikacji

Próby z [biblioteką AMMX na profilu V4](classic-V4-AMMX/) i [wersją SoftFloat na 68020](classic-Soft-AMMX/) potwierdzają wybór kodu zastępczego przy `attn080=0`. Zestaw [PiStorm4B](classic-PiStorm4B/) używa zwykłej biblioteki. [Regresja RTG](regression/comparison.json) obejmuje 1910 przypadków i dziewięć sum pikseli.

Sprawdzono kompilację i obecność sekwencji AMMX w wyspecjalizowanych archiwach, bibliotekach resident i klientach statycznych. WinUAE nie wykonał tej sekwencji. Zysk na sprzęcie wymaga pomiaru na Emu68 i AC68080. [Instrukcja sprzętowa](../../tests/classic-readme.txt) opisuje test porównawczy z tego samego zestawu binariów. Pakiet można wygenerować lokalnie przez `python tests/package-classic.py --ammx` po zbudowaniu wariantów opisanych w dokumentacji.

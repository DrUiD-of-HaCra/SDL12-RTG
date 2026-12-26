# Pomiar C2P dla AGA w SDL 1.2.15

## Wariant rozwojowy po r13

[Porównanie ścieżek wewnątrz SDL_Flip](../validation/2026-12-26-aga-r14/) obejmuje ten sam plik wykonywalny, siedem rozmiarów ekranu i po pięć próbek na tryb. Zmienna `SDL_AMIGA_C2P` jest odczytywana przy inicjalizacji.

- Domyślny `bm` działa od 68020. Obsługuje także prostokąty. Pełne pasy ekranu można przeliczyć jednym wywołaniem. Węższe bloki są konwertowane wierszami. Dla niepełnego słowa sterownik przelicza 32 piksele do lokalnej tablicy, po czym łączy wskazane bity z poprzednią zawartością każdej z ośmiu płaszczyzn.
- `Set SDL_AMIGA_C2P bm_040` włącza drugą pętlę na 68040 i 68060. Oryginał Kalmsa odczytuje z wyprzedzeniem bajty 32 i 48 względem początku bloku. Adaptacja wyłącza te odczyty w ostatnim bloku. Pojedynczy blok przechodzi przez `bm`. Kod nie wymaga dodatkowego miejsca za buforem pikseli.
- `Set SDL_AMIGA_C2P system` zachowuje punkt odniesienia z graphics.library. Przy zasłoniętym oknie pojedynczego bufora SDL korzysta z RPort i przycinania systemowego. Dwie strony wymagają pełnej widoczności podczas zamiany.

W katalogu projektu przebieg dla obu procesorów można powtórzyć po zbudowaniu biblioteki SoftFloat.

```powershell
.\tests\build-c2p.ps1 -Phase after
foreach ( $cpu in @( '68040', '68060' ) )
{
    foreach ( $phase in @( 'bm', 'bm_040' ) )
    {
        .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu -MHz 50 -Phase $phase
    }
}
```

## Integracja r13 z 26 grudnia 2026

[Wyniki 320 i 640 pikseli](../validation/2026-12-26-c2p/README.md) · [Przed integracją](../validation/2026-12-26-c2p/before.csv) · [Porównanie SDL_Flip](../validation/2026-12-26-c2p/comparison.csv)

Warianty static i shared z FPU oraz SoftFloat zawierają [adaptację procedury Kalmsa](../video/amigaos/SDL_aga_kalms.s). Wykorzystuje ona obie pętle `c2p1x1_8_c5_bm` dla płaszczyzn bez dodatkowego odstępu między wierszami. Kod przyjmuje argumenty ze stosu GCC, zaczyna w punkcie (0, 0) i nie potrzebuje bufora pomocniczego. Koniec odczytu wypada na ostatnim bloku 32 pikseli. Wariant `bm_040` z odczytem wyprzedzającym pozostaje tylko w benchmarku.

[Sterownik AGA](../video/amigaos/SDL_aga.c) używa konwertera przy pełnej aktualizacji z ciągłego bufora 8-bitowego o szerokości podzielnej przez 32. Pod blokadą warstwy sprawdza widoczność okna, przed zapisem czeka na blitter. Gdy układ pamięci lub widoczność nie pozwalają na bezpośredni zapis, korzysta z graphics.library. Polecenie `Set SDL_AMIGA_C2P system` przed inicjalizacją SDL wymusza ścieżkę systemową, a `Unset SDL_AMIGA_C2P` przywraca domyślną przy następnym starcie.

## Pierwszy test przed integracją

[Surowe logi, ustawienia emulatora i sumy SHA-256](../validation/2026-12-25-c2p/) · [Czasy w ms](../validation/2026-12-25-c2p/timings.csv)

## Wynik z 25 grudnia 2026

Wszystkie sześć konwerterów przeszło kontrolę obrazu na czterech modelach CPU w obu trybach. Przy zapisie na ekran najkrótszą medianę w każdym z ośmiu porównań uzyskał `c2p1x1_8_c5_bm`. Wyniki poniżej pochodzą z wcześniejszego testu z maksymalną prędkością emulatora.

Mediany w ms na klatkę z powtórki przy jednym uruchomionym WinUAE. WCP oznacza `WriteChunkyPixels`. Kolumny od Flip do bm_040 dotyczą ekranu. Ostatnia kolumna dzieli czas Flip przez czas bm na ekranie.

| CPU | Tryb | Flip | WCP | bm | bm_040 | bm Fast | bm Chip | Kopia do Chip | Flip / bm |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 320×200 | 13,57 | 13,25 | 4,14 | 5,01 | 4,50 | 4,32 | 0,24 | 3,28× |
| 68020 | 320×256 | 15,73 | 16,76 | 5,34 | 6,55 | 5,60 | 5,63 | 0,29 | 2,95× |
| 68030 | 320×200 | 14,46 | 14,40 | 5,00 | 5,78 | 4,78 | 4,79 | 0,42 | 2,89× |
| 68030 | 320×256 | 19,46 | 19,73 | 6,53 | 7,79 | 7,43 | 8,41 | 0,56 | 2,98× |
| 68040 | 320×200 | 13,83 | 13,52 | 4,68 | 4,85 | 4,84 | 4,82 | 0,26 | 2,95× |
| 68040 | 320×256 | 17,49 | 17,05 | 6,11 | 6,34 | 6,14 | 6,25 | 0,32 | 2,86× |
| 68060 | 320×200 | 15,03 | 14,12 | 5,29 | 5,72 | 5,59 | 6,00 | 0,26 | 2,84× |
| 68060 | 320×256 | 19,73 | 19,72 | 7,19 | 7,77 | 7,78 | 7,45 | 0,32 | 2,74× |

W pierwszym przebiegu równolegle działał inny emulator. [Dodatkowy log 68020](../validation/2026-12-25-c2p/classic-C2P-68020/separate-planes.log) dokumentuje rozdzielone płaszczyzny przy 320×200. Druga zaczynała się 142 728 bajtów po pierwszej, a trzecia 8 000 bajtów po drugiej. Oba warianty `bitmap` poprawnie wyświetliły obraz. W powtórce płaszczyzny leżały kolejno w pamięci. Wyniki pierwszego przebiegu pominięto w tabeli i CSV.

## Konfiguracja

Ten sam statyczny `C2PBench` z `libSDL-68020-soft.a` działa na czterech profilach WinUAE z AGA, Kickstartem 3.1, 2 MiB Chip RAM i 128 MiB Z3 Fast RAM. Wszystkie używają `cpu_speed=max`, `cachesize=0` (JIT wyłączony), `cycle_exact=false` i `gfxcard_size=0`. Zegar EClock ma 709 379 Hz. Wyniki pozwalają porównać metody w danym przebiegu emulatora. Nie odwzorowują taktowania kart procesorowych ani przepustowości Chip RAM fizycznej Amigi.

Program skompilowano z `-mcpu=68020 -msoft-float -mcrt=nix20`. Konwertery wykonują operacje całkowitoliczbowe. W kodzie rozruchowym klienta `___initlibraries` sprawdza bit `AFB_68881` przed zerowaniem FPCR i FPSR przez dwie instrukcje `fmove.l`. W profilach 68020 i 68030 ustawiono `fpu_model=0`, a odczytane `AttnFlags` wynosiły odpowiednio `0003` i `0007`. W profilach 68040 i 68060 FPU było włączone.

## Co sprawdza klient

- `screen` mierzy pełną klatkę 320×200 lub 320×256 na prywatnym ekranie AGA o głębi 8 bitów. Porównuje `SDL_Flip`, samo `WriteChunkyPixels` i bezpośredni zapis przez `bm` oraz `bm_040`. Do każdej próby ekranowej wlicza `WaitBlit`. Pomija generowanie obrazu, zmianę palety i oczekiwanie na synchronizację pionową.
- `fast` mierzy konwersję C2P wraz z zapisem wyniku do Fast RAM. Jest przybliżeniem kosztu konwersji bez dostępu do Chip RAM.
- `chip` mierzy C2P z bezpośrednim zapisem do oddzielnego bufora w Chip RAM. Próba `copy` kopiuje gotowy obraz planarny z Fast do Chip przez osiem wywołań `memcpy`. To pomiar osobnej operacji. Czasów `fast` i `copy` nie należy dodawać w celu oszacowania konwersji bezpośredniej.
- W buforach testowych wiersz zajmuje 40 bajtów, a początki kolejnych płaszczyzn dzieli 10 240 bajtów. W trybie 200 linii test sprawdza również nienaruszone przerwy. Warianty `normal` wymagają regularnego układu, więc dostają tylko kontrolowane bufory. Warianty `bitmap` czytają adresy płaszczyzn oraz `BytesPerRow` z systemowej struktury `BitMap`.
- Każda seria zaczyna się od wyczyszczenia celu i jednej konwersji rozgrzewkowej. Przed pomiarem i po nim klient porównuje każdą linię ośmiu płaszczyzn z wzorcem wyliczonym bit po bicie. Sprawdza też 33 odczyty `ReadPixel` na ekranie lub znaczniki po obu stronach bufora. Losowanie deterministyczne daje wszystkim metodom identyczne piksele. SDL używa swojego bufora w Fast RAM.
- Pięć serii w naprzemiennej kolejności, każda po co najmniej 50 ms według `ReadEClock` lub do 512 klatek. W logu `TIME` podaje wysokość, metodę, cel, numer serii, liczbę klatek i czas serii w taktach. CSV zawiera medianę, minimum i maksimum ze średnich czasów jednej klatki w seriach.

## Źródła i ograniczenia

Mikael Kalms w [sekcji Legal](https://github.com/Kalmalyzer/kalms-c2p/blob/d8ecf79a3325615305dd800ae7704b518e0d9dda/readme.txt#L43-L56) oznaczył pliki spoza `others/` jako public domain. Dopuszcza modyfikację, redystrybucję i zastosowania komercyjne. Test korzysta wyłącznie z `normal/c2p1x1_8_c5_{gen,030,030_2,040}.s` i `bitmap/c2p1x1_8_c5_{bm,bm_040}.s`. Oryginalne procedury były linkowane wyłącznie do klienta pomiarowego.

- Adapter wywołuje zwykłe `_init` dla wariantów liniowych. Pomija `_smcinit`. Rozmiar płaszczyzny jest ustalony przy składaniu. Wariant `030_2` używa dodatkowego bufora roboczego.
- Część pętli odczytuje dane z wyprzedzeniem. Test rezerwuje 64 dodatkowe bajty za źródłem i zwiększa `CHUNKYYMAX` do 258 dla bufora roboczego.
- Warianty `bitmap` wymagają szerokości podzielnej przez 32, pozycji X podzielnej przez 8 i ciągłych wierszy wejściowych. Bezpośredni zapis omija obsługę warstw i przycinanie przez system. Wyniki dotyczą pełnych, niezasłoniętych klatek. Dla dowolnych prostokątów, skoku wiersza lub innego układu okna trzeba zachować obecną ścieżkę systemową.

## Powtórzenie testu

W PowerShellu z katalogu projektu, przy przygotowanej maszynie SDL z `tests/run-tests.ps1` i Gicie w PATH, wykonaj poniższe polecenia. Profil `Amiga SDL FORK TEST C2P` korzysta z osobnej kopii DH0 w `dev/sdl-c2p-machine`.

```powershell
git clone https://github.com/Kalmalyzer/kalms-c2p.git build/kalms-c2p
git -C build/kalms-c2p checkout --detach d8ecf79a3325615305dd800ae7704b518e0d9dda
.\build.ps1 -SoftFloat
.\tests\build-c2p.ps1
foreach ( $cpu in @( '68060', '68020', '68030', '68040' ) )
{
    .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu
}
python tests/compare_c2p.py
```

Na Amidze z AGA, AmigaOS 3.1, Fast RAM i procesorem 68020 lub nowszym skopiuj plik `build/c2p/C2PBench` i uruchom go w AmigaShell. Zapisz model CPU, taktowanie, typ pamięci, ustawienia cache i konfigurację rozszerzeń razem z logiem.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
C2PBench >RAM:C2P.log
Unset SDL_VIDEODRIVER
```

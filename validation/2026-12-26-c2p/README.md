# Kalms w SDL 1.2.15 dla AGA, 26 grudnia 2026

[Wyniki sprzed integracji](before.csv) · [Porównanie przed i po](comparison.csv) · [Opis integracji](../../docs/C2P.md) · [Kod klienta](../../tests/c2p-modes.c)

Po integracji `SDL_Flip` przesyłał obraz od 2,16 do 3,63 razy szybciej w 56 porównaniach w WinUAE. Wybrany wariant `bm` był wyraźnie szybszy od `bm_040` na 68020 i 68030, a przy końcu obrazu odczytuje wyłącznie bajty należące do klatki.

**Ograniczenie 68040 i 68060.** WinUAE 6.0.2 raportował zadane częstotliwości, ale niezależna pętla kontrolna trwała prawie tyle samo przy 25, 50, 66 i 100 MHz. Wyniki tych wierszy pozwalają sprawdzić poprawność i porównać obie ścieżki emulatora. Nie można z nich wywnioskować wydajności kart o takich zegarach. Na 68030 zmiana częstotliwości wpłynęła na pomiar. Dla 68020 zmierzono jeden profil z pamięcią Fast. Wszystkie liczby pochodzą z emulatora.

## Czas prezentacji po integracji w ms

| CPU | MHz w profilu | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 61,73 | 73,85 | 78,53 | 156,17 | 245,03 | 293,80 | 314,02 |
| 68030 | 33 | 27,75 | 33,33 | 35,97 | 79,90 | 118,56 | 147,16 | 159,56 |
| 68030 | 50 | 19,06 | 23,51 | 25,29 | 56,25 | 82,59 | 103,67 | 112,28 |
| 68040 | 25 | 35,67 | 43,29 | 46,41 | 105,39 | 156,44 | 194,51 | 210,29 |
| 68040 | 50 | 35,67 | 43,31 | 46,44 | 105,37 | 156,48 | 194,21 | 210,48 |
| 68060 | 50 | 35,62 | 43,31 | 46,64 | 105,37 | 156,43 | 194,44 | 210,24 |
| 68060 | 66 | 35,68 | 43,44 | 46,55 | 105,36 | 156,51 | 194,44 | 210,24 |
| 68060 | 100 | 35,79 | 43,27 | 46,43 | 105,35 | 156,40 | 194,65 | 210,24 |

## Przepustowość prezentacji po integracji w klatkach na sekundę

Wartości wyliczono jako 1000 podzielone przez medianę czasu w ms. Nie obejmują logiki gry, rysowania w RAM, synchronizacji pionowej ani oczekiwania na fizyczne wyświetlenie obu pól w trybach z przeplotem.

| CPU | MHz w profilu | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 16,2 | 13,5 | 12,7 | 6,4 | 4,1 | 3,4 | 3,2 |
| 68030 | 33 | 36,0 | 30,0 | 27,8 | 12,5 | 8,4 | 6,8 | 6,3 |
| 68030 | 50 | 52,5 | 42,5 | 39,5 | 17,8 | 12,1 | 9,6 | 8,9 |
| 68040 | 25 | 28,0 | 23,1 | 21,5 | 9,5 | 6,4 | 5,1 | 4,8 |
| 68040 | 50 | 28,0 | 23,1 | 21,5 | 9,5 | 6,4 | 5,1 | 4,8 |
| 68060 | 50 | 28,1 | 23,1 | 21,4 | 9,5 | 6,4 | 5,1 | 4,8 |
| 68060 | 66 | 28,0 | 23,0 | 21,5 | 9,5 | 6,4 | 5,1 | 4,8 |
| 68060 | 100 | 27,9 | 23,1 | 21,5 | 9,5 | 6,4 | 5,1 | 4,8 |

## Czas prezentacji przed integracją w ms

| CPU | MHz w profilu | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 201,67 | 242,45 | 259,99 | 524,89 | 806,70 | 978,36 | 1048,10 |
| 68030 | 33 | 90,51 | 108,38 | 116,16 | 239,97 | 363,95 | 446,01 | 479,86 |
| 68030 | 50 | 69,27 | 83,81 | 90,10 | 190,01 | 284,14 | 351,71 | 380,05 |
| 68040 | 25 | 82,77 | 100,27 | 107,37 | 227,69 | 346,69 | 423,91 | 456,07 |
| 68040 | 50 | 83,20 | 100,39 | 107,09 | 228,03 | 346,72 | 424,00 | 456,04 |
| 68060 | 50 | 83,37 | 100,41 | 107,24 | 228,00 | 346,65 | 424,17 | 456,13 |
| 68060 | 66 | 83,21 | 100,31 | 107,32 | 228,06 | 346,40 | 424,09 | 455,74 |
| 68060 | 100 | 82,84 | 100,40 | 107,28 | 228,01 | 346,62 | 424,24 | 455,82 |

## Przyspieszenie SDL_Flip

Iloraz median czasów przed i po zmianie. Wartość 3 oznacza trzykrotnie krótszy czas.

| CPU | MHz w profilu | 320×200 | 320×240 | 320×256 | 640×256 | 640×400 | 640×480 | 640×512 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 68020 | 14 | 3,27 | 3,28 | 3,31 | 3,36 | 3,29 | 3,33 | 3,34 |
| 68030 | 33 | 3,26 | 3,25 | 3,23 | 3,00 | 3,07 | 3,03 | 3,01 |
| 68030 | 50 | 3,63 | 3,57 | 3,56 | 3,38 | 3,44 | 3,39 | 3,38 |
| 68040 | 25 | 2,32 | 2,32 | 2,31 | 2,16 | 2,22 | 2,18 | 2,17 |
| 68040 | 50 | 2,33 | 2,32 | 2,31 | 2,16 | 2,22 | 2,18 | 2,17 |
| 68060 | 50 | 2,34 | 2,32 | 2,30 | 2,16 | 2,22 | 2,18 | 2,17 |
| 68060 | 66 | 2,33 | 2,31 | 2,31 | 2,16 | 2,21 | 2,18 | 2,17 |
| 68060 | 100 | 2,31 | 2,32 | 2,31 | 2,16 | 2,22 | 2,18 | 2,17 |

## Kontrola częstotliwości

Mediana z pięciu przebiegów 262 144 zależnych dodawań całkowitoliczbowych w krótkiej pętli. Próba bada reakcję na ustawienie zegara. Nie służy do przeliczania czasu na rzeczywiste MHz.

| CPU | MHz w profilu | Pętla przed, ms | Pętla po, ms |
|---|---:|---:|---:|
| 68020 | 14 | 38,66 | 40,43 |
| 68030 | 33 | 17,36 | 17,59 |
| 68030 | 50 | 10,43 | 10,58 |
| 68040 | 25 | 19,16 | 19,18 |
| 68040 | 50 | 19,16 | 19,18 |
| 68060 | 50 | 19,17 | 19,18 |
| 68060 | 66 | 19,16 | 19,16 |
| 68060 | 100 | 19,18 | 19,16 |

## Metoda

- Prywatny profil Amiga SDL FORK TEST C2P, Workbench 3.1, PAL AGA 8 bitów, 2 MiB Chip, 128 MiB Z3 Fast, bez RTG, JIT wyłączony. `cpu_speed=real`, `cpu_frequency` w Hz, włączone `cpu_cycle_exact`, `cpu_memory_cycle_exact` i `blitter_cycle_exact`. Odczyty IPC w każdym pliku `emulator.txt`. Modele 020 i 030 pracowały bez FPU.
- Statyczny C2PBench dla 68020, AmigaDev GCC 16, `-O2 -msoft-float -mcrt=nix20`. Ten sam kod klienta i oryginalne procedury pomiarowe w obu wersjach. Skróty SHA-256 źródeł, biblioteki i klienta w podkatalogach. Zestaw przed zmianą korzysta z zachowanej biblioteki Soft z 25 grudnia. Zestaw po zmianie używa bieżącej biblioteki z wbudowanym konwerterem.
- Przed integracją mierzono osobno stare `SDL_Flip` oraz dwie oryginalne procedury zapisujące bezpośrednio na ekran. Po integracji mierzono nowe `SDL_Flip` z obsługą warstwy. W obu przypadkach program czeka na zakończenie pracy blittera. Pięć pełnych klatek na metodę i tryb, po rozgrzewce z kontrolą wszystkich bajtów ośmiu płaszczyzn oraz 33 odczytów `ReadPixel`. Dane testowe mają 16 różnych wierszy powtarzanych w pionie. Czas pochodzi z `ReadEClock`, 709 379 Hz.
- W plikach `C2PBench.log` wiersz TIME zawiera szerokość, wysokość, metodę i pięć czasów w taktach. Kolumny `bm_ms` oraz `bm_040_ms` w CSV dotyczą oryginalnych procedur. Kolumna `flip_after_ms` mierzy rzeczywistą ścieżkę SDL po zmianie.
- Skrypt hosta trafił na chwilową blokadę `finished.txt` przy odczycie po próbie 68020/14 po integracji. Potwierdzono `DONE`, pełne wyniki z `PASS C2P`, odczyt konfiguracji i zgodne sumy. Skrypt ponawia teraz odczyt po błędzie wejścia/wyjścia.

## Dodatkowe kontrole

- [Ten sam program z wymuszonym systemowym C2P](classic-C2P-68030-50-system/C2PBench.log) na 68030/50 potrzebował 69,11 ms przy 320×200 i 352,77 ms przy 640×480. Po przywróceniu domyślnego wyboru te czasy wynosiły odpowiednio 19,06 i 103,67 ms. Aby powtórzyć kontrolę, uruchom `tests/run-classic.ps1 -Profile C2P -Cpu 68030 -MHz 50 -Phase system`.
- [AGA bez RTG](classic-AGA/) na 68060 z FPU oraz [Soft z wymuszonym AGA](classic-Soft/) na 68020 bez FPU przeszły próby static i shared z domyślną oraz systemową konwersją. Testy obejmują paletę, piksele, prostokąty, zmianę trybu, drugie okno zasłaniające fragment obrazu i przywrócenie zawartości po jego zamknięciu. Te próby poprawności działały przy `cpu_speed=max` bez JIT. W profilu Soft przeszło także 1910 przypadków regresji oraz dziewięć porównań sum pikseli z wersją odniesienia.
- [Sumy plików](SHA256SUMS.txt) obejmują obie lokalne paczki testowe. Przebudowa z rozpakowanych źródeł Classic odtworzyła identyczne dwie biblioteki statyczne, dwa archiwa importowe i dwie biblioteki rezydentne. Paczka C2P zawiera samodzielny program z testowanej wersji po integracji oraz źródła i instrukcję dla sprzętu.

## Powtórzenie

Przygotuj repozytorium Kalmsa w wersji wskazanej w [instrukcji](../../docs/C2P.md). Użyj archiwum Soft sprzed integracji jako `-Library` przy budowie klienta przed zmianą. Zestaw po zmianie wymaga biblioteki z symbolem `_SDL_AGAKalms`.

```powershell
.\tests\build-c2p.ps1 -Phase before -Library build/c2p-before/libSDL-68020-soft.a
.\build.ps1 -SoftFloat
.\tests\build-c2p.ps1 -Phase after
foreach ( $phase in @( 'before', 'after' ) )
{
    foreach ( $item in @( '68060-50', '68060-100', '68020-14', '68030-33', '68030-50', '68040-25', '68040-50', '68060-66' ) )
    {
        $cpu, $mhz = $item.Split( '-' )
        .\tests\run-classic.ps1 -Profile C2P -Cpu $cpu -MHz $mhz -Phase $phase
    }
}
python tests/compare_c2p_modes.py
```

Archiwalne dane można sprawdzić poleceniem `python tests/compare_c2p_modes.py validation/2026-12-26-c2p`. Na fizycznej Amidze PAL z AGA i Fast RAM można skopiować samo `build/c2p-after/C2PBench` i w AmigaShell porównać obie ścieżki tej samej biblioteki. Warto zapisać rodzaj karty, rzeczywiste taktowanie, pamięć, cache i system razem z logami.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
Set SDL_AMIGA_C2P system
C2PBench --flip >RAM:system.log
Unset SDL_AMIGA_C2P
C2PBench --flip >RAM:kalms.log
Unset SDL_VIDEODRIVER
```

# SDL 1.2.15 na klasycznej Amidze

Wersja testowa z 26 grudnia 2026. [Pierwsza seria testów](../validation/2026-12-25-classic/) oraz [pomiary po integracji Kalmsa](../validation/2026-12-26-c2p/).

## Wybór biblioteki

| Konfiguracja | Kompilacja | Plik |
|---|---|---|
| 68020+ z FPU | `Build.cmd` | `build/libSDL-68020.a` |
| 68020+ z FPU, shared | `Build.cmd -Shared` | `build/shared-68020/` |
| 68020+ bez FPU | `Build.cmd -SoftFloat` | `build/libSDL-68020-soft.a` |
| 68020+ bez FPU, shared | `Build.cmd -SoftFloat -Shared` | `build/shared-68020-soft/` |

Wariant Soft ma własny katalog obiektów i pozostawia domyślne `libSDL.a` w katalogu projektu. Klienta bez FPU kompiluj i linkuj z `-mcpu=68020 -msoft-float -mcrt=nix20`. Sprawdź też wymagania pozostałych bibliotek gry. Wersja Soft nie usuwa instrukcji FPU z gotowych programów.

Klienta shared połącz z odpowiednim `libSDL12RTG.a`. Do testowego `LIBS:` skopiuj plik `SDL12RTG.library` z tego samego katalogu. Obie odmiany mają tę samą nazwę i tabelę wektorów. Zakończ poprzednich klientów przed zmianą i uruchom system ponownie, jeśli stara biblioteka pozostaje w pamięci. Przełącznik `-Install` zastępuje używany wariant w SDK. Testy korzystają z lokalnych plików.

## AGA

Sterownik używa Intuition i graphics.library V40 z AmigaOS 3.1. Na maszynie z trybami RTG pierwszeństwo ma CGX. Jeśli ich nie ma, SDL sprawdza dostępność AGA. Na maszynie z obiema możliwościami można wybrać AGA w AmigaShell przed uruchomieniem programu.

```text
Stack 1048576
Set SDL_VIDEODRIVER AGA
aga-static
Unset SDL_VIDEODRIVER
```

- W aplikacji użyj `SDL_SetVideoMode( 320, 200, 8, SDL_FULLSCREEN | SDL_HWPALETTE )`. Ustaw paletę przez `SDL_SetColors` i uwzględnij `surface->pitch`.
- Bufor pikseli znajduje się w RAM. `SDL_Flip` przesyła cały obraz, a `SDL_UpdateRects` tylko zgłoszone prostokąty. Sterownik przycina je przed zapisem. Krótkie fragmenty wewnątrz słowa i pojedyncze kolumny obsługuje przez `WritePixel`.
- Sterownik udostępnia prywatny ekran o głębi 8 bitów. Sprawdź flagi zwróconej powierzchni. Sterownik nie oferuje trybu okienkowego, sprzętowej wymiany stron ani MiniGL.
- Test PAL sprawdza 320×200, 319×199 z pitch 320, 640×400 z przeplotem i powrót do 320×200. Weryfikuje kolory w ColorMap i indeksy w RPort. Tryby NTSC, fizyczne AGA i wydajność gier pozostają do sprawdzenia.

Pełne klatki na niezasłoniętym ekranie AGA korzystają domyślnie z konwertera Mikaela Kalmsa `c2p1x1_8_c5_bm`. Wymaga on ośmiu płaszczyzn, szerokości podzielnej przez 32, wierszy bez dodatkowych bajtów i początku obrazu w punkcie (0, 0). Każda płaszczyzna ma osobny wskaźnik. SDL blokuje warstwę na czas sprawdzenia widoczności i zapisu. Przy zasłonięciu okna, częściowej aktualizacji lub niespełnieniu tych warunków używa funkcji systemowych.

Przed inicjalizacją SDL ustaw w AmigaShell `Set SDL_AMIGA_C2P system`, aby wymusić ścieżkę systemową. Polecenie `Unset SDL_AMIGA_C2P` przywraca domyślny wybór przy kolejnym uruchomieniu. [Pomiary C2P](C2P.md) obejmują siedem trybów PAL i osiem profili CPU.

## PiStorm i Vampire

Obie rodziny korzystają ze wspólnej ścieżki 68k. Zachowano przenośne blity bez AMMX. Zestaw [testów sprzętowych](../tests/classic-readme.txt) zawiera klientów statycznych, których można uruchomić bez instalacji biblioteki. Wybierz Soft przy nieznanej konfiguracji FPU.

Profile PiStorm3, PiStorm4B i V4 przejmują jedynie ustawienie `cpu_throttle` z lokalnych profili przybliżonych. WinUAE działa na 68060 z FPU bez JIT, Workbenchu 3.1 z P96 i 32-bitowym ekranie BGRA. Te przebiegi sprawdzają zachowanie klienta przy różnym tempie CPU. Nie weryfikują rdzenia 68080, Emu68, ApolloOS ani sterowników kart.

`accelerator-static` i `accelerator-shared` odczytują piksele z RPort oraz raportują format, maski i pitch. Każdy pomiar obejmuje osobną pętlę trwającą przynajmniej 400 ms. Podziel ms przez frames. Pole ram obejmuje kopię dwóch powierzchni w RAM. Pole present mierzy wywołanie SDL_Flip. Pole copy+present obejmuje kopię i wywołanie SDL_Flip w tej samej iteracji. Brakuje tu czasu logiki gry i oczekiwania na fizyczne wyświetlenie klatki.

## Powtórzenie prób

Z katalogu projektu w PowerShellu, z AmigaDev GCC 16 i prywatną maszyną SDL.

```powershell
.\build.ps1
.\build.ps1 -Shared
.\build.ps1 -SoftFloat
.\build.ps1 -SoftFloat -Shared
.\tests\prepare-baseline.ps1 -SoftFloat
.\tests\build-tests.ps1 -Shared
.\tests\run-tests.ps1 -Shared
.\tests\build-classic.ps1
.\tests\build-classic.ps1 -SoftFloat
foreach ( $profile in @( 'AGA', 'Soft', 'PiStorm3', 'PiStorm4B', 'V4' ) )
{
    .\tests\run-classic.ps1 -Profile $profile
}
python tests/package-classic.py
```

Skrypt przygotowujący baseline z opcją `-SoftFloat` buduje obie wersje tagu. Test Soft wymaga braku FPU w AttnFlags, poprawnych końcowych wpisów PASS, 1910 przypadków regresji i zgodności dziewięciu sum pikseli. Próby AHI korzystają z ciszy i liczą wywołania callbacka. Wyniki trafiają do `tests/results/classic-*`, a paczka do `build/SDL12-Classic-test.zip`.

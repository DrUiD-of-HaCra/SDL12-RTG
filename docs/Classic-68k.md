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
- W trybie pojedynczego bufora `SDL_Flip` przesyła cały obraz. `SDL_UpdateRects` przycina zgłoszone prostokąty. Kalms przelicza pełne słowa wprost do płaszczyzn. Na brzegach sterownik maskuje zmieniane bity, aby zachować piksele spoza prostokąta. Przy zasłonięciu lub niezgodnym układzie pamięci używa funkcji systemowych.
- Aby poprosić o dwie strony, dodaj `SDL_DOUBLEBUF` i sprawdź tę flagę na zwróconej powierzchni. Przy braku pamięci lub niezgodnej geometrii pozostaje jedna strona. Bufor aplikacji nadal jest w RAM, bez `SDL_HWSURFACE`. AGA obsługuje pełny ekran 8-bitowy. Tryb okienkowy i MiniGL wymagają RTG.
- W trybie dwóch stron prezentuj przez `SDL_Flip`. Po udanej zamianie pobierz ponownie `surface->pixels`. Nowy bufor zawiera poprzednią zawartość tej strony. `SDL_UpdateRects` nie prezentuje w tym trybie. Zwolnij blokadę powierzchni przed zamianą. Jeśli okno jest zasłonięte, `SDL_Flip` zwraca -1 i zachowuje bufor do ponowienia.
- Intuition zarządza dwiema bitmapami. Po przyjęciu zamiany przez `ChangeScreenBuffer` gra może od razu rysować w RAM. Przy następnym `SDL_Flip` sterownik czeka na `dbi_SafeMessage` przed zapisem do starej bitmapy i na `dbi_DispMessage` przed kolejną zamianą. Zamknięcie ekranu lub zmiana trybu odbiera oba komunikaty. [Pomiary r14](../validation/2026-12-26-r14/README.txt) podają tempo pętli gry. Dodatkowa strona wymaga około 64 000 bajtów Chip RAM i 64 000 bajtów na bufor aplikacji w 320×200. Dla 640×400 obie wartości rosną do 256 000 bajtów. Dochodzą struktury systemowe.
- Testy PAL i NTSC obejmują 320×200, 319×199 z pitch 320, 640×400 z przeplotem i zmianę trybu. Weryfikują ColorMap, indeksy w RPort i faktyczne przełączanie bitmap. [Wyniki rozwojowe r14](../validation/2026-12-26-aga-r14/) dotyczą WinUAE.

Domyślny konwerter Mikaela Kalmsa `c2p1x1_8_c5_bm` obsługuje osiem osobnych płaszczyzn. Wymaga pełnej widoczności okna, szerokości ekranu podzielnej przez 32, wierszy bez dodatkowych bajtów i początku obrazu w punkcie (0, 0). Sterownik blokuje warstwę na czas sprawdzenia widoczności i konwersji.

Przed inicjalizacją SDL ustaw w AmigaShell `Set SDL_AMIGA_C2P bm_040`, aby wybrać wariant 040/060. Na 020 i 030 pozostaje zwykły `bm`. Polecenie `Set SDL_AMIGA_C2P system` wymusza ścieżkę systemową. `Unset SDL_AMIGA_C2P` przywraca domyślny wybór przy kolejnym uruchomieniu. [Pomiary C2P](C2P.md) opisują konfiguracje i ograniczenia emulatora.

## Gry SDL 1.2 na AGA

W [próbach gier](../validation/2026-12-26-games-rtg/) wykorzystano dwa programy Jasona Pepasa na licencji MIT, [Snake](https://gist.github.com/cellularmitosis/6e54ea6d0965bff16ac947c19bc06d3c) i [Gravity](https://gist.github.com/cellularmitosis/3249c675314c97f97e60ea6546f21354). Skrypt pobiera tylko wskazane pliki C do `build/aga-games` po podaniu `-Fetch`. Przed kompilacją sprawdza ich SHA-256. Można je również umieścić w tym katalogu ręcznie jako `snake.c` i `gravity.c`.

```powershell
.\tests\build-aga-games.ps1 -Fetch
.\tests\build-aga-games.ps1 -SoftFloat
.\tests\run-classic.ps1 -Profile AGA -Games
.\tests\run-classic.ps1 -Profile AGA -Games -SoftFloat
python tests/compare_aga_games.py
```

[Klient](../tests/aga-games.c) uruchamia funkcje inicjalizacji, logiki i rysowania obu gier. Używa pełnego ekranu AGA 8 bitów w 320×200 i 640×400. Ustawia wielkość pola gry i podaje powtarzalne skręty oraz kliknięcia przez kolejkę SDL. Cztery pierwsze klatki służą do rozgrzewki. Następne 48 obejmuje wejście, logikę, rysowanie i prezentację. Pętla pomija ogranicznik tempa z programu oryginalnego. Średnia przepustowość uwzględnia oczekiwanie na zamianę stron tylko w trybie dwóch buforów. Weryfikacja obejmuje odczyt próbek z RPort oraz porównanie sum zawartości obu wariantów po czterech pierwszych klatkach i ostatniej klatce. Porównanie sprawdza też, czy gra użyła żądanej liczby stron.

Ważne dla Gravity na profilu bez FPU. W przebiegu kontrolnym zwykłe mnożenie `float` zatrzymywało program jeszcze przed `SDL_Init`. Z tego powodu w samym teście Gravity z `-SoftFloat` skrypt ustawia `GAME_SOFT_DOUBLE`. W tym przebiegu współrzędne, działania i funkcje trygonometryczne gry używają `double`. Nie zmienia to API SDL ani kodu źródłowego pobranego od autora. Tych czasów nie należy używać do porównania kosztu sprzętowego i programowego wykonania identycznych działań.

## PiStorm i Vampire

Obie rodziny korzystają ze wspólnej ścieżki 68k. Kopiowanie prostokąta o ciągłych wierszach łączy się w pojedynczą operację. Dla RGB565 → BGRX w natywnym układzie Workbencha tablice dwóch bajtów źródłowych zajmują łącznie 2 KiB. Pozostawiają wyzerowane dolne bity składowych. Przy nieznanej konfiguracji FPU wybierz wariant Soft. [Wyniki RTG](../validation/2026-12-26-games-rtg/rtg.csv) rozdzielają czas kopiowania, prezentacji i obu operacji razem.

Na PiStorm użyj zwykłej biblioteki. Dodatkowy wariant `-AMMX` jest przeznaczony do prób na Vampire z AMMX i powstaje w osobnym katalogu. Włącza kopiowanie wektorowe tylko po sprawdzeniu bitu 10 w `ExecBase->AttnFlags` według [dokumentacji VControl](https://github.com/flype44/VControl/blob/master/DOCUMENTATION.md). To oznaczenie procesora można zmienić w systemie. Przed wyborem wariantu upewnij się, że rdzeń obsługuje AMMX. Przy braku flagi, niewyrównaniu do 8 bajtów, przerwach między wierszami lub rozmiarze poniżej 128 bajtów używany jest standardowy kod. Bloki mają po 32 bajty. Końcówka przechodzi przez `SDL_memcpy`. Klienci kopiujący nakładające się obszary jednej powierzchni zachowują osobną ścieżkę SDL.

Po zbudowaniu zwykłych wariantów według instrukcji poniżej można dodać zestaw testowy Vampire.

```powershell
.\build.ps1 -AMMX
.\build.ps1 -AMMX -Shared
.\build.ps1 -AMMX -SoftFloat
.\build.ps1 -AMMX -SoftFloat -Shared
.\tests\build-classic.ps1 -AMMX
.\tests\build-classic.ps1 -AMMX -SoftFloat
.\tests\run-classic.ps1 -Profile V4 -AMMX
.\tests\run-classic.ps1 -Profile Soft -AMMX
python tests/package-classic.py --ammx
```

Plik `build/SDL12-Accelerators-test.zip` zawiera [instrukcję dla testerów](../tests/classic-readme.txt), standardowe katalogi FPU i Soft oraz ich odpowiedniki w AMMX. Do porównania na karcie wystarczy uruchomić klientów statycznych z odpowiednich katalogów. Obserwuj wiersz `aligned 320x200x32` i następny pomiar `ram`. Zapisz wersję rdzenia, tryb, taktowanie i rodzaj pamięci.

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
.\tests\run-classic.ps1 -Profile AGA -NTSC
.\tests\run-classic.ps1 -Profile AGA -SoftFloat
python tests/package-classic.py
```

Skrypt przygotowujący baseline z opcją `-SoftFloat` buduje obie wersje tagu. Test Soft wymaga braku FPU w AttnFlags, poprawnych końcowych wpisów PASS, 1910 przypadków regresji i zgodności dziewięciu sum pikseli. Próby AHI korzystają z ciszy i liczą wywołania callbacka. Wyniki trafiają do `tests/results/classic-*`, a paczka do `build/SDL12-Classic-test.zip`.

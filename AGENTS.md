# SDL12-RTG

Ten katalog jest głównym katalogiem repozytorium i projektu SDL dla klasycznej Amigi. Otwieraj tutaj wątki dotyczące biblioteki. W VS Code używaj `SDL12-RTG.code-workspace`. Kod biblioteki, jej publiczne nagłówki, ABI, testy regresji, pomiary i paczki Aminet należą do tego repozytorium. DruidFire, AmiRender i RTGDemo to osobne aplikacje. Ich zachowanie może ujawnić błąd SDL. Odtwórz go w miarę możliwości małym klientem SDL w `tests/`. Zmiany w UI, testach i wydaniach aplikacji prowadź w projektach tych aplikacji.

## Środowisko i budowanie

- Referencyjny układ na Windows to `C:\Ami\Projects\SDL12-RTG`, narzędzia w `C:\Ami\dev` i emulator w `C:\Ami\tools\WinUAE`. Wspólne są instalacja toolchaina, SDK oraz bazowy obraz systemu. Źródłem do edycji jest to repozytorium. Kopie w `dev\sources`, zainstalowane nagłówki i katalogi wydań służą do porównań lub dystrybucji.
- Kompiluj z katalogu projektu. `.\Build.cmd` buduje statyczne `libSDL.a`. `.\Build.cmd -Shared` buduje `build/shared-68020/SDL12RTG.library` i archiwum importowe `libSDL12RTG.a`. Do automatyzacji wywołuj bezpośrednio `build.ps1`. Opcja `-Install` kopiuje produkty do wspólnego SDK i jest potrzebna przy integracji klienta. Zwykła walidacja korzysta z lokalnych produktów. Skrypt przyjmuje też `-DevRoot` lub `AMIGA_DEV_ROOT`; skrypty testowe korzystają z opisanego wyżej układu katalogów.
- Domyślny cel to AmigaOS 3.x, 68020 z FPU, big-endian, AmigaDev GCC 16, `-O2 -mhard-float -mcrt=nix20`, CGX/Picasso96 i AHI. Dostępne warianty CPU to 68020, 68030, 68040 i 68060. Na Workbenchu 3.1 sprawdzaj minimalną wersję użytych funkcji systemowych. Zainstalowane nagłówki mogą opisywać nowsze funkcje niż biblioteki w obrazie. Zachowuj ogólną ścieżkę 68020 przy zmianach asemblera.
- Klient shared używa domyślnej konwencji stosowej GCC, nagłówków odpowiadających bibliotece i `-lSDL12RTG`. Na Amidze loader szuka `LIBS:SDL12RTG.library`. Każdy proces ma własny stan SDL. Zachowuj wpisy w `shared/SDL12RTG.def` i liczbę 32-bitowych słów argumentów. Publiczne RWops i obsługa varargs korzystają z archiwum importowego. Sprawdzaj, który runtime jest właścicielem pamięci i kto ją zwalnia. Klient sam otwiera bazy bibliotek i urządzeń, z których korzysta bezpośrednio.

## Uruchamianie i sprawdzanie na Amidze

W VS Code zadanie `SDL: test in WinUAE` wykonuje poniższy przebieg. W PowerShellu uruchom kolejno:

```powershell
.\build.ps1
.\build.ps1 -Shared
.\tests\prepare-baseline.ps1
.\tests\build-tests.ps1 -Shared
.\tests\run-tests.ps1 -Shared
```

1. Baseline pochodzi z tagu `rtg-baseline`. Oba testowe programy Amiga Hunk kompiluj tym samym kompilatorem i dla tego samego CPU (domyślnie 68020 + FPU). Osobno buduj wariant shared. Przy zmianach ABI sprawdź też natywnego klienta linkowanego z dokładnie badaną parą import archive i resident library.
2. Skrypt SDL używa profilu **Amiga SDL FORK TEST** w `dev/sdl-fork-machine`, kopii DH0 oraz AmigaShell. Hostowe `Projects/SDL12-RTG` jest w Amidze dostępne jako `Projects:SDL12-RTG`. Runner generuje `S:Developer-Autorun` na testowym DH0 i `tests/AutoRun`, ustawia stos 1 MiB i zapisuje logi do `tests/results/`. Zmiany plików systemowych i próbne wersje w `LIBS:` wykonuj na kopii testowej. Uruchamiaj po jednym przebiegu na profil.
3. Przed wysłaniem klawiszy, kliknięć lub polecenia zamknięcia przez `tools/uae-ipc.py` wybierz pipe przez `AMIGA_IPC_PIPE` i odczytaj `CFG config_description`. Musi odpowiadać profilowi testu. `tools/amiga-command.py` i `tools/amiga-click.py` korzystają z tego samego pipe. Do zrzutu okna `tools/capture-emulator.py` przyjmuje HWND i nazwę pliku. Zostaw sesje użytkownika i innych projektów uruchomione.
4. O wyniku decydują świeże logi baseline i fork z końcowym `PASS` oraz `tests/compare_results.py`, wywoływany przez runner. Sprawdza dziewięć sum pikseli i zapisuje czasy oraz SHA-256 w `tests/results/comparison.json`. `finished.txt` oznacza wyłącznie powrót ze skryptu AmigaShell. Historyczny przebieg 1910 przypadków i jego artefakty są w `validation/2026-11-30-bb50f62/`.
5. Dobierz obserwację do zmiany. Przy grafice sprawdzaj format, pitch, clipping, obszar klienta i, jeśli zmiana dotyczy prezentacji, piksele odczytane z RPort. Dla wejścia sprawdzaj zdarzenia IDCMP i efekt w aktywnym oknie. Dla audio rozróżniaj dane po miksowaniu, wywołanie callbacka AHI i rzeczywiste odtwarzanie. W próbach pamięci zapisuj osobno Chip, Fast, VRAM oraz największy wolny blok.
6. Wyniki WinUAE opisuj razem z konfiguracją CPU/JIT, trybem obrazu i badanym binarium. Oddziel czas kopiowania w RAM od prezentacji RTG i od czasu całej klatki. Do wniosków o wydajności na fizycznej Amidze potrzebny jest pomiar na wskazanym sprzęcie. Przed wydaniem sprawdzaj pliki z rozpakowanej paczki i zachowaj sumy, wersje oraz odpowiadające im logi.

### Mała aplikacja korzystająca z SDL

Przykład w [tests/shared-client.c](tests/shared-client.c) otwiera okno RTG, wypełnia ekran, prezentuje klatkę i zamyka SDL. Komendę kompilacji dla tego przykładu zawiera [tests/build-tests.ps1](tests/build-tests.ps1). Podczas przebiegu z `-Shared` runner kopiuje lokalny plik `SDL12RTG.library` do `LIBS:` prywatnego DH0 i zapisuje wynik w `tests/results/shared.log`. W działającym testowym systemie ten sam program można uruchomić z AmigaShell:

```text
Stack 1048576
Projects:SDL12-RTG/tests/bin/SDLTests-shared
```

W razie błędu sprawdź komunikat klienta i wersję biblioteki pod `LIBS:`. Do analizy kodu 68k zachowaj binarium z symbolami i użyj `m68k-amigaos-objdump -d -S` lub `m68k-amigaos-gdb` z toolchaina. Samo otwarcie programu w debuggerze na Windows nie wykonuje testu na Amidze.

## Uzgodnione prace SDL

Pierwsze dwa zadania dotyczą oryginalnego API SDL 1.2:

- `SDL_WM_GrabInput` w backendzie CGX. Sprawdzić ograniczenie kursora do obszaru klienta, utratę i odzyskanie aktywności, wyłączenie przechwytywania oraz zamknięcie lub odtworzenie okna. Punktem wejścia jest `video/amigaos/SDL_cgxvideo.c`.
- `SDL_iconv*` dla klientów static i shared. Istniejąca implementacja jest w `stdlib/SDL_iconv.c`. Sprawdzić konwersję wielobajtowego UTF-8, bufor wyjściowy, obsługę błędów oraz zwolnienie wyniku przez klienta.

Historię portu i buildów opisuje [FORK-README.txt](FORK-README.txt), a dotychczasowe pomiary [MEASUREMENTS.txt](MEASUREMENTS.txt). Instrukcja dystrybucji, źródeł i budowania klienta shared jest w [README wydania](release/1.2.14-shared-r1/README.txt). Zachowuj oryginalne autorstwo i licencję z [COPYING](COPYING).

## Styl kodu

Stosuj te zasady we wszystkich projektach tego obszaru roboczego, zarówno przy pisaniu nowego kodu, jak i przy poprawianiu istniejącego.

- Nazwę funkcji lub typu łącz z nawiasem otwierającym w deklaracji, definicji, wywołaniu i rzutowaniu. Zostawiaj spacje wewnątrz, np. `rysuj( obraz, x, y )`, `int( x )`, `reset( )`.
- Po słowie kluczowym instrukcji sterującej stawiaj spację przed nawiasem, np. `if ( gotowe )`, `for ( int i = 0; i < n; ++i )`, `while ( trwa )`.
- Klamrę otwierającą ciało funkcji lub blok instrukcji sterującej umieszczaj w następnym wierszu, na poziomie wcięcia nagłówka. Tak samo zapisuj blok `else` i ciało lambdy.
- Otaczaj operatory dwuargumentowe spacjami. W nawiasach służących wyłącznie do grupowania zachowuj zwarty zapis, np. `c + (a+b)`.
- Każdą instrukcję pisz w osobnej linii. Treść warunku i pętli zaczynaj w kolejnym wierszu. Zachowuj konsekwentne wcięcie na każdym poziomie zagnieżdżenia.
- Nad każdą deklaracją i definicją funkcji umieszczaj krótki komentarz `//` opisujący jej zadanie. Zostaw jedną pustą linię przed komentarzem. W językach o innej składni stosuj odpowiedni znacznik komentarza i zachowuj wymagania składniowe języka.

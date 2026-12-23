# Audyt funkcjonalny SDL 1.2.15-RTG

23 grudnia 2026, wydanie r12. [Tabela 234 nazw](SDL-API-matrix.md)
i [wyniki WinUAE](../validation/2026-12-23-r12/README.txt).

## Jak czytać wyniki

Punktem wyjścia jest [porównanie z SDL 1.2.15](SDL-1.2.15-audit.md).
Liczymy unikalne nazwy z deklaracji SDLCALL w publicznych nagłówkach,
łącznie z deklaracjami warunkowymi. Rozszerzenia Amigi i wejścia OpenGL
rozwiązywane przez MiniGL mają osobny zakres.

| Status | Liczba | Co potwierdzono |
|---|---:|---|
| both | 199 | Symbol jest w obu archiwach. Klienci obu wariantów odwołują się do niego i mają wynik PASS. |
| partial | 5 | Testy obejmują część funkcjonalności. Ograniczenia opisano poniżej. |
| macro | 26 | Preprocesor udostępnia makro. Próby funkcjonalne wykonuje klient api-macros. |
| N/A | 4 | SDL_InitQuickDraw, SDL_RegisterApp, SDL_UnregisterApp i SDL_SetModuleHandle dotyczą Mac OS lub Windows. |

Dla 204 funkcji sprawdzono definicje w libSDL.a i libSDL12RTG.a.
Kolumny klientów wskazują odwołania w plikach obiektowych po optymalizacji,
w tym wywołania w ścieżkach błędów. PASS dotyczy całego scenariusza.
Wywołanie warunkowe mogło się nie wykonać. Zestawienie nie dowodzi
zgodności każdej sygnatury ABI ani pokrycia wszystkich kombinacji argumentów.
Dla makr tabela wskazuje bezpośrednio kod klienta, ponieważ kompilator może
zastąpić wywołanie kodem w miejscu użycia.

## Ograniczenia

- [SDL_KillThread](../thread/amigaos/SDL_systhread.c) wysyła CTRL-C.
  [Kod wspólny](../thread/amigaos/SDL_thread.c) czeka na zakończenie
  wątku. Wątek ignorujący sygnał może zablokować wywołującego.
- SDL_SetGamma i SDL_SetGammaRamp korzystają z korekcji programowej.
  [Test okna](../tests/classic-api.c) sprawdza piksele w RPort.
  Przełączanie stron wyklucza niestandardową rampę.
- SDL_GL_SwapBuffers działa w testach MiniGL. Osobny test RGB na
  QuarkTex NG pokazał poprzednią klatkę. Przyczyna pojedynczego
  zatrzymania Wazp3D pozostaje nieznana. [Pomiary r11](../validation/2026-12-21-r11/README.txt)
  dokumentują oba przypadki. Tabela dla MiniGL korzysta z tych wcześniejszych
  prób na Wazp3D, pozostałe logi pochodzą z bieżącego audytu.

## CD Audio

[Sterownik](../SDL_syscdrom.c) korzysta z HD_SCSICMD. Wybiera jeden
napęd pod adresem uaescsi.device:0 lub wskazanym w SDL_CDROM.
[Instrukcja i przykład](CD-Audio.md) opisują konfigurację AmigaOS.

[Klient CD](../tests/cd-audio.c) potwierdził wykrywanie, pustą tackę,
odczyt spisu ścieżek, pauzę, wznowienie, zatrzymanie i ponowne otwarcie
na obrazach CUE w WinUAE. Obraz mieszany zaczynał się od danych.
SDL_CDEject pozostaje częściowo sprawdzone. WinUAE przyjął komendę,
lecz po 600 ms biblioteka wciąż odczytała CD_STOPPED zamiast CD_TRAYEMPTY.
Nie potwierdzono wysunięcia tacki ani słyszalnego dźwięku na sprzęcie.

W [SDL_cdrom.c](../SDL_cdrom.c) poprawiono następujące przypadki.

- Ujemny indeks mógł doprowadzić do wywołania pustego wskaźnika Open.
- Pozycja na końcu płyty mogła wyprowadzić wyszukiwanie poza tablicę ścieżek.
- Nieudany odczyt spisu ścieżek pozostawiał niespójny stan uchwytu.
- Ujemne argumenty i przepełnienia przy dodawaniu parametrów odtwarzania mogły prowadzić do nieprawidłowego zakresu.
- Resume i Stop gubiły kod błędu sterownika. Pause, Resume i Stop ignorowały błąd zapytania o stan.
- Zamknięcie starszego uchwytu kasowało inny, domyślny uchwyt.

Oba warianty sprawdzają brak inicjalizacji, błędne indeksy i brak
otwartego napędu. Statyczny [klient](../tests/api-audit.c) podstawia
prywatną tabelę operacji. Symuluje ścieżkę danych, dwie ścieżki audio,
koniec płyty i błędy transportu. Nie wysyła poleceń do sprzętu.

## Powtórzenie

W katalogu projektu z narzędziami AmigaDev uruchom kolejno

```powershell
.\build.ps1
.\build.ps1 -Shared
.\tests\prepare-baseline.ps1
.\tests\build-tests.ps1 -Shared
.\tests\run-tests.ps1 -Shared -CD32
.\tests\run-cd-audio.ps1 -Empty
.\tests\run-cd-audio.ps1 -Mixed
.\tests\run-cd-audio.ps1
python tests/audit-api.py
```

[Generator](../tests/audit-api.py) odczytuje wyniki z tests/results i build/cdda,
kompiluje klientów do plików obiektowych i zapisuje tabelę w docs.
Nazwy testów odpowiadają plikom w tests. Klient sdl-tests używa fork.log,
shared-client używa shared.log. Dla MiniGL wymagane są zachowane logi r11.

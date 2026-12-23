# SDL 1.2.15 a SDL12-RTG

[Audyt funkcjonalny 234 nazw po r11](SDL-API-audit.md)

## Wynik migracji r11

Nagłówki i SDL_Linked_Version zgłaszają 1.2.15. Biblioteka rezydentna
ma numer 1.12. Lista wektorów i liczba słów argumentów pozostały zgodne
z r10. Zakres zmian obejmuje wspólny kod SDL 1.2.15 używany przez port
AmigaOS 3.x. Zachowano lokalne sterowniki CGX, MiniGL, AHI i lowlevel.

Wdrożono siedem zmian z tabeli niżej. [Test migracji](../tests/migration.c)
sprawdza w obu wariantach numer wersji, kopiowanie prostokątów, kolejność
bajtów, maski i odczyt z RPort na BGRX, wynik SDL_GetWMInfo, zegar w AHI
oraz ponowną inicjalizację. Próby wewnętrznych funkcji joysticka i kolejki
resize uruchamia klient statyczny. Testy są częścią standardowego przebiegu
[build-tests](../tests/build-tests.ps1) i [run-tests](../tests/run-tests.ps1).
[Raport](../validation/2026-12-21-r11/README.txt) zawiera też próbę klienta r10.

W SDL_GetWMInfo tylko wynik 1 uprawnia do użycia uchwytu. Wywołanie
SDL_VERSION na polu info.version jest wymagane także w starszych klientach.
Różnica numeru poprawki między 1.2.14 i 1.2.15 nie unieważnia struktury.

Poniższy audyt opisuje stan sprzed migracji. Zmiany w innych systemach
operacyjnych pozostają poza zakresem portu. W konfiguracji Amigi nie ma
HAVE_SIGACTION, więc wśród dwóch wariantów z SDL 1.2.15 obowiązuje ścieżka
signal. W r11 brakowało sterownika CD Audio. [Obsługa po r11](CD-Audio.md).

## Audyt r10

Porównanie z 21 grudnia 2026 obejmuje [SDL 1.2.14](https://www.libsdl.org/release/SDL-1.2.14.tar.gz),
[SDL 1.2.15](https://www.libsdl.org/release/SDL-1.2.15.tar.gz) i kod portu dla AmigaOS 3.x.
W r10 zachowujemy SDL 1.2.14 oraz dotychczasowe wektory shared. Numer 1.11
oznacza rewizję biblioteki rezydentnej AmigaOS.

## Interfejs

W każdym z trzech drzew nagłówków znalazłem ten sam zbiór 234 nazw funkcji.
Zliczyłem unikalne dopasowania `\bSDLCALL\s+(SDL_\w+)\s*\(` w plikach
`include/*.h` (w porcie `include/SDL/*.h`) po usunięciu komentarzy blokowych.
Obejmuje to deklaracje warunkowe dla innych systemów.

- 204 nazwy występują w każdym z lokalnych archiwów `libSDL.a` i `libSDL12RTG.a` dla 68020. Sprawdziłem zdefiniowane symbole globalne przez `m68k-amigaos-nm -g`.
- 26 pozostałych nazw preprocesor definiuje jako makra, m.in. `SDL_malloc`, `SDL_free`, `SDL_memcpy` i `SDL_snprintf`. Użyłem GCC 16 z `-E -dD -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -Iinclude/SDL` oraz SDL.h, SDL_syswm.h, SDL_main.h i SDL_loadso.h.
- Cztery nazwy są specyficzne dla Mac OS lub Windows. Są to `SDL_InitQuickDraw`, `SDL_RegisterApp`, `SDL_UnregisterApp` i `SDL_SetModuleHandle`.

Liczby dotyczą nazw. Sprawdzenie sygnatur, rozmiarów struktur, konwencji
wywołania oraz zachowania wymaga osobnych prób. Przykładowo funkcje
`SDL_CD*` istnieją, ale [sterownik](../SDL_syscdrom.c) nie wykrywa napędów.
Obsługa CD Audio to osobne zadanie portu. Wydanie 1.2.15 nie wprowadziło tych funkcji.

## Różnice do przeniesienia lub sprawdzenia

| Kolejność | Kod portu | Różnica względem 1.2.15 | Próba przed i po zmianie |
|---|---|---|---|
| 1 | [SDL_BlitCopyOverlap](../video/SDL_blit.c) | Gałąź kopiująca do niższego adresu nadal używa `SDL_memcpy` w obrębie wiersza. W 1.2.15 jest `SDL_memmove`. Amigowe `SDL_revcpy` dla przeciwnego kierunku już wskazuje na memmove. | Przesunąć prostokąt tej samej powierzchni o jeden piksel i o wiersz w obie strony. Porównać z kopią źródła, sprawdzić pitch i padding dla 8/16/24/32 bpp. |
| 2 | [SDL_PrivateJoystickAxis/Hat/Ball/Button](../joystick/SDL_joystick.c) | Brakuje kontroli indeksów przed dostępem do tablic w wewnętrznych procedurach zdarzeń. Gettery publiczne mają własne sprawdzenia. | W kliencie wewnętrznym wysłać indeks równy liczbie elementów, także dla zerowej liczby osi lub przycisków. Stan i kolejka powinny pozostać bez zmian. |
| 3 | [SDL_PrivateResize](../events/SDL_resize.c) | Port zapisuje wymiary przed sprawdzeniem powierzchni i pomija powrót do rozmiaru bieżącej powierzchni. 1.2.15 odrzuca brak powierzchni przed zapisem i porównuje z ostatnim żądaniem. | W oknie 320 × 200 zażądać 400 × 300, potem 320 × 200 przed obsługą kolejki. Sprawdzić ostatnie SDL_VIDEORESIZE i zakres myszy. |
| 4 | [SDL_InitSubSystem i SDL_QuitSubSystem](../SDL.c) | W porcie timer startuje po wideo i audio oraz kończy przed nimi. W 1.2.15 startuje przed nimi i kończy po nich. | Sprawdzić czas w callbacku AHI, częściowy start, zamknięcie podsystemów oraz ponowną inicjalizację static i shared. |
| 5 | [SDL_DisplayFormatAlpha](../video/SDL_video.c) | Brak wariantu z Rmask 0x0000ff00 i Bmask 0xff000000. 1.2.15 umieszcza wtedy alfę w najmłodszym bajcie. | Sprawdzić maski i bajty BGRA na big-endian, blit z alfą oraz odczyt RPort. |
| 6 | [SDL_endian.h](../include/SDL/SDL_endian.h) | SDL_Swap16/32 sprawdzają starsze makra `__M68000__` i `__M68020__`. GCC 16 dla naszego celu definiuje `__m68k__`. 1.2.15 używa go z wyłączeniem ColdFire i dodaje jawne rzutowania w C++. | Porównać wyniki oraz kod 68020 i 68060. Zachować ścieżkę C. Osobno sprawdzić kompilację nagłówka jako C++. |
| 7 | [SDL_syswm.h](../include/SDL/SDL_syswm.h) i [CGX_GetWMInfo](../video/amigaos/SDL_cgxwm.c) | 1.2.15 precyzuje w dokumentacji zwrot -1 dla nieobsługiwanej wersji. Port zwraca 0 także dla złego numeru głównego. | Ustalić zgodność ze starszymi klientami sprawdzającymi wynik jako boolean. Sprawdzić błędną wersję, brak okna i poprawny uchwyt. |

## Zmiany już obecne lub zależne od platformy

- [Dekoder UTF-8](../stdlib/SDL_iconv.c) odrzuca bajty początkowe poniżej 0xC2 i powyżej 0xF4 oraz ogranicza sekwencje wielobajtowe. Zmiana maski z 1.2.15 dotyczy starszej implementacji.
- [Zamykanie joysticków](../joystick/SDL_joystick.c) już opróżnia listę otwartych urządzeń, wymusza ostatnią referencję i przesuwa wpisy do znacznika NULL.
- [SDL_bmp.c](../video/SDL_bmp.c) inicjalizuje przesunięcie odczytu. Mikser używa już warunku dla m68k bez ColdFire.
- Zmiany dla PulseAudio, Win32, X11, PowerPC oraz generatora kodu x86 w SDL_stretch.c nie są częścią ścieżki CGX/AHI. Przy przeglądzie sygnałów trzeba osobno uwzględnić konfigurację libnix.
- Przed zmianą SDL_PATCHLEVEL należy powtórzyć testy static/shared, sprawdzić SDL_Linked_Version i zgodność starszego klienta z nową biblioteką. Samo porównanie nazw nie zamyka migracji.

## Sumy źródeł SHA-256

```text
5d927e287034cb6bb0ebccfa382cb1d185cb113c8ab5115a0759798642eed9b6  SDL-1.2.14.tar.gz
d6d316a793e5e348155f0dd93b979798933fb98aa1edebcc108829d6474aad00  SDL-1.2.15.tar.gz
```

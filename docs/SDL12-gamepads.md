# Pady USB w SDL12-RTG na AmigaOS 3.1 i 3.2

**Minimalna wersja systemu pozostaje bez zmian.** Na AmigaOS 3.1 można używać joysticka lub CD32 przez `lowlevel.library` V40 bez instalowania USB. Dla pada USB potrzebny jest działający kontroler hosta, stos USB i odpowiednia klasa. Podłącz pad przed inicjalizacją `SDL_INIT_JOYSTICK`.

## Dobór sterownika

| Sterownik | Wymagania i sprzęt | Interfejs sterownika |
|---|---|---|
| [UniPad 0.12](https://github.com/LemaruX/unipad.class/tree/v0.12) | 68020+, AmigaOS 3.1+, Poseidon 6.0–6.2 lub Neptune 6.3+. Xbox One, Series, 360, DualShock 3 i 4. Autor wymienia też DualSense, który w tej wersji czekał na test sprzętowy. | `unipad.state` udostępnia obie gałki, spusty 0–1023, przyciski i obsługę silników od wersji 3 struktury stanu. |
| [xbox360w 0.9.2](https://github.com/mariuszk911/x360w-class/tree/v0.9.2) | 68020+, AmigaOS 3.x, lowlevel V40+, Poseidon 6.x lub Neptune. Xbox 360 przewodowy i z odbiornikiem, przewodowy Xbox One. | `xbox360w.state` udostępnia obie gałki, spusty 0–255, przyciski i wibracje. |
| [HID w Neptune](https://github.com/rondoval/neptune-usb-stack/blob/main/classes/hid/hid.class.c#L6824-L6890) | Wymaga odpowiedniego mapowania urządzenia w klasie HID. | Rozszerzenie `ReadJoyPort` zwraca parę osi 0–255 na port. Obsługa silników przez `SetJoyPortAttrsA` zależy od konfiguracji i pada. |

Na Poseidonie używa się plików `.class`, na Neptune odpowiednich `.usbclass`. [Neptune ma własny interfejs klas](https://github.com/rondoval/neptune-usb-stack#compatibility-with-poseidon). Obie analizowane wersje sterowników padów wykluczają Poseidona 4.x. UniPad obsługuje wybrane odbiorniki USB, nie obsługuje Bluetooth.

**Rozdzielczość spustów zależy od protokołu.** UniPad zachowuje 10 bitów w [Xbox GIP](https://github.com/LemaruX/unipad.class/blob/v0.12/src/gip.c#L67). Dla [XUSB](https://github.com/LemaruX/unipad.class/blob/v0.12/src/xusb.c#L14-L26) i [Sony](https://github.com/LemaruX/unipad.class/blob/v0.12/src/sony.c#L35-L40) przelicza 8-bitowe próbki do tego samego zakresu.

## Co widzi gra

[Sterownik SDL12-RTG](../joystick/SDL_sysjoystick.c) udostępnia łącznie do czterech urządzeń. Najpierw sprawdza zajęte miejsca UniPad, następnie xbox360w i pozostałe porty lowlevel. Pomija cyfrową kopię pada na porcie przypisanym przez klasę. Wartość 255 oznacza brak takiego przypisania. Pad bez przypisania działa przez pełny interfejs USB.

| Odczyt w SDL 1.2 | UniPad i xbox360w |
|---|---|
| Osie 0, 1 i 2, 3 | Lewa i prawa gałka, X i Y. Góra ma wartość ujemną, dół dodatnią. Zakres od −32768 do 32767. |
| Osie 4, 5 | Lewy i prawy spust. Spoczynek 0, pełne wciśnięcie 32767. |
| Hat 0 | Krzyżak z przekątnymi. Przeciwne kierunki na jednej osi znoszą się. |
| Przyciski 0–6 | A, B, Start/Menu, Y, X, RB, LB. Odpowiadają kolejności CD32. |
| Przyciski 7–10 | Back/View, wciśnięcie lewej gałki, wciśnięcie prawej gałki, Guide. |
| Przycisk 11 | Tylko UniPad. Share lub kliknięcie panelu dotykowego, jeżeli pad je zgłasza. |

SDL wysyła zdarzenia zmian osi, krzyżaka i przycisków. Po odłączeniu pada USB lub usunięciu klasy kolejne odpytanie zeruje jego stan. Pad ponownie podłączony do tego samego miejsca tej samej klasy odzyskuje sterowanie. Aby wykryć nowe miejsca, inną klasę lub nowe przypisania portów, zamknij joysticki i ponownie zainicjalizuj podsystem. [SDL 1.2](https://www.libsdl.org/release/SDL-1.2.15/docs/html/joystick.html) nie udostępnia wibracji. Sterownik SDL nie uruchamia silników.

### Porty i starsze gry

Pozostałe porty SDL odczytuje w kolejności 1, 0, 2, 3. Nazwy urządzeń SDL numerują porty od 1, więc `Port 2` oznacza `ReadJoyPort(1)`. Joystick ma dwie osie cyfrowe i dwa przyciski, CD32 ma siedem przycisków. Rozszerzenie HID udostępnia dwie osie analogowe z punktem środkowym 128 oraz siedem przycisków. Sterownik rozpoznaje też tryb analogowy ustawiony przez użytkownika. Nie zmienia ustawień portów.

Dla gry oczekującej cyfrowych kierunków na osiach 0 i 1 ustaw w AmigaShell przed uruchomieniem gry

```text
Set SDL_AMIGA_JOYSTICK cd32
```

Ten tryb korzysta ze zwykłego odczytu lowlevel. Pad USB musi być przypisany do portu i przedstawiany przez klasę jako CD32. Do automatycznego wykrywania wrócisz poleceniem `Unset SDL_AMIGA_JOYSTICK`.

W trybie automatycznym SDL pomija dodatkowy port cyfrowy 2 lub 3, jeśli zgłasza taki sam typ urządzenia jak odpowiednio port 0 lub 1. Niektóre wersje lowlevel powielają w ten sposób fizyczny pad. Przy niezależnych urządzeniach tego samego typu można jawnie wskazać porty lowlevel, np. `Set SDL_AMIGA_JOYPORTS 123`. Zmienna zawiera cyfry od 0 do 3 i nie zmienia kolejności. Pełne urządzenia USB zachowują pierwszeństwo. `Unset SDL_AMIGA_JOYPORTS` przywraca automatyczne filtrowanie.

## Próba na Amidze

[gamepad-probe.c](../tests/gamepad-probe.c) to osobny klient diagnostyczny. W AmigaShell uruchom wersję statyczną z katalogu zawierającego program. W tym buildzie potrzebny jest procesor 68020 lub nowszy z FPU.

```text
Stack 1048576
gamepad-probe-static --watch >RAM:gamepad.log
```

W ciągu około 10 sekund porusz każdą gałką osobno, naciśnij stopniowo oba spusty, sprawdź krzyżak i puść przyciski. Bez `--watch` program zapisuje jedną próbkę. Nie przestawia portów ani nie włącza silników.

- `unipad.state` i `xbox360w.state` pokazują dane SDK dla podłączonych padów. `absent` oznacza brak publicznego semafora danej klasy w chwili odczytu. `slots` podaje liczbę miejsc.
- `lowlevel[0..3]` pokazuje stan systemowych portów. `analog=x,y` pojawia się wyłącznie po rozpoznaniu typu analogowego.
- `SDL[i]` pokazuje odczyt gry. Dla CD32 kolejne cyfry oznaczają Red, Blue, Play, Yellow, Green, Forward i Reverse. Numery portu, miejsca w SDK i indeksu SDL są niezależne. Odczyty następują kolejno.

Przykład [input-check](../examples/input-check.c) pokazuje oba drążki, spusty i przyciski pierwszego urządzenia. Zielony znacznik porusza się pod wpływem lewej gałki lub krzyżaka. Pomarańczowa kropka pokazuje prawą gałkę, a dwa paski pod nią pokazują spusty.

### Budowanie i pochodzenie nagłówków

Standardowe [budowanie testów](../tests/build-tests.ps1) tworzy `tests/bin/gamepad-probe-static` oraz z parametrem `-Shared` także `tests/bin/gamepad-probe-shared`. Wariant shared wymaga odpowiadającej archiwum biblioteki `LIBS:SDL12RTG.library`. Nie zmieniono publicznych nagłówków ani tablicy wektorów.

AmigaDev dostarcza `libraries/lowlevel_ext.h`. Prywatne nagłówki interfejsów klas znajdują się w [joystick/amiga](../joystick/amiga/). Nie jest potrzebne SDK stosu USB.

- [unipad.h z wydania 0.12](https://github.com/LemaruX/unipad.class/blob/v0.12/include/unipad/unipad.h), Leigh „Lemaru” Russ, [MPL 2.0](../joystick/amiga/unipad-LICENSE.txt). [Instrukcja SDK](https://github.com/LemaruX/unipad.class/blob/v0.12/developer/unipad-dev.guide).
- [xbox360w.h z wydania 0.9.2](https://github.com/mariuszk911/x360w-class/blob/v0.9.2/Developer/include/xbox360w.h), Serkan, [MIT](../joystick/amiga/xbox360w-LICENSE.txt). [Instrukcja SDK](https://github.com/mariuszk911/x360w-class/blob/v0.9.2/Docs/DEVELOPER_GUIDE.md).

## Próba portów przed integracją

Osobna kopia profilu Amiga SDL FORK TEST GAMEPAD, Workbench 3.1, Exec 40.10, lowlevel.library 40.35, 68060 z FPU, JIT wyłączony, Workbench P96 na Zorro III 32 MB. Programy 68020 z FPU, GCC 16, -O2, nix20. Jeden emulowany pad CD32, mysz na porcie 0. Diagnostyka działa w AmigaShell bez ustawiania trybu wideo.

[Testy joysticka](../tests/joystick.c) static, shared i samples zakończyły się `PASS joystick`. Oba warianty próbnika odczytały Blue i Play przy wychyleniu w prawo i w górę. Wersja statyczna w trybie `--watch` zebrała 21 próbek.

| Stan jednego pada | ReadJoyPort(1) i ReadJoyPort(3) | Osie SDL | Przyciski SDL | Próbki |
|---|---|---|---|---|
| Prawo, góra, Blue i Play | 0x10820009 | 32767, −32768 | 0110000 | 4 |
| Spoczynek | 0x10000000 | 0, 0 | 0000000 | 5 |
| Lewo, dół, Red | 0x10400006 | −32768, 32767 | 1000000 | 12 |

Port 3 w tej konfiguracji powtarzał port 1. Samo wykrycie typu CD32 na dodatkowym porcie grozi podwojeniem liczby urządzeń. Równość próbek również nie wystarcza do ustalenia tożsamości dwóch padów.

## Testy po integracji

Na Workbenchu 3.1 w WinUAE przeszły oba warianty biblioteki i odczyt pikseli z okna przykładu. [Konfiguracja, wyniki i sumy plików](../validation/2026-12-25-gamepads/README.md).

[Test gamepad](../tests/gamepad.c) publikuje syntetyczny stan klas przez semafory Exec wyłącznie w trybie `--fixture` na prywatnym systemie testowym. Sprawdza kontrolki, zdarzenia, odłączenie, błędne rekordy, tryb CD32 i pomijanie duplikatów. [Test joysticka](../tests/joystick.c) podaje także próbki rozszerzenia HID. Do sprawdzenia na sprzęcie pozostaje komunikacja z fizycznymi padami i klasami USB.

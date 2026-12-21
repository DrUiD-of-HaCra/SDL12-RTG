# Opcjonalny MiniGL w SDL12-RTG

SDK testowe SDL 1.2.15-RTG r11 dla AmigaOS 3.x, RTG, GCC 16, stosowego ABI 68k i FPU. Biblioteki zbudowano dla 68020. Klient 68060 może użyć tych samych archiwów. Obowiązuje licencja SDL z pliku `COPYING`. Pakiet nie zawiera sterowników 3D.

## Budowanie

W katalogu repozytorium wykonaj w PowerShellu poniższe polecenia. Skrypt testowy buduje klientów z rozpakowanego `build/minigl-sdk.zip`. Instalacja we wspólnym SDK pozostaje bez zmian.

```powershell
.\build.ps1
.\build.ps1 -Shared
.\tests\build-minigl.ps1
```

W katalogu rozpakowanego SDK możesz zbudować przykład z wiersza poleceń. Poniższe komendy zakładają toolchain w PATH. Dla 68060 zamień `-mcpu=68020` na `-mcpu=68060`.

```text
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl.c lib/libSDL.a -lm -o static-proc
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl.c lib/libSDL12RTG.a -lm -o shared-proc
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -DLINK_GL examples/minigl.c lib/libGL.a lib/libSDL.a -lm -o static-link
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude -DLINK_GL examples/minigl.c lib/libGL.a lib/libSDL12RTG.a -lm -o shared-link
```

Wariant shared wymaga odpowiadającego mu `Libs/SDL12RTG.library` w amigowym `LIBS:`. Wektory `shared/SDL12RTG.def` pozostały bez zmian. Przykład sam otwiera cybergraphics.library od wersji 40, a w próbie wejścia intuition.library od 39. Do pomiaru VRAM używa Picasso96API na pierwszej karcie. Tryb cycles wymaga działającego AHI.

```text
Stack 1048576
shared-proc software
shared-proc opengl
shared-proc auto
shared-link opengl LIBS:minigl.library
shared-proc cycles
shared-proc input
```

## Kontrakt aplikacji

- Po `SDL_Init` ustaw `SDL_GL_DEPTH_SIZE` na 16 i `SDL_GL_DOUBLEBUFFER` na 1. Utwórz tryb 320 × 200, 16 bpp z `SDL_OPENGL`. Pełny ekran wymaga też `SDL_FULLSCREEN`.
- SDL otwiera `minigl.library` dopiero przy żądaniu GL lub jawnym `SDL_GL_LoadLibrary( NULL )`. Własną ścieżkę podaj przed pierwszym otwarciem. Używaj wyłącznie zgodnej biblioteki MiniGL. Ponowny wybór innej ścieżki wymaga zamknięcia wideo.
- Minimum dla lokalnego ABI to MiniGL Classic 29.1, wersja tablicy 5 i co najmniej 840 bajtów. Wersja 29.0 ma za krótką tablicę. Classic wymaga działającego Warp3D. Przetestowano Wazp3D oraz osobną bibliotekę MiniGL 30.0 z QuarkTex NG 1.2 beta 2. Samo otwarcie kontekstu nie potwierdza akceleracji.
- Po nieudanym `SDL_SetVideoMode` zapisz `SDL_GetError( )`. W testowanych przypadkach wystarczyło ponowne `SDL_SetVideoMode( 320, 200, 16, SDL_SWSURFACE )`. Używaj nowego wskaźnika. Tryb auto to decyzja aplikacji.
- Pobierz adresy przez `SDL_GL_GetProcAddress` po utworzeniu kontekstu. Alternatywnie połącz jawnie `lib/libGL.a` i wywołaj `SDL_MiniGL_Bind( )` przed pierwszym wywołaniem gl*. Sprawdź wynik równy zero. Archiwum buforuje adresy w EXE. Nie wymaga importu MiniGL, GLU ani nagłówków hosta.
- Jeden kontekst na urządzenie SDL. Przed zmianą trybu usuń tekstury. Po każdej zmianie pobierz adresy lub wykonaj Bind ponownie i odbuduj tekstury. Nie używaj starych adresów po wyjściu z GL. Prezentuj przez jedno `SDL_GL_SwapBuffers( )` na klatkę. HUD CPU może korzystać z osobnej powierzchni.
- Atrybuty czytaj przez `SDL_GL_GetAttribute` i sprawdzaj wynik. Classic 29.1 zwracał zera także przy działającym teście Z. Dla takich odczytów głębi i podwójnego buforowania SDL zgłasza brak wiarygodnych danych. QuarkTex zgłosił głębię 24 i double buffer 0. Żądanie 16 i 1 nie gwarantuje ich uzyskania.

## Nakładka SDL_OPENGLBLIT w r10

Wariant shared r11 zawiera SDL12RTG.library 1.12. Funkcje MiniGL z r10 wymagają co najmniej wersji 1.11. Po zmianie trybu użyj
`SDL_MiniGL_Bind( )` z nowego libGL.a albo pobierz funkcje osobno.
Tryb `SDL_OPENGLBLIT` zwraca powierzchnię RGBA 32 bpp również przy ekranie
16 bpp. Uwzględnij pitch. Użyj `SDL_MapRGBA`, żeby określić krycie.

1. Narysuj scenę GL. Wypełnij nakładkę przezroczystym kolorem i narysuj HUD.
2. Wywołaj `SDL_UpdateRects` dla fragmentów HUD albo `SDL_Flip` dla całej powierzchni. Przy kilku aktualizacjach można objąć je parą `SDL_GL_Lock` i `SDL_GL_Unlock`. Wewnątrz używaj tylko wywołań aktualizacji SDL.
3. Wywołaj raz `SDL_GL_SwapBuffers( )`. Powtórz rysowanie nakładki po każdorazowym wyczyszczeniu sceny.

SDL używa dwóch tekstur 64 × 64 i bufora roboczego 16 KiB. Stan śledzony przez adaptery SDL obejmuje m.in. bieżący kolor, teksturę, test alfa, mieszanie i viewport. Macierze projekcji i modelu wymagają po jednym wolnym miejscu na stosie. Bezpośrednie zmiany stanu przez prywatne wywołania MiniGL omijają adaptery. Classic ma ograniczoną precyzję RGBA4444.

## Kostka i pomiar

```text
m68k-amigaos-gcc -O2 -std=gnu99 -mcpu=68020 -mhard-float -mcrt=nix20 -D_HAVE_STDINT_H -Iinclude examples/minigl-cube.c lib/libGL.a lib/libSDL.a -lm -o cube
cube
cube bench
static-proc blit
```

Esc zamyka interaktywny pokaz. Tryb bench wykonuje 180 klatek po rozgrzewce.
Czasy draw_ms i swap_ms dotyczą wywołań po stronie klienta. total_ms obejmuje
także zdarzenia. Sterownik może wykonywać polecenia asynchronicznie.
Tryb blit sprawdza piksele nakładki w oknie i na pełnym ekranie.

## Dostępne funkcje

Pełne prototypy zawierają `include/SDL/SDL_opengl.h`, `SDL_minigl.h` i lista `SDL_glprocs.h`. Nagłówki udostępniają podzbiór OpenGL potrzebny klientowi.

- Stan i bufor obejmują glViewport, glClearColor, glClear, glEnable, glDisable, glDepthFunc, glDepthMask, glAlphaFunc, glBlendFunc, glGetError, glGetIntegerv, glGetString, glFinish, glFlush.
- Macierze obejmują glMatrixMode, glLoadIdentity, glLoadMatrixf, glMultMatrixf, glPushMatrix, glPopMatrix, glRotatef, glScalef, glTranslatef, glFrustum, glOrtho.
- Tekstury obejmują glGenTextures, glBindTexture, glTexParameteri, glTexImage2D, glTexSubImage2D, glDeleteTextures.
- Tablice obejmują glEnableClientState, glDisableClientState, glVertexPointer, glTexCoordPointer, glDrawArrays, glDrawElements.
- Tryb bezpośredni obejmuje glBegin, glEnd, glColor3f, glColor4f, glTexCoord2f, glVertex2f, glVertex3f, glVertex4f.
- Odczyt obrazu zapewnia glReadPixels.

Przykład używa trójskładnikowych pozycji z tablic i czteroskładnikowych wierzchołków bezpośrednich. Na Wazp3D przy rysowaniu z tablic sprawdzono kolory z tekstury. W próbie z samym glColor4f trójkąt z tablic był biały. Weryfikacja RPort odbywa się po klatce rozgrzewkowej. W pierwszej próbie QuarkTex po pojedynczej zamianie buforów RPort pokazał jeszcze tło okna.

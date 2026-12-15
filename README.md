# StereoLab — Interaktywna aplikacja wspomagająca naukę stereometrii 3D

**Projekt Grupowy (`ID-716`) / Realizacja Projektu Informatycznego (`RPI 2026/2027`)**  
**Wydział ETI, Politechnika Gdańska** | **Opiekun:** mgr inż. Sebastian Górski

---

## 1. Stos technologiczny i budowanie

- **Język i system budowania:** C++17 / C11, CMake (`>= 3.16`), MSVC (Visual Studio)
- **Okno, wejście i tekst 2D:** [SFML 2.6.2](https://www.sfml-dev.org/) (pobierane automatycznie przez `FetchContent`, linkowane statycznie bez modułów audio/network)
- **Grafika 3D:** OpenGL 3.3 + shadery GLSL 3.30
- **Loader OpenGL:** GLAD (wygenerowany dla OpenGL 3.3 Compatibility i umieszczony lokalnie w `external/glad/` — nie wymaga Pythona podczas budowania)
- **Matematyka 3D:** [GLM 1.0.1](https://github.com/g-truc/glm) (macierze projekcji/widoku, wektory, kwaterniony — pobierane przez `FetchContent`)

### Kompilacja (Windows / MSVC)

```powershell
cmake -S . -B out/build/x64-Debug
cmake --build out/build/x64-Debug
```

Plik wykonywalny powstaje w `out/build/x64-Debug/Stereometria3D.exe`.

### Aktualne sterowanie w aplikacji

| Akcja | Sterowanie |
| :--- | :--- |
| Ruch kamery przód / tył / boki (względem kierunku patrzenia) | `W` `S` `A` `D` |
| Ruch kamery w górę / w dół | `Space` / `Left Shift` |
| Obrót kamery (kwaternion) | Przytrzymanie `PPM` + ruch myszą |
| Zaznaczanie / odznaczanie wierzchołków bryły | `LPM` (kliknięcie w tło odznacza wszystkie) |

---

## 2. Struktura repozytorium

```text
StereoLab/
├── CMakeLists.txt                  # Konfiguracja CMake (SFML, GLM, GLAD, target Stereometria3D)
├── external/
│   └── glad/                       # Lokalny loader OpenGL 3.3 (glad.c, glad.h, khrplatform.h)
├── include/
│   ├── control/
│   │   ├── ClickManager.h          # System stref kliknięć 2D/3D (picking wierzchołków)
│   │   └── tools.h                 # Szkielet singletonu narzędzi roboczych
│   ├── render/
│   │   ├── cam.h                   # Kwaternionowa kamera 3D + projekcja worldToScreen (3D -> 2D)
│   │   ├── renderqueue.h           # Kolejka priorytetowa zadań renderowania (RQ)
│   │   ├── rendertask.h            # Hierarchia zadań renderowania (RenderSolid, RenderTooltip)
│   │   └── window.h                # Okno SFML + silnik OpenGL 3.3 (shadery, bryły, osie, siatka, tooltipy)
│   ├── solids/
│   │   ├── solid.h                 # Aktywny model bryły (Vertex, Edge, Face, Solid) z selekcją i kolejką rysowania
│   │   └── Solid3D.hpp             # Abstrakcyjny kontrakt brył dla modułu zadań JSON
│   ├── tasks/
│   │   ├── Task.hpp                # Struktury zadania stereometrycznego (Task, TaskStep, StepVisualization)
│   │   └── TaskValidator.hpp       # Interfejs walidatora zadań JSON i odpowiedzi liczbowych
│   └── utility/
│       ├── globalSettings.h        # Centralny singleton stałych (GS): kolory, rozmiary, światło, kamera, siatka
│       ├── num.h                   # Symboliczno-liczbowa struktura Var (AST + parser Recursive Descent)
│       ├── var3d.h                 # Wektor 3D oparty na Var (Var3)
│       └── vec.h                   # Lekkie wektory zmiennoprzecinkowe v2d, v3d
├── src/
│   ├── main.cpp                    # Punkt wejścia aplikacji i główna pętla klatki
│   └── tasks/
│       └── TaskValidator.cpp       # Implementacja walidatora zadań i sprawdzania odpowiedzi z tolerancją
├── assets/                         # Ikony narzędzi UI (Select.png, Length.png, Angle.png, icons.xcf)
├── data/
│   └── tasks/                      # Baza przykładowych zadań stereometrycznych w formacie JSON
├── docs/                           # Dokumentacja PG (DPP, DTP, Plakat, RPI, specyfikacja JSON)
├── scripts/                        # Prototyp 3D w przeglądarce (HTML) i skrypt walidacji JSON (Python)
└── .agents/skills/                 # Skille projektowe dla asystenta AI
```

---

## 3. Szczegółowy opis modułów (Codebase)

### 3.1. Moduł renderowania 3D i kamery (`include/render/`)

#### `window.h` — `Window`
Zarządza oknem `sf::RenderWindow`, kontekstem OpenGL 3.3 (24-bitowy Z-buffer, MSAA 4x, VSync), obsługą zdarzeń oraz całym potokiem renderowania 3D i 2D.
- **Flagi trybów renderowania:**
  - `bool Wireframe` — po włączeniu pomija rysowanie ścian bryły (zostają krawędzie i punkty).
  - `bool drawGrid` — włącza/wyłącza rysowanie nieskończonej siatki na 3 płaszczyznach (`XY`, `XZ`, `YZ`).
- **5 wbudowanych shaderów GLSL 3.30:**
  1. **`faceProgram` (`drawFaces`):** trianguluje ściany (trójkąty, czworokąty, wielokąty wypukłe), pilnuje orientacji normalnych na zewnątrz bryły, stosuje oświetlenie kierunkowe z góry w dół (`LightDirection = (0, -1, 0)`) przez iloczyn skalarny normalnej + `AmbientLight`, sortuje ściany od najdalszej do najbliższej dla poprawnej półprzezroczystości i obsługuje kolor per ściana (`FaceColor` / `FaceColorActive`).
  2. **`edgeProgram` (`drawEdges`):** przycina krawędzie do `near-plane` w przestrzeni widoku i rozszerza je w vertex shaderze na screen-space quady o dokładnej grubości w pikselach (`EdgeThickness`), z kolorem per krawędź (`EdgeColor` / `EdgeColorActive`).
  3. **`vertexProgram` (`drawVertices`):** rysuje każdy wierzchołek jako billboard z gładko antyaliasowanym kołem (`fwidth` + `smoothstep` w fragment shaderze) o promieniu świata `VertexRadius` — dzięki perspektywie punkty automatycznie maleją wraz z odległością od kamery. Obsługuje `VertexColor` / `VertexColorActive`.
  4. **`axisProgram` (`drawCoordinateAxes`):** rysuje nieskończone osie `X`, `Y`, `Z` w kolorach RGB (bez grotów) wraz z prostopadłymi kreskami podziałki co `1` jednostkę, dynamicznie podążające za pozycją kamery i wygaszane na dystansie `GridFadeDistance`.
  5. **`gridProgram` (`drawInfiniteGrid`):** proceduralny shader nieskończonej siatki na 3 płaszczyznach (`XY`, `XZ`, `YZ`) zakotwiczonych w całkowitych współrzędnych świata; używa `fwidth()` (stała grubość linii bez mory), `discard` poza liniami (pełna przezroczystość oczek), wyróżnia dodatni oktant (`x, y, z >= 0`), przygasza ujemne oktanty i wygasza płaszczyzny przy patrzeniu krawędziowym oraz w oddali.
- **Nakładka 2D (`drawTooltip`):** przełącza stan OpenGL (`pushGLStates()` / `popGLStates()`), aby rysować etykiety tekstowe SFML (`sf::Text`) nad sceną 3D.
- **Zdarzenia (`handleEvents`):** obsługa zamknięcia okna, aktualizacji `glViewport` i `GS::Get().ScreenRes` przy `Resized` oraz przekazywania kliknięć `LPM` do `ClickManager::Get().Run(mx, my)`.

#### `cam.h` — `Camera` *(singleton `Camera::Get()`)*
- Przechowuje `FOV`, `glm::vec3 position` oraz orientację jako kwaternion `glm::quat orientation`.
- Wyznacza kierunki lokalne (`getForward()`, `getRight()`, `getUp()`) i macierze (`getViewMatrix()`, `getProjectionMatrix(aspect)`). Bryły są rysowane wprost w układzie `(0, 0, 0)` — pozycja kamery trafia wyłącznie jako offset w macierzy widoku.
- `update(dt, window)` realizuje płynny, niezależny od FPS ruch `WSAD` / `Space` / `LShift` oraz obrót kwaternionem przy przytrzymanym `PPM` (z ograniczeniem pitchu przed przewróceniem przez pion).
- **`worldToScreen(worldPos, outX, outY)`:** globalna funkcja rzutująca dowolny punkt 3D ze świata na piksele okna SFML (`[0..W, 0..H]`, oś Y w dół); zwraca `false` dla punktów za kamerą lub poza zakresem `near`/`far`. Używana zarówno przez picking (`ClickManager`), jak i pozycjonowanie tooltipów (`Solid::draw`).

#### `rendertask.h` i `renderqueue.h` — kolejka renderowania (`RQ`)
- `RenderTask` (z wirtualnym destruktorem) oraz pochodne `RenderSolid` (`type = RT_SOLID`, `priority = 3`) i `RenderTooltip` (`type = RT_TOOLTIP`, `priority = 4`, pola `text`, `x`, `y`).
- `RenderQueue` (`RQ::Get()`) przechowuje `std::priority_queue` sortowaną komparatorem `RenderTaskCompare` rosnąco po `priority` — niższy priorytet (bryły) rysuje się najpierw, a wyższy (tooltipy / nakładki) na wierzchu.

---

### 3.2. Geometria i bryły 3D (`include/solids/`)

#### `solid.h` — `Unit`, `Vertex`, `Edge`, `Face`, `Solid`
Aktywna reprezentacja bryły wyświetlanej na scenie:
- **`Vertex`** *(dziedziczy po `Unit`, `Var3`, `Clickable`)*: przechowuje dokładne współrzędne `Var x, y, z`, `id`, `name`, flagę `selected` oraz własną strefę kliknięcia `ClickZoneVertex` rejestrowaną automatycznie w `ClickManager`. Kliknięcie przełącza `selected`.
- **`Edge`**: łączy `Vertex* p1, p2`, posiada `selected` oraz metodę `length()` wyliczającą dokładną symboliczną długość odcinka jako obiekt `Var` ($\sqrt{\Delta x^2 + \Delta y^2 + \Delta z^2}$).
- **`Face`**: przechowuje wektor wierzchołków `std::vector<Vertex*> v` oraz flagę `selected`.
- **`Solid`**: agreguje `vertices`, `edges`, `faces`, posiada generator `genPyramid()` (ostrosłup prawidłowy czworokątny o wierzchołkach `A, B, C, D, S`) oraz metodę `draw()`, która wrzuca do `RenderQueue`:
  - `RenderSolid` dla całej bryły,
  - `RenderTooltip` (z treścią i ekranowymi współrzędnymi `x, y` policzonymi przez `Camera::worldToScreen`) dla każdego zaznaczonego (`selected == true`) wierzchołka, krawędzi i ściany.

#### `Solid3D.hpp` — `stereometria::Solid3D`
Abstrakcyjny interfejs bazowy dla docelowej polimorficznej hierarchii brył powiązanej z modułem zadań JSON (`getTypeId`, `setDimension`, `updateGeometry`, `getBaseArea`, `getLateralSurfaceArea`, `getTotalSurfaceArea`, `getVolume`, `NamedSegment`, `NamedAngle`).

---

### 3.3. Interakcja i wybieranie elementów (`include/control/`)

- **`ClickManager.h`** — `Clickable`, `ClickZone`, `ClickZoneCircle`, `ClickZoneVertex`, `ClickManager` (`CM::Get()`):
  - Umożliwia rejestrację i usuwanie stref kliknięć (`RegisterZone`, `RemoveZone`).
  - `ClickZoneVertex::isClicked(iX, iY)` rzutuje współrzędne 3D (`Var* X, Y, Z`) na ekran 2D przez `Camera::Get().worldToScreen(...)` i sprawdza trafienie w promieniu `r` pikseli.
  - `CM::Get().Run(x, y)` testuje wszystkie zarejestrowane strefy; jeśli użytkownik kliknie w pusty obszar, wywołuje `UnClick()` na wszystkich obiektach.
- **`tools.h`** — `Tools` (`Tools::Get()`): szkielet menedżera aktywnych narzędzi (Selekcja, Pomiar długości, Pomiar kąta — przygotowane ikony w `assets/`).

---

### 3.4. Silnik wyrażeń matematycznych i konfiguracja (`include/utility/`)

#### `num.h` — `namespace NP` i `class Var`
Własna, bezpieczna pamięciowo struktura wyrażeń matematycznych (AST) oparta na inteligentnych wskaźnikach `std::shared_ptr<NP::Primitive>` (`NP::Ptr`):
- **Węzły `NP::`:** `Primitive` (baza z wirtualnym destruktorem, `strValue()`, `dbValue()`), `Whole`, `Decimal`, `Fraction`, `Addition`, `Subtraction`, `Multiplication`, `Division`, `Parenthesis`, `Root`, `Power`, `PI`.
- **Klasa `Var`:**
  - Przeciążone operatory `+`, `-`, `*`, `/`, `=`, metoda `sqrt()`, wyliczanie wartości `val()` oraz wypisywanie `printStr()`.
  - Współdzielenie poddrzew przez `shared_ptr` (brak wycieków pamięci, *double free* i wiszących wskaźników przy wyrażeniach typu `dx * dx` czy `l = l.sqrt()`).
  - **Parser tekstowy `genFromText(std::string)`:** potok *sanitaryzacja → tokenizacja → walidacja → parser **Recursive Descent*** (`rdParseExpr`, `rdParseTerm`, `rdParseUnary`, `rdParsePrimary`) obsługujący kolejność działań, unarne `+/-`, nawiasy, `ROOT(val, n)`, `POWER`/`POW(val, n)`, `PI` oraz liczby całkowite i dziesiętne.

#### `var3d.h` (`Var3`), `vec.h` (`v2d`, `v3d`)
- `Var3` — trójwymiarowy punkt/wektor ze składowymi `Var x, y, z` (wykorzystywany jako baza dla `Vertex`).
- `v2d`, `v3d` — lekkie struktury float 2D/3D do ustawień okna i kierunków.

#### `globalSettings.h` — `GlobalSettings` *(singleton `GS::Get()`)*
Centralne miejsce na wszystkie stałe konfiguracyjne aplikacji:
- rozdzielczość okna (`ScreenRes`) i kolor tła (`BackgroundColor`),
- kolory elementów bryły w stanie zwykłym i zaznaczonym (`VertexColor`/`Active`, `EdgeColor`/`Active`, `FaceColor`/`Active`),
- rozmiary geometrii (`VertexRadius`, `EdgeThickness`),
- parametry oświetlenia (`LightDirection`, `AmbientLight`),
- parametry kamery (`CameraMoveSpeed`, `CameraMouseSensitivity`, `CameraNearPlane`, `CameraFarPlane`),
- parametry osi i nieskończonej siatki (`AxisX/Y/ZColor`, `AxisThickness`, `AxisTickThickness`, `AxisTickHalfLength`, `GridColor`, `GridLineWidth`, `GridNegativeAlphaScale`, `GridFadeDistance`).

---

### 3.5. Moduł zadań JSON, zasoby, dokumentacja i skrypty

- **`include/tasks/Task.hpp`**, **`include/tasks/TaskValidator.hpp`**, **`src/tasks/TaskValidator.cpp`**: struktury zadań krok-po-kroku (`Task`, `TaskStep`, `StepVisualization`) oraz walidator poprawności zadań i odpowiedzi liczbowych z tolerancją $\epsilon$.
- **`data/tasks/`**: przykładowe zadania maturalne JSON (`ostrostup_czworokatny_kat_01.json`, `graniastoslup_przekatna_01.json`).
- **`assets/`**: grafiki ikon narzędzi UI (`Select.png`, `Length.png`, `Angle.png`, projekt `icons.xcf`).
- **`docs/`**: dokumentacja projektowa PG (`DPP_wer. 1.00.docx`, `DTP_wer. 1.00.docx`, `Plakat.wer 1.00.docx`, raporty w `docs/RPI/`, specyfikacja `zakres_stereometrii_i_format_json.md`).
- **`scripts/`**:
  - `preview_tasks_3d.html` — niezależny prototyp wizualny 3D w przeglądarce,
  - `validate_tasks.py` — skrypt walidujący wszystkie pliki JSON w `data/tasks/` (`python scripts/validate_tasks.py`).
- **`.agents/skills/`**: wytyczne architektoniczne i dokumentacyjne dla asystenta AI (`stereometria-arch-cpp`, `stereometria-zadania-json`, `pg-dokumentacja-projektowa`).

---

## 4. Przepływ pojedynczej klatki aplikacji

```mermaid
flowchart LR
    Input["Window::handleEvents (LPM, Resized, Closed)"] --> CM["ClickManager::Run (worldToScreen -> OnClick / UnClick)"]
    Cam["Camera::update (WSAD, Space/Shift, PPM)"] --> Scene["Solid::draw (RenderSolid + RenderTooltip)"]
    CM --> Scene
    Scene --> RQ["RenderQueue (priority: 3 Solid -> 4 Tooltip)"]
    RQ --> Display["Window::Display (Grid -> Axes -> Solids -> Tooltips)"]
```

---

## 5. Koncepcja zadań i interakcji z bryłą

Elementy bryły (wierzchołki, krawędzie, ściany oraz nazwane odcinki i kąty ze schematu `Solid3D.hpp`) wspierają **dwa tryby pracy ucznia**:
1. **Tryb samodzielnej eksploracji (Picking):** uczeń klika elementy bezpośrednio na modelu 3D, podświetlając je kolorami `Active` i wyświetlając ich parametry (współrzędne, dokładne długości `Var`, etykiety), co pozwala zauważyć trójkąty pomocnicze i weryfikować zaznaczone elementy względem klucza w JSON-ie.
2. **Tryb podpowiedzi („krok po kroku”):** aplikacja prowadzi ucznia przez kolejne kroki z pliku JSON, podświetlając na bryle wskazane ściany, odcinki, kąty i trójkąt pomocniczy oraz weryfikując odpowiedzi liczbowe z zadaną tolerancją.

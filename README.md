# ♟️ ChessEngine — Silnik Szachowy

Dwie wersje silnika szachowego zaimplementowane w C++.
- **Minimax (Negamax)** z tablicą transpozycji i heurystykami oceny pozycji,
- **MCTS (Monte Carlo Tree Search)** z głęboką siecią neuronową.

Projekt stanowi pracę magisterską.

---

## Wymagania systemowe

### Bazel

Projekt wymaga dokładnie **Bazel w wersji `8.5.1`** (zdefiniowanej w pliku `.bazelversion`).  
Wyższe wersje mogą nie być kompatybilne z użytymi zależnościami lub wymagać aktualizacji zależności w `MODULE.bazel`.

Instalacja za pomocą [Bazelisk](https://github.com/bazelbuild/bazelisk) jest zalecana, ponieważ automatycznie pobiera wymaganą wersję:

```bash
# Linux (via npm)
npm install -g @bazel/bazelisk

# lub pobierz binarnie
curl -Lo bazelisk https://github.com/bazelbuild/bazelisk/releases/latest/download/bazelisk-linux-amd64
chmod +x bazelisk
sudo mv bazelisk /usr/local/bin/bazel
```

Aby uniknąć ręcznej konfiguracji ścieżek, uruchamiaj komendy Bazela bezpośrednio przez Developer `PowerShell for VS`. Ten dedykowany terminal deweloperski ma już automatycznie wszystkie ścieżki do kompilatora MSVC i linkera.

### Kompilator

- **Linux**: Clang (ustawiany automatycznie przez `.bazelrc`)
- **Windows**: Clang-cl / MSVC

### LibTorch (wymagane dla silnika MCTS/NN)

LibTorch to biblioteka C++ PyTorcha. Musi być zainstalowana **ręcznie** w systemie, ponieważ Bazel linkuje ją jako zewnętrzną zależność lokalną.
Silnik działa zarówno z CPU jak i GPU.

**Domyślna ścieżka instalacji:** `/opt/libtorch`

#### Instalacja LibTorch (CPU):

```bash
# Pobierz paczkę (sprawdź aktualną wersję na https://pytorch.org)
wget https://download.pytorch.org/libtorch/cpu/libtorch-cxx11-abi-shared-with-deps-2.7.0%2Bcpu.zip

# Wypakuj do /opt
unzip libtorch-cxx11-abi-shared-with-deps-2.7.0+cpu.zip
sudo mv libtorch /opt/libtorch
```

#### Instalacja LibTorch (CUDA):

```bash
# Wersja z CUDA 12.1 (dostosuj do swojej wersji CUDA)
wget https://download.pytorch.org/libtorch/cu121/libtorch-cxx11-abi-shared-with-deps-2.7.0%2Bcu121.zip
unzip libtorch-cxx11-abi-shared-with-deps-2.7.0+cu121.zip
sudo mv libtorch /opt/libtorch
```

#### Zmiana ścieżek instalacji LibTorch

W przypadku instalacji LibTorcha w innej lokalizacji niż domyślna, edytuj plik `extensions.bzl` w korzeniu projektu:

```python
def _libtorch_repo_impl(repository_ctx):
    # Zmień ścieżki na właściwe dla Twojego systemu:
    path = "/opt/libtorch"          # <-- ścieżka do głównego katalogu libtorch
    cuda_lib_path = "/opt/cuda/lib" # <-- ścieżka do bibliotek CUDA (jeśli używasz GPU)
```

Należy pamiętać też o aktualizacji `linkopts` w tej samej funkcji:
```python
"-L/opt/libtorch/lib",            # <-- ta sama ścieżka co `path + /lib`
"-Wl,-rpath,/opt/libtorch/lib",   # <-- jw.
```

### Python

Bazel automatycznie pobiera Pythona **3.13** przez `rules_python` wraz z wymaganymi bibliotekami. 

---

## Budowanie projektu (Bazel)

### Budowanie silnika Minimax

```bash
bazel build //src:chess_engine_minimax
```

### Budowanie silnika MCTS

```bash
bazel build //src:chess_engine_nn
```

### Budowanie wszystkiego

```bash
bazel build //...
```

### Build w trybie release (zalecane dla maksymalizacji wydajności)

```bash
bazel build --config=release //src:chess_engine_minimax
bazel build --config=release //src:chess_engine_nn
```

---

## Uwagi dotyczące systemu Windows

Projekt był rozwijany i testowany głównie na systemie **Linux**. Silnik klasyczny (**Minimax**) wspiera kompilację na systemie Windows, natomiast moduł **MCTS/NN** ze względu na specyficzne zależności oraz hardkodowane ścieżki do bibliotek LibTorch/CUDA (`/opt/...` w `extensions.bzl`) domyślnie wymaga środowiska Linux.

Gdy kompilujesz projekt na Windowsie, musisz pamiętać o dwóch kluczowych kwestiach:

### Wymagane narzędzia Visual C++ (MSVC)
Nawet jeśli `.bazelrc` konfiguruje kompilację przez `clang-cl`, linker i nagłówki systemowe Windows SDK są pobierane z narzędzi Microsoftu.

* Minimalny toolchain możesz postawić bez instalacji całego Visual Studio. Uruchom **PowerShell jako Administrator**:
  ```powershell
  Invoke-WebRequest -Uri "[https://aka.ms/vs/17/release/vs_buildtools.exe](https://aka.ms/vs/17/release/vs_buildtools.exe)" -OutFile "vs_buildtools.exe"
  .\vs_buildtools.exe --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive --norestart

## Uruchamianie silników

Po zbudowaniu projektu, pliki binarne znajdują się w katalogu `bazel-bin/src/`.

### Silnik Minimax

```bash
./bazel-bin/src/chess_engine_minimax
```

Silnik działa w trybie UCI i można go podłączyć do dowolnego GUI szachowego (np. Arena, CuteChess).

### Silnik MCTS/NN

```bash
./bazel-bin/src/chess_engine_nn --model ./weights/model.pt
```

#### Flagi silnika MCTS (`chess_engine_nn`):

| Flaga                   | Opis                                           | Domyślna wartość |
|-------------------------|------------------------------------------------|------------------|
| `-m, --model <ścieżka>` | **[wymagane]** Ścieżka do pliku modelu `.pt`   | —                |
| `-d, --device <typ>`    | Urządzenie obliczeniowe: `auto`, `cpu`, `cuda` | `auto`           |
| `--batch_size <n>`      | Rozmiar batcha dla sieci neuronowej            | `64`             |
| `--max_mb_tree <n>`     | Maksymalna pamięć (MB) na węzły drzewa MCTS    | `1024`           |

**Przykłady:**

```bash
# Uruchomienie na GPU z batchem 128
./bazel-bin/src/chess_engine_nn --model ./weights/model.pt --device cuda --batch_size 128

# Uruchomienie na CPU z ograniczoną pamięcią drzewa
./bazel-bin/src/chess_engine_nn --model ./weights/model.pt --device cpu --max_mb_tree 512
```

---

## Testy

### Uruchomienie wszystkich testów

```bash
bazel test //...
```

### Testy jednostkowe planszy (board)

```bash
bazel test //tests:board_test
```

### Testy bitboard

```bash
bazel test //tests:test_bitboard  # Uwaga: sprawdź nazwę w tests/BUILD.bazel
```

### Testy perft (weryfikacja generatora ruchów)

```bash
# Tryb perft uruchamia testy z optymalizacjami kompilatora
bazel test --config=perft //tests:perft
```

### Test rozegrania partii — Minimax

```bash
bazel test //tests:play_test_minimax
```

### Test rozegrania partii — MCTS

```bash
# Wymaga pliku weights/model.pt
bazel test //tests:play_test_mcts
```

### Test kodowania ruchów (Python)

```bash
bazel test //tests:nn_encoding
```

### Weryfikacja instalacji LibTorch

```bash
bazel test //tests:libtorch_check
```

### Test kompilatora

```bash
bazel test //tests:compiler_check
```

---

## Skrypty Pythona (trening i przygotowanie danych)

### Workflow treningu sieci neuronowej

```
PGN → [pgn_filter] → Filtrowane PGN → [pgn_parser] → data.bin → [nn.py] → model.pt
```

---

### 1. `pgn_filter` — filtrowanie partii PGN

Filtruje pliki PGN, zachowując tylko partie z graczy powyżej zadanego ELO. Łączy wiele plików w jeden.

```bash
bazel run //src/nn:pgn_filter -- <plik1.pgn> [plik2.pgn ...] <output.pgn> [opcje]
```

#### Flagi `pgn_filter`:

| Flaga                      | Opis                                                 | Domyślna wartość |
|----------------------------|------------------------------------------------------|------------------|
| `pgn_paths` (pozycyjny)    | Ścieżki do plików PGN wejściowych (jeden lub więcej) | —                |
| `output_path` (pozycyjny)  | Ścieżka do wyjściowego pliku PGN                     | —                |
| `--min-elo <n>`            | Minimalny ELO obojga graczy                          | `2400`           |
| `--max-games-per-file <n>` | Maksymalna liczba gier z jednego pliku               | `10000`          |

**Przykład:**

```bash
bazel run //src/nn:pgn_filter -- \
    /data/lichess_2023_01.pgn /data/lichess_2023_02.pgn \
    /data/filtered.pgn \
    --min-elo 2200 \
    --max-games-per-file 50000
```

---

### 2. `pgn_parser` — konwersja PGN do formatu binarnego

Parsuje plik PGN i konwertuje pozycje szachowe do binarnego formatu `.bin` używanego przez dataloader.

```bash
bazel run //src/nn:pgn_parser -- <ścieżka_do_pgn> <katalog_wyjściowy>
```

#### Argumenty `pgn_parser`:

| Argument                      | Opis                                   |
|-------------------------------|----------------------------------------|
| `pgn_path` (pozycyjny)        | Ścieżka do pliku `.pgn`                |
| `output_dir_path` (pozycyjny) | Katalog wyjściowy (zostanie utworzony) |

Skrypt tworzy w katalogu wyjściowym:
- `data.bin` — dane treningowe (pozycje + ruchy + wynik)
- `moves_mapping.txt` — lista wszystkich możliwych ruchów UCI
- `73_to_prediction_idx_mapping.cpp` — mapa indeksów dla C++

**Przykład:**

```bash
bazel run //src/nn:pgn_parser -- /data/filtered.pgn /data/dataset/
```

---

### 3. `nn` — trening sieci neuronowej

Trenuje sieć neuronową na zbiorze danych w formacie binarnym. Zapisuje najlepszy model jako `best_model.pt`.

```bash
bazel run //src/nn:nn -- --dataset_path <ścieżka> [opcje]
```

#### Flagi `nn.py`:

| Flaga                                       | Opis                                        | Domyślna wartość |
|---------------------------------------------|---------------------------------------------|------------------|
| `--dataset_path <ścieżka>`                  | **[wymagane]** Ścieżka do pliku `data.bin`  | —                |
| `--weights_path <ścieżka>`                  | Katalog zapisu modeli i logów               | `./weights`      |
| `--batch_size <n>`                          | Rozmiar batcha treningowego                 | `1024`           |
| `--blocks <n>`                              | Liczba bloków rezydualnych w sieci          | `10`             |
| `--channels <n>`                            | Liczba kanałów konwolucyjnych               | `256`            |
| `--iterations <n>`                          | Liczba iteracji treningowych                | `50000`          |
| `--threads <n>`                             | Liczba wątków DataLoadera                   | `4`              |
| `--use_se <bool>`                           | Użyj bloków Squeeze-and-Excitation          | `False`          |
| `--input_planes <n>`                        | Liczba płaszczyzn wejściowych               | `20`             |
| `--test_every_iterations <n>`               | Co ile iteracji oceniać na zbiorze testowym | `2000`           |
| `--save_train_history_every_iterations <n>` | Co ile iteracji zapisywać historię treningu | `100`            |
| `--test_size <f>`                           | Rozmiar zbioru testowego (0.0–1.0)          | `0.1`            |

**Przykłady:**

```bash
# Trening z domyślnymi parametrami
bazel run //src/nn:nn -- --dataset_path /data/dataset/data.bin

# Trening z mniejszą siecią (szybsze, do testów)
bazel run //src/nn:nn -- \
    --dataset_path /data/dataset/data.bin \
    --weights_path ./weights/small \
    --blocks 5 \
    --channels 64 \
    --iterations 10000 \
    --batch_size 512

# Trening z SE i niestandardowym podziałem testowym
bazel run //src/nn:nn -- \
    --dataset_path /data/dataset/data.bin \
    --blocks 10 \
    --channels 128 \
    --use_se True \
    --test_size 0.05 \
    --iterations 100000
```

Trening można przerwać w dowolnym momencie przez `Ctrl+C` — zostanie zapisany aktualny model oraz wykresy.

Skrypt automatycznie wykrywa GPU (CUDA). Po zakończeniu treningu w `--weights_path` pojawią się:
- `best_model.pt` — najlepszy model według early stopping
- `final_model.pt` — model z ostatniej iteracji
- `training_log.csv` — historia strat treningowych
- `test_log.csv` — historia dokładności na zbiorze testowym
- `dashboard_train.png` / `dashboard_test.png` — wykresy

---

## Architektura sieci neuronowej

Sieć `ChessNet` wzorowana na architekturze AlphaZero:

- **Wejście**: `20` płaszczyzn binarnych `8×8` (pozycja, kolory bierek, prawa do roszady, en passant itp.)
- **Trzon**: `N` bloków rezydualnych (domyślnie 10) z opcjonalnymi blokami Squeeze-and-Excitation (SE)
- **Głowica polityki (Policy Head)**: przewiduje ruch — wektor `1858` logitów (wszystkie legalnie możliwe ruchy w szachach)
- **Głowica wartości (Value Head)**: przewiduje wynik pozycji `[-1, 1]` (Tanh)

---

## Przydatne linki

- [Dokumentacja Bazel](https://bazel.build/docs)
- [Bazelisk — menedżer wersji Bazela](https://github.com/bazelbuild/bazelisk)
- [PyTorch — pobieranie LibTorch](https://pytorch.org/get-started/locally/)
- [CLI11 — parser argumentów C++](https://github.com/CLIUtils/CLI11)
- [Protokół UCI](https://www.chessprogramming.org/UCI)
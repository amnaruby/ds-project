# Vault Heist: The Living Vault

Vault Heist is a C++20 desktop game for practicing binary-tree traversals, binary search trees, AVL trees, Max Heaps, and Heap Sort. The project uses handwritten data structures and Raylib for the graphical interface.

## Requirements

- Windows 10/11, Visual Studio 2022 or newer with the C++ desktop workload and MSVC v145 toolset
- Raylib 6.2 for MSVC x64
- Set the `RAYLIB_DIR` environment variable to the Raylib package root (the directory containing `include` and `lib`) before opening Visual Studio. The project reads `$(RAYLIB_DIR)` for x64 Debug and Release.

## Build and run

1. Open `ds project.vcxproj`.
2. Select **Debug** and **x64**.
3. Build and start the `ds project` target.
4. Keep the `data` directory next to the project root. The game loads its level JSON, images, fonts, and audio from `data/`.

The project includes console modes. Run them from the project root (or from Visual Studio's Debugging > Command Arguments):

```text
x64\Debug\ds project.exe --test
x64\Debug\ds project.exe --benchmark
```

`--test` runs the model test suite and exits. `--benchmark` runs model-only experiments with event recording disabled and writes CSV rows to standard output. To save results, run `run_benchmarks.bat`; it writes `benchmark\results.csv`. Open that file in Excel or another spreadsheet app to sort, chart, and compare results. See `benchmark\BENCHMARK_GUIDE.md` for interpretation.

## Controls

| Input | Action |
| --- | --- |
| Mouse click | Select a room, answer a question, or operate a heap |
| Mouse wheel | Zoom tree/heap view |
| Drag empty canvas | Pan the tree view |
| Drag token | Place a room during traversal reconstruction |
| Drag pivot to LL/RR target | Complete the single-rotation challenge in level 3.2 |
| Space | Play/pause animation |
| Left / Right | Step backward / forward through the event animation |
| Z (Sandbox) | Undo the last Sandbox operation |
| H | Use a hint during a campaign level |
| F | Fit the tree to the view |
| Esc | Return to the campaign map or previous screen |

## Project layout

- `model/` - handwritten BinaryTree, BST, AVL, MaxHeap, event log, and validators
- `gui/` - Raylib screens, level logic, layout, rendering, and animation
- `data/levels/` - the 20 data-driven campaign level definitions
- `data/images/level-backgrounds/` - matching background art for all 20 levels
- `tests/` - model unit tests and test statistics
- `benchmark/` - model-only benchmark implementation, command helper, results, and guide
- `PROJECT_SPECIFICATIONS.pdf` - 8-12 page written report
- `PROJECT_SPECIFICATIONS.md` - editable report source and requirement status

See `DOCS.md`, `DECISIONS.md`, `COMPLEXITY_ANALYSIS.md`, and `LEVEL_GUIDE.md` for design, implementation, performance, and level data notes. Known requirement gaps are listed in the specifications report; the documents do not claim unimplemented random-seed generation or unverified GUI test coverage.

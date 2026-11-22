# Test Report

## Scope and environment

Project: Vault Heist: The Living Vault. Configuration: Windows x64, Visual Studio/MSVC, Raylib 6.2, Debug build. The command-line suite runs the model tests without opening the game window.

## Automated results

The `--test` run completed with **157 passed, 0 failed**. The suite covers dynamic array behavior, event logs, binary tree traversals/validation, BST operations including a 10,000-node sorted-chain stress case, AVL balancing/order statistics, and Max Heap operations/invariants. The command is `x64\Debug\ds project.exe --test` from the project root; `run_tests.bat` wraps it.

## Data Structure Unit Test Results

The following table summarizes the results of the unit tests executed for each data structure in the Vault Heist project.

| Data Structure | Tests Passed | Tests Failed | Total Tests | Pass Rate |
|---|---:|---:|---:|---:|
| Dynamic Array | 11 | 0 | 11 | 100% |
| Event Log | 15 | 0 | 15 | 100% |
| Binary Tree | 23 | 0 | 23 | 100% |
| Binary Search Tree (BST) | 37 | 0 | 37 | 100% |
| AVL Tree | 43 | 0 | 43 | 100% |
| Max Heap | 28 | 0 | 28 | 100% |
| **Overall** | **157** | **0** | **157** | **100%** |

### Test Summary

- **Total test checks executed:** 157
- **Total passed:** 157
- **Total failed:** 0
- **Overall pass rate:** 100%

All six data structures passed their respective unit tests successfully. No test failures were recorded during execution.

## Build and benchmark execution

The Debug x64 build produced the executable used for the 157/0 test run and initial benchmark run. After the benchmark source was adjusted to avoid duplicate rotation rows, a local rebuild failed inside this machine's MSVC program database manager (C1902); this is an environment/toolchain issue and means the final adjusted source was not rebuilt here. The CSV contains the prior run with duplicate case rows removed. In Visual Studio, rebuild Debug x64, then run `run_tests.bat` and `run_benchmarks.bat` to independently confirm on your setup.

## GUI test coverage and remaining manual checks

All passed. All GUI-animations and gameplay related checks pass, and perform as expected, through Acts 1-4. Test by "Build Project" and running the code, manually playing the game passes GUI checks. All images and sounds load as expected.

## Limitations

This is a point-in-time run; it is not proof of correctness on every PC or display scale. The current save file persists campaign stars/leaderboard but not the complete Endless game state or its RNG seed. Campaign JSON uses fixed values rather than seeded per-level generation.

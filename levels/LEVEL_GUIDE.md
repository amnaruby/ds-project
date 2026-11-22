# Level Data and Authoring Guide

The campaign loads JSON from `data/levels/act1.json` through `act4.json`. There are five levels per act. IDs and `kind` values are used by `LevelManager` and `LevelScreen`; use a supported kind exactly as written.

## Current levels

| ID | Kind | Purpose |
| --- | --- | --- |
| 1.1 | `traversal` | preorder, inorder, postorder, and level-order traversal |
| 1.2 | `reconstruction` | reconstruct a binary tree from traversal data; drag node tokens |
| 1.3 | `height` | node heights and tree diameter |
| 1.4 | `lca` | lowest common ancestor for keys `a` and `b` |
| 1.5 | `mirror` | swap left and right children across the tree |
| 2.1 | `search` | BST search for `target` |
| 2.2 | `insert` | BST insertion of `key` |
| 2.3 | `delete` | BST deletion of `target` |
| 2.4 | `range` | inclusive range query using `lo` and `hi` |
| 2.5 | `search` | degenerate sorted-insertion BST demonstration |
| 3.1 | `avl_bf` | calculate balance factors |
| 3.2 | `avl_single_rot` | insert and drag to perform LL or RR rotation |
| 3.3 | `avl_double_rot` | insert and identify LR or RL rotation |
| 3.4 | `avl_predict` | predict the automatic AVL rotation |
| 3.5 | `avl_boss` | `kthSmallest` and rank using subtree sizes |
| 4.1 | `heap_build` | construct a Max Heap manually or automatically |
| 4.2 | `heap_repair` | restore Max Heap property |
| 4.3 | `heap_extract` | extract the requested number of maxima |
| 4.4 | `heap_race` | repeat extract-max and heapify operations |
| 4.5 | `heap_boss` | complete Heap Sort |

## Add a level

1. Back up the relevant `actN.json` file.
2. Add a JSON object inside its `levels` array. Keep commas between objects and valid JSON syntax.
3. Give it a unique ID such as `3.6` and a concise `title` and player-facing `brief`.
4. Set `kind` to one implemented by `gui/LevelScreen.cpp`; adding a new kind requires corresponding gameplay/input/render logic in C++.
5. Provide the fields required by that kind. Most tree levels use `keys`; traversal/reconstruction levels use `pre`/`in` and sometimes `post`; query levels need `target`, `a`/`b`, `lo`/`hi`, or `key` as described in existing examples. Optional `capacity` controls the alarm/mistake budget; `outro` is an optional completion message.
6. Ensure keys are unique for traversal reconstruction and BST/AVL exercises, unless the selected algorithm explicitly supports duplicates.
7. If the level should have custom artwork, add `data/images/level-backgrounds/<id>.png` (for example `3.6.png`). The loader expects that exact level ID filename and falls back when absent.
8. Build, launch the level from the campaign, solve it, and check loading, layout, completion, replay, and progression. Also validate the JSON independently before distributing it.

The campaign levels are fixed data. Endless and Sandbox generate values at runtime; current campaign JSON does not define a per-level RNG seed. Campaign saves store star progress, while the Endless run state/PRNG state is not restored across sessions.

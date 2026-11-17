#ifndef LEVELMANAGER_H
#define LEVELMANAGER_H

#include <string>
#include "../model/DynArray.h"

// One level, read from data/levels/actN.json (see LEVEL_GUIDE.md).
struct LevelDef
{
    std::string id;       // "1.1"
    std::string title;
    std::string brief;    // story + objective text
    std::string kind;     // traversal, height, lca, search, insert, delete, todo
    std::string outro;    // optional text shown on the result screen
    int act;              // 1..4
    int number;           // 1..5 inside the act

    DynArray<int> pre;    // preorder values  (tree shape, with `in`)
    DynArray<int> in;     // inorder values
    DynArray<int> keys;   // BST keys, inserted in this order
    DynArray<int> orders; // traversal levels: 0 pre, 1 in, 2 post, 3 level
    int target;           // search / delete key
    int key;              // key to insert
    int valA;             // lca: first room value
    int valB;             // lca: second room value
    int capacity;         // 0 = default alarm capacity

    LevelDef() : act(1), number(1), target(0), key(0), valA(0), valB(0), capacity(0) {}
    bool playable() const { return kind != "todo"; }
};

class LevelManager
{
private:
    DynArray<LevelDef> levels;
    DynArray<int> stars;
    std::string prefix;      // folder prefix that leads to "data/"
    std::string loadError;

    void addPlaceholder(int act, int number);

public:
    LevelManager();

    // Finds the data folder (current folder, or up to 3 folders above it) and loads all levels.
    void loadAll();

    // Looks for a data file in a few likely folders; returns "" if not found.
    static std::string FindData(const std::string& relativePath);
    std::string dataPath(const std::string& relativePath) const { return prefix + relativePath; }

    int count() const { return levels.size(); }
    const LevelDef& get(int i) const { return levels[i]; }
    const std::string& error() const { return loadError; }

    int  starsOf(int i) const { return stars[i]; }
    void setStars(int i, int s);          // keeps the best result and saves progress
    bool unlocked(int i) const;

    void saveProgress() const;
    void loadProgress();
};

#endif

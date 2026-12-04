#ifndef LEVELMANAGER_H
#define LEVELMANAGER_H

#include <string>
#include <cstdint>
#include "../model/DynArray.h"

struct AvlCaseChoice
{
    std::string label;
    std::string generation;
    std::uint32_t seed;
    DynArray<int> keys;
    int key;
    AvlCaseChoice() : seed(0), key(0) {}
};

struct LevelDef
{
    std::string id;
    std::string title;
    std::string brief;
    std::string kind;
    std::string generation;
    std::string outro;
    int act;
    int number;
    std::uint32_t seed;

    DynArray<int> pre;
    DynArray<int> in;
    DynArray<int> post;
    DynArray<int> keys;
    DynArray<int> orders;
    DynArray<AvlCaseChoice> avlChoices;
    int target;
    int key;
    int valA;
    int valB;
    int capacity;

    LevelDef() : act(1), number(1), seed(0), target(0), key(0), valA(0), valB(0), capacity(0) {}
    bool playable() const { return kind != "todo"; }
};

class LevelManager
{
private:
    DynArray<LevelDef> levels;
    DynArray<int> stars;
    std::string prefix;
    std::string loadError;

    void addPlaceholder(int act, int number);

public:
    LevelManager();

    void loadAll();

    static std::string FindData(const std::string& relativePath);
    std::string dataPath(const std::string& relativePath) const { return prefix + relativePath; }

    int count() const { return levels.size(); }
    const LevelDef& get(int i) const { return levels[i]; }
    const std::string& error() const { return loadError; }

    int  starsOf(int i) const { return stars[i]; }
    void setStars(int i, int s);
    bool unlocked(int i) const;

    void saveProgress() const;
    void loadProgress();
};

#endif

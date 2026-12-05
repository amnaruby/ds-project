#include "LevelManager.h"
#include "JsonLoader.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <random>
#include <utility>
#include <vector>

using namespace std;

LevelManager::LevelManager() {}

std::string LevelManager::FindData(const std::string& relativePath)
{
    const char* prefixes[5] = { "", "../", "../../", "../../../", "../../../../" };
    for (int prefixIndex = 0; prefixIndex < 5; prefixIndex++)
    {
        std::string candidatePath = std::string(prefixes[prefixIndex]) + relativePath;
        std::ifstream candidateFile(candidatePath.c_str());
        if (candidateFile.is_open()) return candidatePath;
    }
    return "";
}

void LevelManager::addPlaceholder(int act, int number)
{
    LevelDef placeholder;
    placeholder.act = act;
    placeholder.number = number;
    placeholder.id = std::to_string(act) + "." + std::to_string(number);
    placeholder.title = "Coming soon";
    placeholder.kind = "todo";
    placeholder.brief = "This level is not built yet.";
    levels.push_back(placeholder);
}

static void readIntArray(const JsonValue* arrayValue, DynArray<int>& outputValues)
{
    if (!arrayValue) return;
    for (int valueIndex = 0; valueIndex < arrayValue->count(); valueIndex++)
        outputValues.push_back(arrayValue->at(valueIndex)->asInt());
}

static bool hasMaxHeapViolation(const DynArray<int>& arr)
{
    for (int i = 0; i < arr.size(); i++)
    {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        if (l < arr.size() && arr[i] < arr[l]) return true;
        if (r < arr.size() && arr[i] < arr[r]) return true;
    }
    return false;
}

static void ensureHeapRepairViolations(DynArray<int>& keys)
{
    if (keys.size() < 2) return;
    if (!hasMaxHeapViolation(keys))
    {
        int n = keys.size();
        int last = keys[n - 1];
        for (int i = n - 1; i > 0; i--)
            keys[i] = keys[i - 1];
        keys[0] = last;

        if (!hasMaxHeapViolation(keys) && n >= 3)
        {
            int tmp = keys[1];
            keys[1] = keys[n - 1];
            keys[n - 1] = tmp;
        }
    }
}

namespace
{
    int bounded(std::mt19937& rng, int bound)
    {
        return bound > 0 ? static_cast<int>(rng() % static_cast<unsigned int>(bound)) : 0;
    }

    template<class T>
    void stableShuffle(std::vector<T>& values, std::mt19937& rng)
    {
        for (int i = static_cast<int>(values.size()) - 1; i > 0; --i)
            std::swap(values[i], values[bounded(rng, i + 1)]);
    }

    struct ShapeNode { int value; int left; int right; };

    void walkShape(const std::vector<ShapeNode>& nodes, int index,
        DynArray<int>& pre, DynArray<int>& in, DynArray<int>& post)
    {
        if (index < 0) return;
        pre.push_back(nodes[index].value);
        walkShape(nodes, nodes[index].left, pre, in, post);
        in.push_back(nodes[index].value);
        walkShape(nodes, nodes[index].right, pre, in, post);
        post.push_back(nodes[index].value);
    }

    void generateAct1(LevelDef& level)
    {
        std::mt19937 rng(level.seed);
        const int count = 6 + bounded(rng, 10);
        std::vector<int> values(count);
        for (int i = 0; i < count; ++i) values[i] = 10 + i * 7;
        stableShuffle(values, rng);
        std::vector<ShapeNode> nodes(1, ShapeNode{ values[0], -1, -1 });
        std::vector<std::pair<int, int>> slots{ { 0, 0 },{ 0, 1 } };
        for (int i = 1; i < count; ++i)
        {
            int pick = bounded(rng, static_cast<int>(slots.size()));
            auto slot = slots[pick];
            slots[pick] = slots.back(); slots.pop_back();
            int child = static_cast<int>(nodes.size());
            nodes.push_back(ShapeNode{ values[i], -1, -1 });
            if (slot.second == 0) nodes[slot.first].left = child;
            else nodes[slot.first].right = child;
            slots.push_back({ child, 0 }); slots.push_back({ child, 1 });
        }
        level.pre.clear(); level.in.clear(); level.post.clear();
        walkShape(nodes, 0, level.pre, level.in, level.post);
        if (level.kind == "lca")
        {
            int first = bounded(rng, count), second = bounded(rng, count - 1);
            if (second >= first) ++second;
            level.valA = nodes[first].value; level.valB = nodes[second].value;
        }
    }

    void generateAct2(LevelDef& level)
    {
        std::mt19937 rng(level.seed);
        int count = level.generation == "bst_skewed" ? 12 : 8 + bounded(rng, 5);
        std::vector<int> values(count);
        for (int i = 0; i < count; ++i) values[i] = 20 + i * 11;
        if (level.generation != "bst_skewed") stableShuffle(values, rng);
        level.keys.clear(); for (int v : values) level.keys.push_back(v);
        if (level.kind == "search" || level.kind == "delete") level.target = values[bounded(rng, count)];
        else if (level.kind == "insert") level.key = values.back() + 13;
        else if (level.kind == "range")
        {
            std::sort(values.begin(), values.end());
            level.valA = values[count / 4]; level.valB = values[(count * 3) / 4];
        }
    }

    void generateRankedAvl(LevelDef& level, const std::vector<int>& baseKeys, bool hasInsert)
    {
        std::vector<int> source = baseKeys;
        if (hasInsert) source.push_back(level.key);
        std::vector<int> sorted = source;
        std::sort(sorted.begin(), sorted.end());
        sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
        std::mt19937 rng(level.seed);
        int first = 10 + bounded(rng, 300), spacing = 3 + bounded(rng, 4);
        std::vector<int> replacement;
        for (int i = 0; i < static_cast<int>(sorted.size()); ++i) replacement.push_back(first + i * spacing);
        auto remap = [&](int oldKey) {
            auto it = std::lower_bound(sorted.begin(), sorted.end(), oldKey);
            return it == sorted.end() || *it != oldKey ? oldKey : replacement[it - sorted.begin()];
            };
        level.keys.clear(); for (int key : baseKeys) level.keys.push_back(remap(key));
        if (hasInsert) level.key = remap(level.key);
        if (level.kind == "avl_boss") level.valB = remap(50);
    }

    void generateAct3(LevelDef& level)
    {
        std::vector<int> keys; bool insert = false;
        const std::string& mode = level.generation;
        if (mode == "avl_ll") { keys = { 40,25,60,15,30 }; level.key = 10; insert = true; }
        else if (mode == "avl_rr" || mode == "avl_predict_rr") { keys = { 40,55,20,65,50 }; level.key = 70; insert = true; }
        else if (mode == "avl_lr") { keys = { 50,20,70,10,30 }; level.key = 25; insert = true; }
        else if (mode == "avl_rl") { keys = { 50,80,30,90,70 }; level.key = 75; insert = true; }
        else if (mode == "avl_boss") keys = { 45,25,65,15,35,50,75,30,40 };
        else keys = { 40,20,60,10,30,50,25 };
        generateRankedAvl(level, keys, insert);
    }

    void generateAct4(LevelDef& level)
    {
        std::mt19937 rng(level.seed);
        int count = 8 + bounded(rng, 5);
        std::vector<int> values(count);
        if (level.generation == "heap_reverse" || level.generation == "heap_repair")
        {
            for (int i = 0; i < count; ++i) values[i] = (i + 1) * 10;
        }
        else if (level.generation == "heap_already")
        {
            for (int& v : values) v = 20 + bounded(rng, 900);
            std::sort(values.begin(), values.end(), std::greater<int>());
        }
        else if (level.generation == "heap_duplicates")
            for (int& v : values) v = 10 + bounded(rng, 4) * 10;
        else for (int& v : values) v = 10 + bounded(rng, 2000);
        level.keys.clear(); for (int v : values) level.keys.push_back(v);
    }

    void generateLevel(LevelDef& level)
    {
        if (level.act == 1 && level.generation == "tree_random_shape") generateAct1(level);
        else if (level.act == 2 && (level.generation == "bst_random" || level.generation == "bst_skewed")) generateAct2(level);
        else if (level.act == 3 && level.generation.rfind("avl_", 0) == 0 && level.generation != "avl_case_choice") generateAct3(level);
        else if (level.act == 4 && level.generation.rfind("heap_", 0) == 0) generateAct4(level);
    }
}

void LevelManager::loadAll()
{
    levels.clear();
    stars.clear();
    loadError.clear();
    prefix.clear();

    std::string firstLevelPath = FindData("data/levels/act1.json");
    if (!firstLevelPath.empty())
        prefix = firstLevelPath.substr(0, firstLevelPath.size() - std::string("data/levels/act1.json").size());

    for (int actNumber = 1; actNumber <= 4; actNumber++)
    {
        std::string levelFilePath = prefix + "data/levels/act" + std::to_string(actNumber) + ".json";
        std::string parseError;
        JsonValue* levelFile = JsonLoader::parseFile(levelFilePath, parseError);
        int previousLevelCount = levels.size();

        if (!levelFile)
        {
            loadError += "act" + std::to_string(actNumber) + ".json: " + parseError + "  ";
        }
        else
        {
            const JsonValue* levelList = levelFile->get("levels");
            for (int levelIndex = 0; levelList && levelIndex < levelList->count(); levelIndex++)
            {
                const JsonValue* levelObject = levelList->at(levelIndex);
                LevelDef level;
                level.act = actNumber;
                level.number = levelIndex + 1;
                level.id = levelObject->getString("id", std::to_string(actNumber) + "." + std::to_string(levelIndex + 1));
                level.title = levelObject->getString("title", "Untitled");
                level.brief = levelObject->getString("brief", "");
                level.kind = levelObject->getString("kind", "todo");
                level.generation = levelObject->getString("generation", "");
                level.seed = static_cast<std::uint32_t>(levelObject->getInt("seed", actNumber * 100 + levelIndex + 1));
                level.outro = levelObject->getString("outro", "");
                level.target = levelObject->getInt("target");
                level.key = levelObject->getInt("key");
                level.valA = levelObject->getInt("a", levelObject->getInt("lo"));
                level.valB = levelObject->getInt("b", levelObject->getInt("hi"));
                level.capacity = levelObject->getInt("capacity");
                readIntArray(levelObject->get("pre"), level.pre);
                readIntArray(levelObject->get("in"), level.in);
                readIntArray(levelObject->get("post"), level.post);
                readIntArray(levelObject->get("keys"), level.keys);

                const JsonValue* choiceList = levelObject->get("choices");
                for (int choiceIndex = 0; choiceList && choiceIndex < choiceList->count(); ++choiceIndex)
                {
                    const JsonValue* choiceObject = choiceList->at(choiceIndex);
                    AvlCaseChoice choice;
                    choice.label = choiceObject->getString("label", "Case");
                    choice.generation = choiceObject->getString("generation", "");
                    choice.seed = static_cast<std::uint32_t>(choiceObject->getInt("seed", level.seed));
                    LevelDef generated = level;
                    generated.generation = choice.generation;
                    generated.seed = choice.seed;
                    generated.keys.clear();
                    generated.avlChoices.clear();
                    generated.key = 0;
                    generateLevel(generated);
                    choice.keys = generated.keys;
                    choice.key = generated.key;
                    level.avlChoices.push_back(choice);
                }
                if (level.avlChoices.size() > 0)
                {
                    level.generation = "avl_case_choice";
                    level.keys = level.avlChoices[0].keys;
                    level.key = level.avlChoices[0].key;
                }

                const JsonValue* orderList = levelObject->get("orders");
                for (int orderIndex = 0; orderList && orderIndex < orderList->count(); orderIndex++)
                {
                    std::string orderName = orderList->at(orderIndex)->asString();
                    level.orders.push_back(orderName == "preorder" ? 0 : orderName == "inorder" ? 1
                        : orderName == "postorder" ? 2 : 3);
                }
                generateLevel(level);
                if (level.kind == "heap_repair")
                    ensureHeapRepairViolations(level.keys);

                levels.push_back(level);
            }
            delete levelFile;
        }

        int addedLevelCount = levels.size() - previousLevelCount;
        for (int levelNumber = addedLevelCount + 1; levelNumber <= 5; levelNumber++)
            addPlaceholder(actNumber, levelNumber);
    }

    for (int levelIndex = 0; levelIndex < levels.size(); levelIndex++)
        stars.push_back(0);
    loadProgress();
}

void LevelManager::setStars(int i, int s)
{
    if (i < 0 || i >= stars.size()) return;
    if (s > stars[i]) stars[i] = s;
    saveProgress();
}

bool LevelManager::unlocked(int i) const
{
    if (i <= 0) return true;
    int j = i - 1;
    while (j >= 0 && !levels[j].playable()) j--;
    if (j < 0) return true;
    return stars[j] > 0;
}

void LevelManager::saveProgress() const
{
    std::ofstream out((prefix + "data/save.txt").c_str());
    if (!out.is_open()) return;
    out << "stars";
    for (int i = 0; i < stars.size(); i++) out << " " << stars[i];
    out << endl;
}

void LevelManager::loadProgress()
{
    std::ifstream in((prefix + "data/save.txt").c_str());
    if (!in.is_open()) return;
    std::string word;
    in >> word;
    if (word != "stars") return;
    std::vector<int> loaded;
    int value = 0;
    while (in >> value) loaded.push_back(value);
    for (int i = 0; i < static_cast<int>(loaded.size()); ++i)
    {
        int destination = i;
        if (loaded.size() == 20 && stars.size() == 25 && i >= 15) destination += 5;
        if (destination >= stars.size()) continue;
        int v = loaded[i];
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        stars[destination] = v;
    }
}
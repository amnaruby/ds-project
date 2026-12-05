#include "LevelManager.h"
#include "JsonLoader.h"
#include <fstream>
#include <iostream>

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

                if (level.kind == "heap_repair")
                    ensureHeapRepairViolations(level.keys);

                const JsonValue* orderList = levelObject->get("orders");
                for (int orderIndex = 0; orderList && orderIndex < orderList->count(); orderIndex++)
                {
                    std::string orderName = orderList->at(orderIndex)->asString();
                    level.orders.push_back(orderName == "preorder" ? 0 : orderName == "inorder" ? 1
                        : orderName == "postorder" ? 2 : 3);
                }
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
    for (int i = 0; i < stars.size(); i++)
    {
        int v = 0;
        if (!(in >> v)) break;
        if (v < 0) v = 0;
        if (v > 3) v = 3;
        stars[i] = v;
    }
}
#include "LevelManager.h"
#include "JsonLoader.h"
#include <fstream>

LevelManager::LevelManager() {}

std::string LevelManager::FindData(const std::string& relativePath)
{
    const char* prefixes[5] = { "", "../", "../../", "../../../", "../../../../" };
    for (int i = 0; i < 5; i++)
    {
        std::string p = std::string(prefixes[i]) + relativePath;
        std::ifstream f(p.c_str());
        if (f.is_open()) return p;
    }
    return "";
}

void LevelManager::addPlaceholder(int act, int number)
{
    LevelDef d;
    d.act = act;
    d.number = number;
    d.id = std::to_string(act) + "." + std::to_string(number);
    d.title = "Coming soon";
    d.kind = "todo";
    d.brief = "This level is not built yet.";
    levels.push_back(d);
}

static void readIntArray(const JsonValue* arr, DynArray<int>& out)
{
    if (!arr) return;
    for (int i = 0; i < arr->count(); i++)
        out.push_back(arr->at(i)->asInt());
}

void LevelManager::loadAll()
{
    levels.clear();
    stars.clear();
    loadError.clear();
    prefix.clear();

    // Work out which folder prefix leads to data/
    std::string probe = FindData("data/levels/act1.json");
    if (!probe.empty())
        prefix = probe.substr(0, probe.size() - std::string("data/levels/act1.json").size());

    for (int act = 1; act <= 4; act++)
    {
        std::string path = prefix + "data/levels/act" + std::to_string(act) + ".json";
        std::string err;
        JsonValue* root = JsonLoader::parseFile(path, err);
        int before = levels.size();

        if (!root)
        {
            loadError += "act" + std::to_string(act) + ".json: " + err + "  ";
        }
        else
        {
            const JsonValue* list = root->get("levels");
            for (int i = 0; list && i < list->count(); i++)
            {
                const JsonValue* o = list->at(i);
                LevelDef d;
                d.act = act;
                d.number = i + 1;
                d.id = o->getString("id", std::to_string(act) + "." + std::to_string(i + 1));
                d.title = o->getString("title", "Untitled");
                d.brief = o->getString("brief", "");
                d.kind = o->getString("kind", "todo");
                d.outro = o->getString("outro", "");
                d.target = o->getInt("target");
                d.key = o->getInt("key");
                d.valA = o->getInt("a");
                d.valB = o->getInt("b");
                d.capacity = o->getInt("capacity");
                readIntArray(o->get("pre"), d.pre);
                readIntArray(o->get("in"), d.in);
                readIntArray(o->get("keys"), d.keys);

                const JsonValue* ord = o->get("orders");
                for (int k = 0; ord && k < ord->count(); k++)
                {
                    std::string name = ord->at(k)->asString();
                    d.orders.push_back(name == "preorder" ? 0 : name == "inorder" ? 1 : name == "postorder" ? 2 : 3);
                }
                levels.push_back(d);
            }
            delete root;
        }

        // The campaign map always shows 5 levels per act.
        int added = levels.size() - before;
        for (int n = added + 1; n <= 5; n++)
            addPlaceholder(act, n);
    }

    for (int i = 0; i < levels.size(); i++)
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
    while (j >= 0 && !levels[j].playable()) j--;   // unbuilt levels never block progress
    if (j < 0) return true;
    return stars[j] > 0;
}

void LevelManager::saveProgress() const
{
    std::ofstream out((prefix + "data/save.txt").c_str());
    if (!out.is_open()) return;
    out << "stars";
    for (int i = 0; i < stars.size(); i++) out << " " << stars[i];
    out << "\n";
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

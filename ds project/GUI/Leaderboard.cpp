#include "Leaderboard.h"
#include <fstream>
#include <sstream>

void Leaderboard::load(const std::string& filePath)
{
    path = filePath;
    names.clear();
    scores.clear();
    std::ifstream in(path.c_str());
    if (!in.is_open()) return;

    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream ls(line);
        int score;
        std::string name;
        if (ls >> score)
        {
            std::getline(ls, name);
            if (!name.empty() && name[0] == ' ') name.erase(0, 1);
            scores.push_back(score);
            names.push_back(name);
        }
    }
}

void Leaderboard::save() const
{
    if (path.empty()) return;
    std::ofstream out(path.c_str());
    if (!out.is_open()) return;
    for (int i = 0; i < scores.size(); i++)
        out << scores[i] << " " << names[i] << "\n";
}

void Leaderboard::add(const std::string& name, int score)
{
    names.push_back(name);
    scores.push_back(score);

                                          
    for (int i = scores.size() - 1; i > 0 && scores[i] > scores[i - 1]; i--)
    {
        int s = scores[i]; scores[i] = scores[i - 1]; scores[i - 1] = s;
        std::string n = names[i]; names[i] = names[i - 1]; names[i - 1] = n;
    }
    while (scores.size() > 10)
    {
        scores.pop_back();
        names.pop_back();
    }
    save();
}

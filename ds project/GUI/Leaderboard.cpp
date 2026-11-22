#include "Leaderboard.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

void Leaderboard::load(const std::string& filePath)
{
    path = filePath;
    names.clear();
    scores.clear();
    std::ifstream inputFile(path.c_str());
    if (!inputFile.is_open()) return;

    std::string scoreLine;
    while (std::getline(inputFile, scoreLine))
    {
        std::istringstream lineStream(scoreLine);
        int scoreValue;
        std::string playerName;
        if (lineStream >> scoreValue)
        {
            std::getline(lineStream, playerName);
            if (!playerName.empty() && playerName[0] == ' ') playerName.erase(0, 1);
            scores.push_back(scoreValue);
            names.push_back(playerName);
        }
    }
}

void Leaderboard::save() const
{
    if (path.empty()) return;
    std::ofstream out(path.c_str());
    if (!out.is_open()) return;
    for (int scoreIndex = 0; scoreIndex < scores.size(); scoreIndex++)
    {
        out << scores[scoreIndex] << " " << names[scoreIndex] << endl;
    }
}

void Leaderboard::add(const std::string& name, int score)
{
    names.push_back(name);
    scores.push_back(score);

    for (int scoreIndex = scores.size() - 1;
        scoreIndex > 0 && scores[scoreIndex] > scores[scoreIndex - 1]; scoreIndex--)
    {
        int previousScore = scores[scoreIndex];
        scores[scoreIndex] = scores[scoreIndex - 1];
        scores[scoreIndex - 1] = previousScore;

        std::string previousName = names[scoreIndex];
        names[scoreIndex] = names[scoreIndex - 1];
        names[scoreIndex - 1] = previousName;
    }
    while (scores.size() > 10)
    {
        scores.pop_back();
        names.pop_back();
    }
    save();
}

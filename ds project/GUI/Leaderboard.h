#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <string>
#include "../model/DynArray.h"

                                                                                 
class Leaderboard
{
private:
    DynArray<std::string> names;
    DynArray<int> scores;
    std::string path;

public:
    void load(const std::string& filePath);
    void save() const;
    void add(const std::string& name, int score);                               
    int count() const { return names.size(); }
    const std::string& nameAt(int i) const { return names[i]; }
    int scoreAt(int i) const { return scores[i]; }
};

#endif

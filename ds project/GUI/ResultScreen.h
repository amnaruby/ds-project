#ifndef RESULTSCREEN_H
#define RESULTSCREEN_H

#include <string>

struct LevelResult
{
    bool success;
    int levelIndex;
    std::string levelId;
    std::string title;
    std::string outro;
    int stars;
    int steps;
    int optimal;
    int penalties;
    int score;
    bool hasNext;

    LevelResult() : success(false), levelIndex(0), stars(0), steps(0), optimal(0),
        penalties(0), score(0), hasNext(false) {}
};

class ResultScreen
{
public:
    static constexpr int RETRY = 0;
    static constexpr int NEXT = 1;
    static constexpr int MAP = 2;

                                      
    int frame(const LevelResult& r);
};

#endif

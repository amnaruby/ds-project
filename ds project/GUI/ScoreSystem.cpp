#include "ScoreSystem.h"

ScoreSystem::ScoreSystem()
{
    start(1);
}

int ScoreSystem::CapacityFor(int optimalSteps)
{
    // ceil(1.5 * optimal) + 2, using integers only: ceil(3*opt/2) = (3*opt + 1) / 2
    return (3 * optimalSteps + 1) / 2 + 2;
}

void ScoreSystem::start(int optimalSteps, int capacityOverride)
{
    optimal = optimalSteps;
    capacity = capacityOverride > 0 ? capacityOverride : CapacityFor(optimalSteps);
    steps = 0;
    penaltyAlarm = 0;
    penaltyCount = 0;
    penaltyPoints = 0;
    bonus = 0;
    hintUsed = false;
}

void ScoreSystem::addSteps(int n)
{
    steps += n;
}

void ScoreSystem::addPenalty(int alarmCost, int points)
{
    penaltyAlarm += alarmCost;
    penaltyPoints += points;
    penaltyCount++;
}

int ScoreSystem::stars(bool completed) const
{
    if (!completed || failed()) return 0;
    int s = 1;
    if (steps * 4 <= optimal * 5 && penaltyCount <= 1) s = 2;       // steps <= 1.25 * optimal
    if (steps <= optimal && penaltyCount == 0) s = 3;
    if (hintUsed && s > 2) s = 2;                                   // a hint caps the stars at 2
    return s;
}

int ScoreSystem::score() const
{
    int v = 1000 - 10 * alarm() - penaltyPoints + bonus;
    return v < 0 ? 0 : v;
}

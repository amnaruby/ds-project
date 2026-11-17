#ifndef SCORESYSTEM_H
#define SCORESYSTEM_H

// Alarm meter, penalties, stars and score (assignment section 2.2 and 2.4).
class ScoreSystem
{
private:
    int optimal;        // optimal steps (computed by the model)
    int capacity;       // alarm capacity
    int steps;          // alarm caused by normal steps
    int penaltyAlarm;   // alarm caused by penalties
    int penaltyCount;   // number of penalties received
    int penaltyPoints;  // points lost (e.g. wrong rotation -50)
    int bonus;
    bool hintUsed;

public:
    ScoreSystem();

    // capacityOverride <= 0 means "use the formula ceil(1.5 * optimal) + 2".
    void start(int optimalSteps, int capacityOverride = 0);

    static int CapacityFor(int optimalSteps);

    void addSteps(int n);
    void addPenalty(int alarm, int points = 0);
    void addBonus(int points) { bonus += points; }
    void useHint() { hintUsed = true; }

    int  alarm() const { return steps + penaltyAlarm; }
    int  getCapacity() const { return capacity; }
    int  getOptimal() const { return optimal; }
    int  getSteps() const { return steps; }
    int  getPenaltyCount() const { return penaltyCount; }
    bool usedHint() const { return hintUsed; }
    bool failed() const { return alarm() >= capacity; }

    int stars(bool completed) const;   // 0..3
    int score() const;                 // 1000 - 10*alarm - penalties + bonus, floored at 0
};

#endif

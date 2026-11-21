#ifndef SCORESYSTEM_H
#define SCORESYSTEM_H

                                                                            
class ScoreSystem
{
private:
    int optimal;                                                
    int capacity;                        
    int steps;                                         
    int penaltyAlarm;                               
    int penaltyCount;                                  
    int penaltyPoints;                                          
    int bonus;
    bool hintUsed;

public:
    ScoreSystem();

                                                                             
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

    int stars(bool completed) const;          
    int score() const;                                                                     
};

#endif

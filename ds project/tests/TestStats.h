#ifndef TESTSTATS_H
#define TESTSTATS_H

#include <iostream>

// Pass/fail counters. A struct (passed by reference) instead of global variables,
// because globals are not allowed in this project.
struct TestStats
{
    int passed;
    int failed;

    TestStats() : passed(0), failed(0) {}

    void check(bool condition, const char* name)
    {
        if (condition)
            passed++;
        else
        {
            failed++;
            std::cout << "  FAILED: " << name << std::endl;
        }
    }

    void report() const
    {
        std::cout << std::endl << "Passed: " << passed << "  Failed: " << failed << std::endl;
    }

};

void runDynArrayTests(TestStats& t);
void runEventLogTests(TestStats& t);

#endif

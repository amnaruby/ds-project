#ifndef TESTSTATS_H
#define TESTSTATS_H

#include <iostream>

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

    void report(const char* suiteName = "TEST RESULTS") const
    {
        std::cout << suiteName
            << " | Passed: " << passed
            << " | Failed: " << failed
            << " | Total: " << (passed + failed)
            << std::endl;
    }
};

void runDynArrayTests(TestStats& t);
void runEventLogTests(TestStats& t);

#endif

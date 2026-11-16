#include"TestStats.h"	

int main()
{
	TestStats t; runDynArrayTests(t); runEventLogTests(t);
	t.report();
}

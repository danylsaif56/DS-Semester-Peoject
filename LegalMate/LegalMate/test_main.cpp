// The ONLY file in the test setup that contains main().
// Exclude this file from the build (Properties -> General -> Excluded From
// Build = Yes) when the real main.cpp is added to the project.
//
// g++ build (all .cpp files of the project except main.cpp and Menu.cpp).
#include <iostream>

int runPart1Tests();   // defined in test_part1.cpp
int runPart2Tests();   // defined in test_part2.cpp
int runPart3Tests();   // defined in test_part3.cpp (needs Daniyal's modules)
int runPart4Tests();   // defined in test_part4.cpp (Daniyal's own modules)

int main()
{
    int failures = 0;
    failures += runPart1Tests();
    failures += runPart2Tests();
    failures += runPart3Tests();
    failures += runPart4Tests();

    std::cout << "\n=============================" << std::endl;
    if (failures == 0)
    {
        std::cout << "ALL TESTS PASSED" << std::endl;
    }
    else
    {
        std::cout << "TOTAL FAILURES: " << failures << std::endl;
    }
    return failures == 0 ? 0 : 1;
}

#include <juce_core/juce_core.h>

#include <iostream>

namespace
{
class PlaceholderTests : public juce::UnitTest
{
public:
    PlaceholderTests() : juce::UnitTest ("Placeholder", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("Trivial constant");
        expectEquals (2 + 2, 4);
    }
};

PlaceholderTests placeholderTests;
}

int main()
{
    juce::UnitTestRunner runner;
    runner.runAllTests();

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        auto* result = runner.getResult (i);
        failures += result->failures;

        std::cout << result->unitTestName << " / " << result->subcategoryName
                  << ": " << result->passes << " passed, " << result->failures
                  << " failed\n";
        for (auto& message : result->messages)
            std::cout << "  " << message << "\n";
    }

    std::cout << (failures == 0 ? "All tests passed" : "TESTS FAILED") << "\n";
    return failures == 0 ? 0 : 1;
}

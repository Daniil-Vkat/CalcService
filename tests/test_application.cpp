#include "ApplicationRunner.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace calculator::test {
namespace {

// Проверки наблюдаемого поведения: stdout, журнал и код возврата.
class CalculatorTest : public ::testing::Test {
  protected:
    void expectResult(const std::string& json, const std::string& expectedOutput) {
        runner_.run({json});

        EXPECT_EQ(runner_.output(), expectedOutput);
        EXPECT_EQ(runner_.exitCode(), 0);

        // Успешный расчёт обязан оставить info-запись с операндами, операцией
        // и результатом; в поток вывода результат попадает ровно один раз.
        std::string expectedRecord = expectedOutput;
        if (!expectedRecord.empty() && expectedRecord.back() == '\n') {
            expectedRecord.pop_back();
        }

        const std::string& log = runner_.log();
        EXPECT_NE(log.find("[info]"), std::string::npos) << "log is: " << log;
        EXPECT_NE(log.find(expectedRecord), std::string::npos) << "log is: " << log;
    }

    void expectError(const std::vector<std::string>& arguments,
                     const std::string& expectedMessage) {
        runner_.run(arguments);

        EXPECT_TRUE(runner_.output().empty());
        EXPECT_NE(runner_.log().find(expectedMessage), std::string::npos)
            << "log is: " << runner_.log();

        // На пути ошибки результата нет, поэтому нет и info-записи о расчёте
        EXPECT_EQ(runner_.log().find("[info]"), std::string::npos) << "log is: " << runner_.log();

        EXPECT_EQ(runner_.exitCode(), 1);
    }

    // Ожидаемый текст ошибки для значения, не являющегося целым в диапазоне int
    static std::string invalidNumberMessage(const std::string& field) {
        return "Error! Invalid number: \"" + field + "\" must be an integer in the range [" +
               std::to_string(std::numeric_limits<int>::min()) + ", " +
               std::to_string(std::numeric_limits<int>::max()) + "].";
    }

    ApplicationRunner runner_;
};

TEST_F(CalculatorTest, AddsTwoNumbers) {
    expectResult(R"({"firstValue": 10, "operation": "+", "secondValue": 5})", "10 + 5 = 15\n");
}

TEST_F(CalculatorTest, SubtractsTwoNumbers) {
    expectResult(R"({"firstValue": 5, "operation": "-", "secondValue": 8})", "5 - 8 = -3\n");
}

TEST_F(CalculatorTest, MultipliesTwoNumbers) {
    expectResult(R"({"firstValue": -6, "operation": "*", "secondValue": 7})", "-6 * 7 = -42\n");
}

TEST_F(CalculatorTest, DividesIntegerNumbers) {
    expectResult(R"({"firstValue": 7, "operation": "/", "secondValue": 2})", "7 / 2 = 3\n");
}

TEST_F(CalculatorTest, RaisesToPower) {
    expectResult(R"({"firstValue": 2, "operation": "^", "secondValue": 10})", "2 ^ 10 = 1024\n");
}

TEST_F(CalculatorTest, AnyNumberToZeroPowerIsOne) {
    expectResult(R"({"firstValue": 0, "operation": "^", "secondValue": 0})", "0 ^ 0 = 1\n");
}

TEST_F(CalculatorTest, CalculatesFactorial) {
    expectResult(R"({"firstValue": 5, "operation": "!"})", "5! = 120\n");
}

TEST_F(CalculatorTest, FactorialOfZeroIsOne) {
    expectResult(R"({"firstValue": 0, "operation": "!"})", "0! = 1\n");
}

TEST_F(CalculatorTest, CalculatesLargestSupportedFactorial) {
    expectResult(R"({"firstValue": 12, "operation": "!"})", "12! = 479001600\n");
}

TEST_F(CalculatorTest, IgnoresSecondValueForFactorial) {
    expectResult(R"({"firstValue": 5, "operation": "!", "secondValue": 3})", "5! = 120\n");
}

TEST_F(CalculatorTest, IgnoresUnknownJsonFields) {
    expectResult(R"({"firstValue": 1, "operation": "+", "secondValue": 2, "comment": "test"})",
                 "1 + 2 = 3\n");
}

TEST_F(CalculatorTest, AcceptsJsonWithFormatting) {
    expectResult("{\n  \"firstValue\": 2,\n  \"operation\": \"*\",\n  \"secondValue\": 3\n}",
                 "2 * 3 = 6\n");
}

TEST_F(CalculatorTest, AcceptsMaxIntValue) {
    expectResult(R"({"firstValue": 2147483647, "operation": "+", "secondValue": 0})",
                 "2147483647 + 0 = 2147483647\n");
}

TEST_F(CalculatorTest, AcceptsMinIntValue) {
    expectResult(R"({"firstValue": -2147483648, "operation": "+", "secondValue": 0})",
                 "-2147483648 + 0 = -2147483648\n");
}

TEST_F(CalculatorTest, PrintsHelpForLongFlag) {
    runner_.run({"--help"});

    EXPECT_NE(runner_.output().find("Usage:"), std::string::npos);
    EXPECT_NE(runner_.output().find("Operations: + - * / ^ !"), std::string::npos);
    EXPECT_EQ(runner_.exitCode(), 0);
}

TEST_F(CalculatorTest, PrintsHelpForShortFlag) {
    runner_.run({"-h"});

    EXPECT_NE(runner_.output().find("Usage:"), std::string::npos);
    EXPECT_EQ(runner_.exitCode(), 0);
}

TEST_F(CalculatorTest, ReportsDivisionByZero) {
    expectError({R"({"firstValue": 1, "operation": "/", "secondValue": 0})"},
                "Error! Division by zero!");
}

TEST_F(CalculatorTest, ReportsOverflowForSmallestValueDividedByMinusOne) {
    const auto smallest = std::to_string(std::numeric_limits<int>::min());

    expectError({R"({"firstValue": )" + smallest + R"(, "operation": "/", "secondValue": -1})"},
                "Error! Overflow!");
}

TEST_F(CalculatorTest, ReportsOverflowForAddition) {
    expectError({R"({"firstValue": 2147483647, "operation": "+", "secondValue": 1})"},
                "Error! Overflow!");
}

TEST_F(CalculatorTest, ReportsOverflowForSubtraction) {
    expectError({R"({"firstValue": -2147483648, "operation": "-", "secondValue": 1})"},
                "Error! Overflow!");
}

TEST_F(CalculatorTest, ReportsOverflowForMultiplication) {
    expectError({R"({"firstValue": 2147483647, "operation": "*", "secondValue": 2})"},
                "Error! Overflow!");
}

TEST_F(CalculatorTest, ReportsOverflowForTooLargeFactorial) {
    // 13! = 6227020800 не помещается в int
    expectError({R"({"firstValue": 13, "operation": "!"})"}, "Error! Overflow!");
}

TEST_F(CalculatorTest, ReportsNegativeExponent) {
    expectError({R"({"firstValue": 2, "operation": "^", "secondValue": -1})"},
                "Error! Negative exponent is not supported!");
}

TEST_F(CalculatorTest, ReportsNegativeFactorial) {
    expectError({R"({"firstValue": -5, "operation": "!"})"},
                "Error! Factorial of a negative number is undefined!");
}

TEST_F(CalculatorTest, ReportsUnknownOperationSymbol) {
    expectError({R"({"firstValue": 2, "operation": "%", "secondValue": 3})"},
                "Error! Unknown operation!");
}

TEST_F(CalculatorTest, ReportsMultiCharacterOperation) {
    expectError({R"({"firstValue": 2, "operation": "plus", "secondValue": 3})"},
                "Error! Unknown operation!");
}

TEST_F(CalculatorTest, ReportsNonStringOperation) {
    expectError({R"({"firstValue": 2, "operation": 43, "secondValue": 3})"},
                "Error! Unknown operation!");
}

TEST_F(CalculatorTest, ReportsMalformedJson) {
    expectError({"{firstValue: 1"}, "Error! Invalid JSON!");
}

TEST_F(CalculatorTest, ReportsJsonThatIsNotAnObject) {
    expectError({"[1, 2, 3]"}, "Error! Invalid JSON: an object is expected!");
}

TEST_F(CalculatorTest, ReportsMissingFirstValue) {
    expectError({R"({"operation": "+", "secondValue": 1})"},
                R"(Error! Missing required field: "firstValue".)");
}

TEST_F(CalculatorTest, ReportsMissingOperation) {
    expectError({R"({"firstValue": 1, "secondValue": 2})"},
                R"(Error! Missing required field: "operation".)");
}

TEST_F(CalculatorTest, ReportsMissingSecondValue) {
    expectError({R"({"firstValue": 1, "operation": "+"})"},
                R"(Error! Missing required field: "secondValue".)");
}

TEST_F(CalculatorTest, ReportsNumberPassedAsString) {
    expectError({R"({"firstValue": "10", "operation": "+", "secondValue": 5})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsFractionalNumber) {
    expectError({R"({"firstValue": 1.5, "operation": "+", "secondValue": 5})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsBooleanNumber) {
    expectError({R"({"firstValue": true, "operation": "+", "secondValue": 5})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsNullNumber) {
    expectError({R"({"firstValue": null, "operation": "+", "secondValue": 5})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsNumberAboveIntRange) {
    // 2147483648 = INT_MAX + 1: раньше принималось как long long и считалось как 2^31
    expectError({R"({"firstValue": 2147483648, "operation": "+", "secondValue": 0})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsNumberBelowIntRange) {
    expectError({R"({"firstValue": -2147483649, "operation": "+", "secondValue": 0})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsOutOfRangeSecondValue) {
    expectError({R"({"firstValue": 1, "operation": "+", "secondValue": 2147483648})"},
                invalidNumberMessage("secondValue"));
}

TEST_F(CalculatorTest, ReportsNumberOutOfSupportedRange) {
    expectError({R"({"firstValue": 9223372036854775808, "operation": "+", "secondValue": 1})"},
                invalidNumberMessage("firstValue"));
}

TEST_F(CalculatorTest, ReportsBadArgumentCountWithoutArguments) {
    expectError({}, "Error! Bad argument count.");
}

TEST_F(CalculatorTest, ReportsBadArgumentCountForExtraArguments) {
    expectError({R"({"firstValue": 1, "operation": "+", "secondValue": 2})", "extra"},
                "Error! Bad argument count.");
}

TEST_F(CalculatorTest, ReportsUnknownOperationForUnknownFlag) {
    expectError({"-x"}, "Error! Unknown operation!");
}

} // namespace
} // namespace calculator::test

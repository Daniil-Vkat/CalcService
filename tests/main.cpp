#include "Logger.h"

#include <gtest/gtest.h>

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);

    // Логи не должны засорять вывод тестов
    calculator::Logger::instance().setLevel(calculator::Logger::Level::Off);

    return RUN_ALL_TESTS();
}

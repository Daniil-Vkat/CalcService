#pragma once

#include <string>
#include <vector>

namespace calculator::test {

// Запускает приложение так же, как это делает командная строка,
// и сохраняет наблюдаемый результат: stdout, журнал и код возврата.
class ApplicationRunner {
  public:
    void run(const std::vector<std::string>& arguments);

    const std::string& output() const noexcept;
    const std::string& log() const noexcept;
    int exitCode() const noexcept;

  private:
    std::string output_;
    std::string log_;
    int exitCode_{0};
};

} // namespace calculator::test

#include "test.h"

#include <iostream>

int main() {
    const auto& tests = ps3::test::cases();
    if (tests.empty()) {
        std::cerr << "未注册任何库测试\n";
        return 1;
    }
    std::size_t failed = 0;
    for (const auto& test : tests) {
        try {
            test.run();
        } catch (const std::exception& e) {
            std::cerr << "[失败] " << test.name << "  " << e.what() << '\n';
            ++failed;
        } catch (...) {
            std::cerr << "[失败] " << test.name << "  未知异常\n";
            ++failed;
        }
    }
    std::cout << "库测试通过 " << tests.size() - failed << '/' << tests.size() << '\n';
    return failed == 0 ? 0 : 1;
}

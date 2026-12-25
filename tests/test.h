#ifndef PS3_TEST_H
#define PS3_TEST_H

#include <stdexcept>
#include <string>
#include <vector>

namespace ps3::test {

struct Case {
    const char* name;
    void (*run)();
};

inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

struct Register {
    Register(const char* name, void (*run)()) {
        cases().push_back({name, run});
    }
};

[[noreturn]] inline void fail(const char* file, int line, const char* message) {
    throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + " " + message);
}

}  // namespace ps3::test

// 每个测试在启动时自动登记。检查在定义 NDEBUG 后仍然生效。
#define TEST(name) \
    static void name(); \
    static const ::ps3::test::Register register_##name(#name, name); \
    static void name()

#define CHECK(expr) \
    do { \
        if (!(expr)) ::ps3::test::fail(__FILE__, __LINE__, #expr); \
    } while (false)

#define CHECK_THROWS(expr, exception_type) \
    do { \
        try { \
            (void)(expr); \
        } catch (const exception_type&) { \
            break; \
        } \
        ::ps3::test::fail(__FILE__, __LINE__, #expr " 未抛出 " #exception_type); \
    } while (false)

#endif  // PS3_TEST_H

#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
struct Test { const char* name; void (*fn)(); };
inline std::vector<Test>& tests() { static std::vector<Test> t; return t; }
inline int failures = 0;
struct Add { Add(const char* n, void (*f)()) { tests().push_back({n, f}); } };
#define TEST(n) static void n(); static Add add_##n(#n, n); static void n()
#define CHECK(c) do { if (!(c)) { ++failures; std::printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECK_EQ(a, b) do { auto a_ = (a); auto b_ = (b); if (!(a_ == b_)) { ++failures; \
    std::printf("  FAIL %s:%d %s == %s (%s, %s)\n", __FILE__, __LINE__, #a, #b, show(a_).c_str(), show(b_).c_str()); } } while (0)
inline std::string show(const std::string& s) { return '"' + s + '"'; }
inline std::string show(const char* s) { return s; }
template <class T> std::string show(T v) { if constexpr (std::is_enum_v<T>) return std::to_string(int(v)); else return std::to_string(v); }
inline int runTests(int argc, char** argv) {
    int ran = 0;
    for (auto& t : tests()) {
        bool wanted = argc < 2;
        for (int i = 1; i < argc; ++i) wanted = wanted || std::string(t.name).find(argv[i]) != std::string::npos;
        if (!wanted) continue;
        int before = failures;
        t.fn();
        ++ran;
        std::printf("%s %s\n", failures == before ? "ok  " : "FAIL", t.name);
        std::fflush(stdout);
    }
    std::printf("%d tests, %d failed checks\n", ran, failures);
    return failures || !ran ? 1 : 0;
}

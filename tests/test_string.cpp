#include "MyString.hpp"
#include <cassert>
#include <string>
#include <random>
#include <utility>

static void check(const MyString& actual, const std::string& expected) {
    assert(actual.size() == expected.size());
    assert(std::memcmp(actual.c_str(), expected.data(), expected.size()) == 0);
    assert(actual.c_str()[actual.size()] == 0);
    assert(actual.capacity() >= actual.size());
    if (actual.size() <= 15) assert(actual.capacity() == 15);
    auto it = actual.cbegin();
    for (char c : expected) { assert(*it++ == c); }
    assert(it == actual.cend());
}

int main() {
    std::mt19937 rng(2493);
    MyString value;
    std::string expected;
    for (int step = 0; step < 100000; ++step) {
        switch (rng() % 8) {
        case 0: {
            std::string suffix(rng() % 40, static_cast<char>('a' + rng() % 26));
            value.append(suffix.c_str()); expected += suffix;
            break;
        }
        case 1: {
            size_t n = rng() % 300;
            value.resize(n); expected.resize(n);
            break;
        }
        case 2: {
            MyString copy(value);
            check(copy, expected);
            if (copy.size()) { copy[0] = 'X'; check(value, expected); }
            copy = value;
            MyString moved(std::move(copy));
            check(moved, expected); check(copy, "");
            value = std::move(moved);
            check(moved, "");
            value = value;
            value = std::move(value);
            break;
        }
        case 3: {
            size_t pos = rng() % (value.size() + 1);
            std::string suffix(expected.c_str() + pos);
            value.append(value.c_str() + pos); expected += suffix;
            break;
        }
        case 4: value.reserve(rng() % 1000); break;
        case 5: {
            MyString doubled = value + value;
            check(doubled, expected + expected);
            break;
        }
        case 6:
            if (!expected.empty()) {
                size_t pos = rng() % expected.size();
                value[pos] = expected[pos] = static_cast<char>(rng() % 128);
                assert(value.at(pos) == expected[pos]);
            }
            break;
        case 7: {
            bool caught = false;
            try { value[value.size()]; } catch (const std::out_of_range&) { caught = true; }
            assert(caught);
            caught = false;
            try { value.at(value.size()); } catch (const std::out_of_range&) { caught = true; }
            assert(caught);
            auto it = value.begin(); auto cit = value.cbegin();
            assert(it == cit && cit == it && !(it != cit) && !(cit != it));
            if (value.size()) {
                assert(*it++ == *cit++);
                assert(*--it == *--cit);
                it = value.end(); cit = value.cend();
                assert(*--it == *--cit);
                if (value.size() > 1) assert(*it-- == *cit--);
            }
            break;
        }
        }
        check(value, expected);
    }
    MyString growing;
    for (int i = 0; i < 1000000; ++i) growing.append("x");
    check(growing, std::string(1000000, 'x'));
    growing.resize(15);
    check(growing, std::string(15, 'x'));
}

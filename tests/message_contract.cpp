// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n/message.h"

#include <atomic>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

using namespace HackerElite;

void require(bool condition, const char *reason) {
    if (!condition)
        throw std::runtime_error(reason);
}

template<class F> void fails(F operation, std::string_view expected) {
    try {
        operation();
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos,
                "Failure did not report the expected contract");
        return;
    }
    throw std::runtime_error("Expected failure was accepted");
}

void run(const std::filesystem::path &file) {
    std::optional<Message> retained;
    {
        const IcuData data(file);
        const auto copy = data;
        const Message greeting(copy, "fr", "{user} : {count, plural, one {# tâche} other {# tâches}}",
                               {{"user", ArgumentType::String}, {"count", ArgumentType::Integer}});
        const MessageArguments input{{"user", std::string("Zoë")}, {"count", std::int64_t{2}}};
        require(greeting.format(input) == "Zoë : 2 tâches", "Named UTF-8 plural formatting failed");
        retained = greeting;
        fails([&] { IcuData duplicate(file); }, "already active");
        fails([&] { greeting.format({}); }, "Names/types");
        fails([&] { greeting.format({{"user", std::string("x")}, {"other", std::int64_t{1}}}); }, "Missing");
        fails([&] { greeting.format({{"user", std::string("x")}, {"count", 1.0}}); }, "wrong type");
        fails([&] { greeting.format({{"user", std::string("x")}, {"count", std::int64_t{1}},
                                     {"extra", std::string("x")}}); }, "Names/types");

        const Message number(data, "en", "{n,number,integer}", {{"n", ArgumentType::Integer}});
        require(number.format({{"n", std::int64_t{9007199254740991LL}}}) == "9,007,199,254,740,991",
                "Largest supported integer lost precision");
        fails([&] { number.format({{"n", std::int64_t{9007199254740992LL}}}); }, "exact plural-number range");
        const Message real(data, "en", "{n,number}", {{"n", ArgumentType::Number}});
        fails([&] { real.format({{"n", std::numeric_limits<double>::quiet_NaN()}}); }, "finite");
        fails([&] { real.format({{"n", std::numeric_limits<double>::infinity()}}); }, "finite");
        fails([&] { real.format({{"n", 9007199254740992.0}}); }, "finite");

        const MessageSignature stringType{{"user", ArgumentType::String}};
        fails([&] { Message invalid(data, "en", "{user,plural,one {one} other {many}}", stringType); }, "incompatible");
        fails([&] { Message invalid(data, "en", "{user,number}", stringType); }, "incompatible");
        fails([&] { Message invalid(data, "en", "Hello", stringType); }, "Every declared");
        fails([&] { Message invalid(data, "en", "{user}", {}); }, "Undeclared");
        fails([&] { Message invalid(data, "en", "{0}", stringType); }, "Positional");
        fails([&] { Message invalid(data, "en", "{user}", {{"User", ArgumentType::String}}); }, "Invalid argument name");
        fails([&] { Message invalid(data, "en", "{n,date}", {{"n", ArgumentType::Number}}); }, "Unsupported format");
        fails([&] { Message invalid(data, "en", "{n,choice,0#zero|1#one}", {{"n", ArgumentType::Number}}); }, "Unsupported format");
        fails([&] { Message invalid(data, "en", "{n,number,currency}", {{"n", ArgumentType::Number}}); }, "Unsupported format");
        fails([&] { Message invalid(data, "en", "{n,plural,=9007199254740992 {large} other {other}}",
                                   {{"n", ArgumentType::Number}}); }, "Numeric selector/offset");
        fails([&] { Message invalid(data, "en", "{user", stringType); }, "Message pattern");
        fails([&] { Message invalid(data, "en", "{user,select,other {{missing}}}", stringType); }, "Undeclared");
        fails([&] { Message invalid(data, "en", "{user,select,yes {yes}}", stringType); }, "Message pattern");
        fails([&] { Message invalid(data, "zz", "Hello", {}); }, "Language is absent");
        fails([&] { Message invalid(data, "en_US", "Hello", {}); }, "lowercase");
        fails([&] { Message invalid(data, "en", std::string("x\0y", 3), {}); }, "without NUL");
        fails([&] { Message invalid(data, "en", std::string("\xc0\xaf", 2), {}); }, "INVALID_CHAR");
        const Message string(data, "en", "{user}", stringType);
        fails([&] { string.format({{"user", std::string("\xed\xa0\x80", 3)}}); }, "INVALID_CHAR");
        fails([&] { string.format({{"user", std::string("x\0y", 3)}}); }, "without NUL");
        fails([&] { string.format({{"user", std::string(65537, 'x')}}); }, "65536");
        std::string repeated;
        for (int i = 0; i < 17; ++i) repeated += "{user}";
        const Message large(data, "en", repeated, stringType);
        fails([&] { large.format({{"user", std::string(65536, 'x')}}); }, "Output exceeds");

        std::string nested = "x";
        for (int i = 0; i < 17; ++i) nested = "{user,select,other {" + nested + "}}";
        fails([&] { Message invalid(data, "en", nested, stringType); }, "Nesting exceeds");
        std::atomic<bool> correct{true};
        std::vector<std::thread> readers;
        for (int i = 0; i < 4; ++i) {
            readers.emplace_back([&, shared = greeting] {
                try {
                    for (int j = 0; j < 50; ++j)
                        if (shared.format(input) != "Zoë : 2 tâches") correct = false;
                } catch (...) { correct = false; }
            });
        }
        for (auto &reader : readers) reader.join();
        require(correct, "Concurrent copies did not preserve formatter ownership");
    }
    require(retained->format({{"user", std::string("保留")}, {"count", std::int64_t{0}}}) == "保留 : 0 tâche",
            "Message lost ICU data after its original owners were destroyed");
    fails([&] { IcuData duplicate(file); }, "already active");
    retained.reset();
    const IcuData restarted(file);
    const Message fresh(restarted, "en", "Restarted", {});
    require(fresh.format({}) == "Restarted", "ICU cleanup/reinitialization failed");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) return 2;
        run(std::filesystem::path(argv[1]));
        std::cout << "Message contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Message contract: " << error.what() << '\n';
        return 1;
    }
}

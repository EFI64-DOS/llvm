// SPDX-License-Identifier: MIT
#include <cstdio>
#include <string>
#include <vector>
extern "C" int answer();
static const std::string banner("EFI64-DOS Clang and libc++");
int main() {
    std::vector<int> values{answer()};
    std::printf("%s returned %d\n", banner.c_str(), values.at(0));
    return values[0] != 42;
}

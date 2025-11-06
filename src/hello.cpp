#include <iostream>
#include "hello.h"

void say_hello() {
    std::cout << "Hello from another file!\n";
    #ifdef NDEBUG
    std::cout << "Release mode\n";
    #else
    std::cout << "Debug mode\n";
    #endif
}
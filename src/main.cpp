#include <iostream>
#include <iomanip>
#include "perft.h"

int main(){
    std::cout << "--- Compiler Check ---" << std::endl;

    #if defined(__clang__)
        std::cout << "Compiler: Clang" << std::endl;
        std::cout << "Version: " << __clang_major__ << "." << __clang_minor__ << std::endl;
    #elif defined(__GNUC__) || defined(__GNUG__)
        std::cout << "Compiler: GCC" << std::endl;
        std::cout << "Version: " << __GNUC__ << "." << __GNUC_MINOR__ << std::endl;
    #elif defined(_MSC_VER)
        std::cout << "Compiler: MSVC" << std::endl;
        std::cout << "Version: " << _MSC_VER << std::endl;
    #else
        std::cout << "Compiler: Unknown" << std::endl;
        return 1;
    #endif

    std::cout << "----------------------" << std::endl;
    
    std::cout << "C++ Standard Version: ";
    #if __cplusplus == 201703L
        std::cout << "C++17" << std::endl;
    #elif __cplusplus == 202002L
        std::cout << "C++20" << std::endl;
    #elif __cplusplus == 202302L
        std::cout << "C++23" << std::endl;
    #else
        std::cout << "Unknown or older than C++17" << std::endl;
    #endif

    std::cout << "----------------------" << std::endl;

    std::cout << "Running perft test for start position depth 6..." << std::endl;
    Perft perft_test;
    perft_test.reset_board();
    perft_test.set_board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    auto [nodes, time_s] = perft_test.perft_with_time(6);
    std::cout << "Evaluated " << static_cast<double>(nodes) / 1000000 << "M nodes in "
          << std::fixed << std::setprecision(4) << time_s << "s" << std::endl;

    return 0;
}
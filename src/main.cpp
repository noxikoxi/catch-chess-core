#include<iostream>
#include "hello.h"

int main(){
    std::cout << "--- Compiler Check ---" << std::endl;
    int unused_variable = 0;

    #if defined(_MSC_VER)
        // This is Microsoft Visual C++
        std::cout << "Compiler: MSVC (cl.exe)" << std::endl;
        std::cout << "Version: " << _MSC_VER << std::endl;
    
    #elif defined(__clang__)
        // This is Clang
        std::cout << "Compiler: Clang" << std::endl;
        std::cout << "Version: " << __clang_major__ << "." << __clang_minor__ << "." << __clang_patchlevel__ << std::endl;

    #elif defined(__GNUC__)
        // This is GCC (Clang also defines this, so check Clang first)
        std::cout << "Compiler: GCC" << std::endl;
        std::cout << "Version: " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__ << std::endl;
    
    #else
        std::cout << "Compiler: Unknown" << std::endl;
    #endif

    std::cout << "----------------------" << std::endl;

    say_hello();
}
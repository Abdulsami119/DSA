#include <iostream>
#include "FileHandler.h"

int main() {
    std::string message;
    System* sys = loadSystem("data", message);
    std::cout << (sys != nullptr ? "OK: " : "FAILED: ") << message << std::endl;
    delete sys;
    return 0;
}
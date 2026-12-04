#include <iostream>
#include "logbroker/version.hpp"

int main() {
    std::cout << "logbroker v" << logbroker::version() << "\n";
    return 0;
}

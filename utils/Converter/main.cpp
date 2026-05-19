#include "Converter.hpp"

#include <iostream>

int main(int argc, char** argv)
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(NULL);

    if (argc != 2) {
        std::cout << "Usage: " << argv[0] << " <int>\n";
        return 1;
    }

    int value = 0;
    if (!Converter::isAllNum(argv[1]) || !Converter::to<int>(argv[1], value, Converter::ubyteRange)) {
        std::cout << "Error\n";
        return 1;
    }
    std::cout << value << '\n';
    return 0;
}

#include "ADirective.hpp"

int main() {
    ADirective* node = new ADirective("TestDirective", 2, 1, false);
    node->addChild(new ADirective("ChildDirective", 1, 0, false));

    delete node;
    return 0;
}

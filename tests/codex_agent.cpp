#include "codex.hpp"
int main(int argc, char **argv) {
    return argc == 2 ? live::codex(argv[1]) : 1;
}

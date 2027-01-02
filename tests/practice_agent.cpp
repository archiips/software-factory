#include "crew.hpp"
#include "practice.hpp"
int main(int argc, char **argv) {
    if (argc == 4 && QString(argv[1]) == "--take")
        return live::fetch(QString::fromLocal8Bit(argv[2]), QString::fromLocal8Bit(argv[3]));
    return live::practice(argc > 1 ? argv[1] : "0");
}

#include "claude.hpp"
#include "codex.hpp"
int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    return live::serve(QString(argv[1]) == "claude" ? live::claude() : live::codex(), argv[2]);
}

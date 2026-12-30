#include "claude.hpp"
#include "codex.hpp"
#include "relay.hpp"
int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    const QString name(argv[1]);
    return live::serve(name == "claude"  ? live::claude()
                       : name == "relay" ? live::relay()
                                         : live::codex(),
                       argv[2]);
}

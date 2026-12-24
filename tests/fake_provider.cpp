#include <iostream>
#include <string>
#include <thread>
int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    std::cerr << "untrusted diagnostic\n";
    if (mode == "bad")
        std::cout << "broken\n";
    if (mode == "huge")
        std::cout << std::string(1100000, 'x') << '\n';
    if (mode == "flood")
        for (int i = 0; i < 9000; i++)
            std::cout << "{}\n";
    if (mode == "silent")
        std::this_thread::sleep_for(std::chrono::seconds(8));
    if (mode == "split") {
        std::cout << "\n{\"type\":\"res" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
        std::cout << "ult\"}\n";
    }
}

#include <cstdint>
#include <iostream>
#include <string>

int RunClient(const std::string& host, const std::string& port);

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: vasyoogle-cli <server_host> [port]\n";
        return 1;
    }
    return RunClient(argv[1], argc == 3 ? argv[2] : "9000");
}

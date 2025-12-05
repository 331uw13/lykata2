#include "lykata.hpp"


int main() {

    const char* lykata_rootdir = "./projects";
    Lykata lyk = Lykata(lykata_rootdir);
    lyk.run();

    return 0;
}

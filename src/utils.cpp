#include <filesystem>

#include "utils.hpp"
#include "lykata.hpp" 

namespace fs = std::filesystem;


std::string Utils::construct_path(std::initializer_list<std::string> dirs) {

    std::string path;
    path.reserve(256);


    for(size_t i = 0; i < dirs.size(); i++) {
        const std::string& str = *(dirs.begin() + i);

        if(str.size() == 0) {
            continue;
        }

        path.append(str);
        if(i+1 < dirs.size() && str.at(str.size()-1) != '/') {
            path.push_back('/');
        }
    }

    return path;
}

    
void Utils::safely_remove_directory(Lykata* lykata, const std::string& path) {

    if(path.find(lykata->get_rootdir()) == std::string::npos) {
        return;
    }

    if(path.find("*") != std::string::npos) {
        return;
    }


    fs::remove_all(path);
}



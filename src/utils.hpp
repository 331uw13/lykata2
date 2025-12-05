#ifndef UTILS_HPP
#define UTILS_HPP


// TODO: Refactor later. Should probably group utility functions better than like this.
//


#include <initializer_list>
#include <string>


class Lykata;

namespace Utils {
    std::string construct_path(std::initializer_list<std::string> dirs);
    void        safely_remove_directory(Lykata* lykata, const std::string& path);
};







#endif

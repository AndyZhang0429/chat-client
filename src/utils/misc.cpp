#include "misc.hpp"

#include <filesystem>
#include <string>

std::string read_file(const std::filesystem::path &path) {
    std::string ret;
    if(!path.parent_path().empty() && !std::filesystem::exists(path.parent_path())) std::filesystem::create_directories(path.parent_path());
    if(!std::filesystem::exists(path)) fclose(fopen(path.string().c_str(), "wb"));
    FILE* file = fopen(path.string().c_str(), "rb");
    char buf[1028];
    while(size_t read = fread(buf, 1, 1024, file)) ret.append(buf, buf + read);
    fclose(file);
    return ret;
}

void write_file(const std::filesystem::path &path, const std::string &content) {
    if(!path.parent_path().empty() && !std::filesystem::exists(path.parent_path())) std::filesystem::create_directories(path.parent_path());
    FILE* settings_file = fopen(path.string().c_str(), "wb");
    fwrite(content.c_str(), 1, content.length(), settings_file);
    fclose(settings_file);
}
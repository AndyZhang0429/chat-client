#ifndef __MISC_HPP
#define __MISC_HPP

#include <filesystem>
#include <string>

std::string read_file(const std::filesystem::path &path);
void write_file(const std::filesystem::path &path, const std::string &content);

#endif
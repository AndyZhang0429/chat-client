#include "clientfwd.hpp"

#include <filesystem>
#include "../utils/json_parse.hpp"

void init() {
    if(!std::filesystem::exists(settings_route)) {
        fclose(fopen(settings_route,"w"));
    }
    FILE* settings_file = fopen(settings_route, "r");
    char buf[1028];
    while(size_t read = fread(buf, 1, 1024, settings_file)) settings.append(buf, buf + read);
    fclose(settings_file);
    size_t pos = 0;
    try{
        settings_json = json::dict(settings, std::move(pos));
    } catch (const std::runtime_error &e) {
        logger << "Error when parsing settings.json (" << e.what() << ") at char "<< pos << ". Using {} instead. " << std::endl;
        settings_json = json::dict();
    }
}
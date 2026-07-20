#include "clientfwd.hpp"

#include "../utils/json_parse.hpp"

void destroy() {
    logger << "Quiting ... " << std::endl;
    std::string serialized;
    serialized = settings_json.serialize();
    FILE* settings_file = fopen(settings_route, "wb");
    fwrite(serialized.c_str(), 1, serialized.length(), settings_file);
    fclose(settings_file);
    logger << "The Program Successfully Quited. " << std::endl;
}
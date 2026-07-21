#include "clientfwd.hpp"

#include "../utils/json_parse.hpp"
#include "../utils/misc.hpp"

void destroy() {
    write_file(settings_route, settings_json.serialize());
    logger << "The Program Successfully Quited. " << std::endl;
}
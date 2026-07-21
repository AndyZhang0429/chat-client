#include "serverfwd.hpp"

#include <string>
#include "../utils/json_parse.hpp"
#include "../utils/sha256.hpp"
#include "../utils/misc.hpp"

void init() {
    std::string reg_string = read_file(user_key_registry_path);
    json::dict reg_dict;
    try{
        reg_dict = json::dict(reg_string);
    } catch (const std::exception &e) {
        // do nothing (?
    }
    for(std::pair<json::string, json::basic_object*> key_pair : reg_dict.getItems())
        if(key_pair.second->is_string()) 
            user_key_registry[sha256::string_to_bytes(key_pair.first.getObject())] = sha256::from_hex(reinterpret_cast<json::string*>(key_pair.second)->getObject());
    g_iMaxClientNumber.store(0);
    g_iCurClientNumber.store(0);
}
 
#include "serverfwd.hpp"

#include <iostream>
#include "../utils/json_parse.hpp"
#include "../utils/sha256.hpp"
#include "../utils/misc.hpp"

void destroy() {
    std::cout << "Quiting..." << std::endl;
    json::dict reg_dict;
    std::map<json::string, json::basic_object*> tmp;
    for(std::pair<std::vector<byte>, std::vector<byte>> key_pair : user_key_registry) 
        tmp[json::string().setObject(sha256::bytes_to_string(key_pair.first))] = &(new json::string())->setObject(sha256::hex_of(key_pair.second));
    reg_dict.setItems(tmp);
    write_file(user_key_registry_path, reg_dict.serialize());
    std::cout << "Quited!" << std::endl;
}
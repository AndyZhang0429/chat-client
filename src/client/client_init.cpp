#include "clientfwd.hpp"

#include <filesystem>
#include "../utils/json_parse.hpp"

void init() {
    // read file
    if(!std::filesystem::exists(settings_route)) {
        fclose(fopen(settings_route,"wb"));
    }
    FILE* settings_file = fopen(settings_route, "rb");
    char buf[1028];
    while(size_t read = fread(buf, 1, 1024, settings_file)) settings.append(buf, buf + read);
    fclose(settings_file);
    // parse to object
    size_t pos = 0;
    try{
        settings_json = json::dict(settings, std::move(pos));
    } catch (const std::runtime_error &e) {
        logger << "Error when parsing settings.json (" << e.what() << ") at char "<< pos << ". Using {} instead. " << std::endl;
        settings_json = json::dict();
    }
    // parse settings
    if(settings_json.haveItem(json::string().setObject("server_ip"))) {
        json::string* ip_obj = reinterpret_cast<json::string*>(settings_json.getItem(json::string().setObject("server_ip")));
        if(ip_obj == nullptr) throw("Server IP must be a string! ");
        server_ip = ip_obj->getObject();
    } else {
        server_ip = "127.0.0.1";
        settings_json.setItem(json::string().setObject("server_ip"), &(new json::string())->setObject(server_ip));
    }
    if(settings_json.haveItem(json::string().setObject("server_port"))) {
        json::string* port_obj_string = reinterpret_cast<json::string*>(settings_json.getItem(json::string().setObject("server_port")));
        json::number* port_obj_number = reinterpret_cast<json::number*>(settings_json.getItem(json::string().setObject("server_port")));
        if(port_obj_string != nullptr) server_port = port_obj_string->getObject();
        else if(port_obj_number != nullptr) server_port = std::to_string(static_cast<size_t>(port_obj_number->getObject()));
        else throw("Server IP must be a string or a number! ");
    } else {
        server_port = "9826";
        settings_json.setItem(json::string().setObject("server_port"), &(new json::string())->setObject(server_port));
    }
    if(settings_json.haveItem(json::string().setObject("lang"))) {
        json::string* lang_string = reinterpret_cast<json::string*>(settings_json.getItem(json::string().setObject("lang")));
        if(lang_string != nullptr) lang = lang_string->getObject();
        else throw("Server IP must be a string or a number! ");
    } else {
        lang = "en-us";
        settings_json.setItem(json::string().setObject("lang"), &(new json::string())->setObject(lang));
    }
    logger << "Configured server is at " << server_ip << ":" << server_port << ". " << std::endl;
}
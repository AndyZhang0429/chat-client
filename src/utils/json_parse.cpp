#include "json_parse.hpp"

bool json::is_visible_string(const std::string &s) {
    for(const char &c : s){
        if(c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b') ;
        else return false;
    }
    return true;
}

json::basic_object* json::try_parse(const std::string &s, size_t &&pos = 0) {
    while(pos < s.length()) {
        char c  = s[pos];
        if(c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b') ;
        else if(c == '{') return new dict(s, std::move(pos));
        else if(c == '[') return new list(s, std::move(pos));
        else if(c == '\"') return new string(s, std::move(pos));
        else if(c == 't' || c == 'f') return new binary_val(s, std::move(pos));
        else if(c == 'n') return new null(s, std::move(pos));
        else return new number(s, std::move(pos));
        ++pos;
    }
    throw std::runtime_error("Invalid Json String! ");
}

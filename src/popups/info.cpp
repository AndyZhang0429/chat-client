#include <filesystem>
#include <string>
#include <thread>
#include <chrono>
#include "../utils/json_parse.hpp"
#include "../utils/utf_cvt.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

std::string obj_key, lang;
std::wstring string_to_show; // utf-16
bool show_nothing = false;
bool show_original_key = false;
const std::string lang_dir = "resources/lang/";

int main(int argc, char *argv[]){
    if(argc >= 2) obj_key = argv[1];
    else show_nothing = true;
    if(argc >= 3) lang = argv[2];
    else show_original_key = true;
    if(!std::filesystem::exists(lang_dir + lang + ".json")) {
        show_original_key = true;
    }
    if(!show_nothing && !show_original_key) {
        std::string lang_unparsed;
        FILE* language_file = fopen((lang_dir + lang + ".json").c_str(), "rb");
        char buf[1028];
        while(size_t read = fread(buf, 1, 1024, language_file)) lang_unparsed.append(buf, buf + read);
        fclose(language_file);
        json::dict lang_json(lang_unparsed, 0);
        if(lang_json.haveItem(json::string().setObject(obj_key))) {
            if(lang_json.getItem(json::string().setObject(obj_key))->is_string()) {
                string_to_show = cvt_u8_u16(reinterpret_cast<json::string*>(lang_json.getItem(json::string().setObject(obj_key)))->getObject());
            } else {
                show_original_key = true;
            }
        } else {
            show_original_key = true;
        }
    }
    if(!show_nothing && show_original_key) string_to_show = cvt_u8_u16(obj_key);
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    WriteConsoleW(hOut, string_to_show.c_str(), string_to_show.length(), nullptr, nullptr);
    while(!(GetAsyncKeyState(VK_ESCAPE) & 0x8000)) std::this_thread::sleep_for(std::chrono::milliseconds(10));
#endif

    return 0;
}
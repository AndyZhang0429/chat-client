#ifndef __JSON_PARSE_HPP
#define __JSON_PARSE_HPP

#include <cmath>
#include <map>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>
#include "utf_cvt.hpp"

// all the functions in class are all inline.

namespace json {
    class basic_object {
        public:
            basic_object() = default;
            basic_object(const basic_object& other) = default;
            virtual bool is_string() const = 0;
            virtual bool is_number() const = 0;
            virtual bool is_dict() const = 0;
            virtual bool is_list() const = 0;
            virtual bool is_bool() const = 0;
            virtual bool is_null() const = 0;
            virtual basic_object* clone() const = 0;
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const = 0; // If not use_ascii, output utf-8. No \n at back
            virtual ~basic_object() {};
    };
    bool is_visible_string(const std::string &s);
    basic_object* try_parse(const std::string &, size_t &&); // When parsing, stop at the last parsed character but not the next.
    class string : public basic_object {
        public:
            string() = default;
            string(const string &other) = default;
            virtual bool is_string() const override {return true;}
            virtual bool is_number() const override {return false;}
            virtual bool is_dict() const override {return false;}
            virtual bool is_list() const override {return false;}
            virtual bool is_bool() const override {return false;}
            virtual bool is_null() const override {return false;}
            virtual string* clone() const override {return new string(*this);}
            string& operator= (const string &other) = default;
            virtual std::string& getObject() {return obj;}
            virtual string& setObject(std::string s) {obj = s; return *this;}
            bool operator== (const string &other) const {return obj == other.obj;}
            bool operator!= (const string &other) const {return obj != other.obj;}
            bool operator< (const string &other) const {return obj < other.obj;}
            bool operator> (const string &other) const {return obj > other.obj;}
            bool operator<= (const string &other) const {return obj <= other.obj;}
            bool operator>= (const string &other) const {return obj >= other.obj;}
            string(const std::string &s, size_t &&pos = 0) { // parse...
                bool started = false;
                bool trans = false;
                bool in_u_seq = false;
                bool end_u_seq = false;
                size_t rest_utf_16_c = 0;
                std::wstring tmp;
                wchar_t twc;
                obj.clear();
                while(pos < s.length()) {
                    char c = s[pos];
                    if(!started && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b')) ;
                    else if(!started && c == '\"') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(rest_utf_16_c) {
                        twc <<= 4;
                        if('0' <= c && c <= '9') twc += c - '0';
                        else if('a' <= c && c <= 'f') twc += c - 'a' + 10;
                        else if('A' <= c && c <= 'F') twc += c - 'A' + 10;
                        else throw std::runtime_error("Invalid Json String! ");
                        if(--rest_utf_16_c == 0) tmp += twc;
                        in_u_seq = true;
                    } else if(!trans && c == '\\') trans = true;
                    else if(trans && c == '\"') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back(c);
                        trans = false;
                    } else if(trans && c == '\\') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back(c);
                        trans = false;
                    } else if(trans && c == 't') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back('\t');
                        trans = false;
                    } else if(trans && c == 'r') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back('\r');
                        trans = false;
                    } else if(trans && c == 'n') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back('\n');
                        trans = false;
                    } else if(trans && c == 'b') {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back('\b');
                        trans = false;
                    } else if(trans && c == 'u') {
                        rest_utf_16_c = 4;
                        twc = 0;
                        in_u_seq = true;
                        trans = false;
                    } else if(!trans && c == '\"') break;
                    else {
                        if(tmp.length()) {
                            obj += cvt_u16_u8(tmp);
                            tmp.clear();
                        }
                        obj.push_back(c);
                    }
                    ++pos;
                }
                if(tmp.length()) {
                    obj += cvt_u16_u8(tmp);
                    tmp.clear();
                }
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                if(use_ascii) return serialize_ascii();
                else return serialize_u8();
            }
            ~string() = default;
        private:
            std::string obj;
            std::string serialize_u8() const {
                std::string ret;
                for(char c : obj) {
                    if(c == '\\') ret += "\\\\";
                    else if(c == '\"') ret += "\\\"";
                    else if(c == '\t') ret += "\\t";
                    else if(c == '\r') ret += "\\r";
                    else if(c == '\n') ret += "\\n";
                    else if(c == '\b') ret += "\\b";
                    else ret += c;
                }
                return '\"' + ret + '\"';
            }
            std::string serialize_ascii() const {
                std::string ret;
                std::wstring wobj = cvt_u8_u16(obj);
                for(wchar_t wc : wobj) {
                    if(wc == '\\') ret += "\\\\";
                    else if(wc == '\"') ret += "\\\"";
                    else if(wc == '\t') ret += "\\t";
                    else if(wc == '\r') ret += "\\r";
                    else if(wc == '\n') ret += "\\n";
                    else if(wc == '\b') ret += "\\b";
                    else if(wc >= 128) {
                        std::ostringstream ss;
                        ss << std::hex << static_cast<unsigned short>(wc);
                        ret += "\\u" + ss.str();
                    }
                    else ret += wc;
                }
                return '\"' + ret + '\"';
            }
    };
    class number : public basic_object {
        public:
            number() = default;
            number(const number &other) = default;
            virtual bool is_string() const override {return false;}
            virtual bool is_number() const override {return true;}
            virtual bool is_dict() const override {return false;}
            virtual bool is_list() const override {return false;}
            virtual bool is_bool() const override {return false;}
            virtual bool is_null() const override {return false;}
            virtual number* clone() const override {return new number(*this);}
            number& operator= (const number &other) = default;
            virtual double& getObject() {return obj;}
            virtual number& setObject(double num) {obj = num; return *this;}
            number(const std::string &s, size_t &&pos = 0) { // parse...
                std::istringstream ss(s);
                ss.seekg(pos);
                ss >> obj;
                if(ss.fail()) throw std::runtime_error("Invalid Json String! ");
                pos = static_cast<size_t>(ss.tellg()) - 1;
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                std::ostringstream ss;
                if(std::isnan(obj)) throw std::runtime_error("NaN cannot be serialized! ");
                else if(std::isinf(obj)) throw std::runtime_error("Inf cannot be serialized! ");
                ss << obj;
                if(ss.bad()) throw std::runtime_error("Error when transfering double to string! ");
                return ss.str();
            }
            ~number() = default;
        private:
            double obj;
    };
    class dict : public basic_object {
        public:
            dict() = default;
            dict(const dict &other) {operator=(other);};
            virtual bool is_string() const override {return false;}
            virtual bool is_number() const override {return false;}
            virtual bool is_dict() const override {return true;}
            virtual bool is_list() const override {return false;}
            virtual bool is_bool() const override {return false;}
            virtual bool is_null() const override {return false;}
            virtual dict* clone() const override {return new dict(*this);}
            dict& operator= (const dict &other) {
                for(std::pair<string, basic_object*> kv_pair : other.obj) {
                    obj[kv_pair.first] = kv_pair.second->clone();
                }
                return *this;
            }
            virtual std::map<string, basic_object*> getItems() const {return obj;}
            virtual void setItems(std::map<string, basic_object*> items) {obj = items;}
            virtual bool haveItem(const string& key) {return obj.count(key);}
            virtual basic_object* getItem(const string& key) {return obj[key];}
            virtual void setItem(const string& key, basic_object* value) {
                if(obj.count(key)) delete obj[key];
                obj[key] = value;
            }
            dict(const std::string &s, size_t &&pos = 0) { // parse...
                bool started = false;
                bool is_key = true;
                bool if_key = false;
                string key;
                basic_object* value = nullptr;
                obj.clear();
                while(pos < s.length()) {
                    char c = s[pos];
                    if(c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b') ;
                    else if(!started && c == '{') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(c == '}') {
                        if(!is_key) {
                            if(value == nullptr) throw std::runtime_error("Invalid Json String! ");
                            if(obj.count(key)) throw std::runtime_error("Invalid Json String! ");
                            obj[key] = value;
                            value = nullptr;
                            if_key = false;
                            is_key = true;
                        } else if(if_key) throw std::runtime_error("Invalid Json String! ");
                        started = false;
                        break;
                    } else if(is_key && c == ':') {
                        if(!if_key) throw std::runtime_error("Invalid Json String! ");
                        is_key = false;
                    } else if(is_key) {
                        if(if_key) throw std::runtime_error("Invalid Json String! ");
                        key = string(s, std::move(pos));
                        if_key = true;
                    } else if(!is_key && c == ',') {
                        if(value == nullptr) throw std::runtime_error("Invalid Json String! ");
                            if(obj.count(key)) throw std::runtime_error("Invalid Json String! ");
                        obj[key] = value;
                        value = nullptr;
                        if_key = false;
                        is_key = true;
                    } else if(!is_key) {
                        if(value != nullptr) throw std::runtime_error("Invalid Json String! ");
                        value = try_parse(s, std::move(pos));
                    }
                    ++pos;
                }
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                std::string ret;
                for(std::pair<string, basic_object*> kv_pair : obj) {
                    std::string tmp = kv_pair.first.serialize(indent, use_ascii) + " : " + kv_pair.second->serialize(indent, use_ascii) + ",\n";
                    bool start_line = true;
                    for(char c : tmp) {
                        if(start_line) for(size_t i = 0; i < indent; i++) ret += ' ';
                        if(c == '\n') start_line = true;
                        else start_line = false;
                        ret += c;
                    }
                }
                if(obj.size()) ret.erase(ret.find_last_of(","), 1);
                return "{\n" + ret + "}";
            }
            ~dict() {
                for(std::pair<string, basic_object*> kv_pair : obj) {
                    if(kv_pair.second != nullptr) delete kv_pair.second;
                }
            }
        private:
            std::map<string, basic_object*> obj;
    };
    class list : public basic_object {
        public:
            list() = default;
            list(const list &other) {operator=(other);}
            virtual bool is_string() const override {return false;}
            virtual bool is_number() const override {return false;}
            virtual bool is_dict() const override {return false;}
            virtual bool is_list() const override {return true;}
            virtual bool is_bool() const override {return false;}
            virtual bool is_null() const override {return false;}
            virtual list* clone() const override {return new list(*this);}
            list& operator= (const list &other) {
                for(basic_object* item : other.obj) {
                    obj.push_back(item->clone());
                }
                return *this;
            }
            virtual std::vector<basic_object*> getItems() const {return obj;}
            virtual void setItems(std::vector<basic_object*> items) {obj = items;}
            list(const std::string &s, size_t &&pos = 0) { // parse...
                bool started = false;
                basic_object* item = nullptr;
                obj.clear();
                while(pos < s.length()) { // This is just copy ...
                    char c = s[pos];
                    if(c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b') ;
                    else if(!started && c == '[') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(c == ']') {
                        if(item != nullptr) {
                            obj.push_back(item);
                            item = nullptr;
                        }
                        started = false;
                        break;
                    } else if(c == ',') {
                        if(item == nullptr) throw std::runtime_error("Invalid Json String! ");
                        obj.push_back(item);
                        item = nullptr;
                    } else {
                        item = try_parse(s, std::move(pos));
                    }
                    ++pos;
                }
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                std::string ret;
                for(basic_object* item : obj) {
                    std::string tmp = item->serialize(indent, use_ascii) + ",\n";
                    bool start_line = true;
                    for(char c : tmp) {
                        if(start_line) for(size_t i = 0; i < indent; i++) ret += ' ';
                        if(c == '\n') start_line = true;
                        else start_line = false;
                        ret += c;
                    }
                }
                if(obj.size()) ret.erase(ret.find_last_of(","), 1);
                return "[\n" + ret + "]";
            }
            ~list() {
                for(basic_object* item : obj) {
                    if(item != nullptr) delete item;
                }
            }
        private:
            std::vector<basic_object*> obj;
    };
    class binary_val : public basic_object {
        public:
            binary_val() = default;
            binary_val(const binary_val &other) = default;
            virtual bool is_string() const override {return false;}
            virtual bool is_number() const override {return false;}
            virtual bool is_dict() const override {return false;}
            virtual bool is_list() const override {return false;}
            virtual bool is_bool() const override {return true;}
            virtual bool is_null() const override {return false;}
            virtual bool getObject() const {return obj;}
            virtual binary_val* clone() const override {return new binary_val(*this);}
            binary_val& operator= (const binary_val &other) = default;
            virtual bool& getObject() {return obj;}
            virtual binary_val& setObject(bool s) {obj = s; return *this;}
            binary_val(const std::string &s, size_t &&pos = 0) { // parse...
                bool started = false;
                bool ended = false;
                std::string tmp;
                while(pos < s.length()) {
                    char c = s[pos];
                    if(!started && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b')) ;
                    else if(started && !ended && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b')) ended = true;
                    else if(ended) throw std::runtime_error("Invalid Json String! ");
                    else tmp.push_back(c);
                    if(tmp == "true") { // parsed
                        obj = true;
                        return;
                    }else if(tmp == "false") { // parsed
                        obj = false;
                        return;
                    }
                    ++pos;
                }
                throw std::runtime_error("Invalid Json String! ");
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                if(obj) return "true";
                else return "false";
            }
            ~binary_val() = default;
        private:
            bool obj;
    };
    class null : public basic_object {
        public:
            null() = default;
            null(const null &other) = default;
            virtual bool is_string() const override {return false;}
            virtual bool is_number() const override {return false;}
            virtual bool is_dict() const override {return false;}
            virtual bool is_list() const override {return false;}
            virtual bool is_bool() const override {return false;}
            virtual bool is_null() const override {return true;}
            virtual null* clone() const override {return new null(*this);}
            null& operator= (const null &other) = default;
            null(const std::string &s, size_t &&pos = 0) { // parse...
                bool started = false;
                bool ended = false;
                std::string tmp;
                while(pos < s.length()) {
                    char c = s[pos];
                    if(!started && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b')) ;
                    else if(started && !ended && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\b')) ended = true;
                    else if(ended) throw std::runtime_error("Invalid Json String! ");
                    else tmp.push_back(c);
                    if(tmp == "null") return;  // parsed
                    ++pos;
                }
                throw std::runtime_error("Invalid Json String! ");
            }
            virtual std::string serialize(size_t indent = 4, bool use_ascii = false) const override {
                return "null";
            }
            ~null() = default;
    };
}

#endif // __JSON_PARSE_HPP
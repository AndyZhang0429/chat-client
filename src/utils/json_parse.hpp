#ifndef __JSON_PARSE_HPP
#define __JSON_PARSE_HPP

#include <map>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>

namespace json {
    class basic_object {
        public:
            basic_object() = default;
            basic_object(const basic_object& other) = default;
            virtual ~basic_object() = 0;
            virtual bool is_string() const = 0;
            virtual bool is_number() const = 0;
            virtual bool is_dict() const = 0;
            virtual bool is_list() const = 0;
    };
    basic_object* try_parse(std::string);
    class string : public basic_object {
        public:
            string() = default;
            string(const string &other) = default;
            virtual bool is_string() const override {return true;};
            virtual bool is_number() const override {return false;};
            virtual bool is_dict() const override {return false;};
            virtual bool is_list() const override {return false;};
            virtual std::string getObject() const {return obj;};
            string(const std::string &s) { // parse...
                bool started = false;
                obj.clear();
                for(char c : s) {
                    if(!started && (c == ' ' || c == '\t' || c=='\n')) ;
                    else if(!started && c=='\"') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(c=='\"') started = false;
                    else obj.push_back(c);
                }
            }
            ~string() = default;
        private:
            std::string obj;
    };
    class number : public basic_object {
        public:
            number() = default;
            number(const number &other) = default;
            virtual bool is_string() const override {return false;};
            virtual bool is_number() const override {return true;};
            virtual bool is_dict() const override {return false;};
            virtual bool is_list() const override {return false;};
            number(const std::string &s) { // parse...
                std::istringstream ss(s);
                ss >> obj;
                if(ss.fail()) throw std::runtime_error("Invalid Json String! ");
            }
            ~number() = default;
        private:
            double obj;
    };
    class dict : public basic_object {
        public:
            dict() = default;
            dict(const dict &other) = default;
            virtual bool is_string() const override {return false;};
            virtual bool is_number() const override {return false;};
            virtual bool is_dict() const override {return true;};
            virtual bool is_list() const override {return false;};
            dict(const std::string &s) { // parse...
                bool started = false;
                bool is_key = true;
                bool in_string = true;
                size_t cnt_quo_marks = 0;
                std::string tmp;
                basic_object* key;
                std::stack<char> br;
                obj.clear();
                for(char c : s) {
                    if(!started && (c == ' ' || c == '\t' || c=='\n')) ;
                    else if(!started && c=='{') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(c=='}') started = false;
                    else if(is_key && cnt_quo_marks >= 2 && c==':') {
                        is_key = false;
                        if(cnt_quo_marks != 2) throw std::runtime_error("Invalid Json String! ");
                        key = try_parse(tmp);
                    } else if(is_key) {
                        tmp += c;
                        if(c == '\"') ++cnt_quo_marks;
                    } else if(!is_key && br.empty() && !in_string && c==',') {
                        is_key = true;
                        obj[key] = try_parse(tmp);
                        key = nullptr;
                    } else {
                        tmp += c;
                        if (c == '\"') {
                            in_string = !in_string;
                        } else if(!in_string) {
                            if(c == '(' || c == '[' || c == '{') br.push(c);
                            else if(c == ')') {
                                    if(br.top() == '(') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            } else if(c == ']') {
                                    if(br.top() == '[') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            } else if(c == '}') {
                                    if(br.top() == '{') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            }
                        }
                    }
                }
            }
            ~dict() = default;
        private:
            std::map<basic_object*, basic_object*> obj;
    };
    class list : public basic_object {
        public:
            list() = default;
            list(const list &other) = default;
            ~list() = default;
            virtual bool is_string() const override {return false;};
            virtual bool is_number() const override {return false;};
            virtual bool is_dict() const override {return false;};
            virtual bool is_list() const override {return true;};
            list(const std::string &s) { // parse...
                bool started = false;
                bool in_string = true;
                std::string tmp;
                std::stack<char> br;
                obj.clear();
                for(char c : s) {
                    if(!started && (c == ' ' || c == '\t' || c=='\n')) ;
                    else if(!started && c=='[') started = true;
                    else if(!started) throw std::runtime_error("Invalid Json String! ");
                    else if(c==']') started = false;
                    else if(br.empty() && !in_string && c==',') {
                        obj.push_back(try_parse(tmp));
                    } else {
                        tmp += c;
                        if (c == '\"') {
                            in_string = !in_string;
                        } else if(!in_string) {
                            if(c == '(' || c == '[' || c == '{') br.push(c);
                            else if(c == ')') {
                                    if(br.top() == '(') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            } else if(c == ']') {
                                    if(br.top() == '[') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            } else if(c == '}') {
                                    if(br.top() == '{') br.pop();
                                    else throw std::runtime_error("Invalid Json String! ");
                            }
                        }
                    }
                }
            }
        private:
            std::vector<basic_object*> obj;
    };
    basic_object* try_parse(std::string s) {
        for(char c : s) {
            if(c == ' ' || c == '\t' || c=='\n') ;
            else if(c == '{') return new dict(s);
            else if(c == '[') return new list(s);
            else if(c == '\"') return new string(s);
            else return new number(s);
        }
    }
}

#endif // __JSON_PARSE_HPP
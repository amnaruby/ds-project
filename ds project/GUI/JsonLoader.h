#ifndef JSONLOADER_H
#define JSONLOADER_H

#include <string>
#include "../model/DynArray.h"

                                                        
                                                               
class JsonValue
{
public:
    static constexpr int T_NULL = 0;
    static constexpr int T_BOOL = 1;
    static constexpr int T_NUM = 2;
    static constexpr int T_STR = 3;
    static constexpr int T_ARR = 4;
    static constexpr int T_OBJ = 5;

    int type;
    double number;
    bool boolean;
    std::string text;
    DynArray<JsonValue*> items;                                         
    DynArray<std::string> keys;                                           

    JsonValue() : type(T_NULL), number(0), boolean(false) {}
    ~JsonValue();

    int count() const { return items.size(); }
    const JsonValue* at(int i) const;
    const JsonValue* get(const char* key) const;                            

    int         asInt(int fallback = 0) const;
    std::string asString(const std::string& fallback = "") const;

                                      
    int         getInt(const char* key, int fallback = 0) const;
    std::string getString(const char* key, const std::string& fallback = "") const;

private:
    JsonValue(const JsonValue&);                                                 
    JsonValue& operator=(const JsonValue&);
};

class JsonLoader
{
public:
                                                                                           
    static JsonValue* parseText(const std::string& text, std::string& error);
    static JsonValue* parseFile(const std::string& path, std::string& error);
};

#endif

#ifndef JSONLOADER_H
#define JSONLOADER_H

#include <string>
#include "../model/DynArray.h"

// A tiny hand-written JSON reader (no library allowed).
// Supports objects, arrays, strings, numbers, true/false/null.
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
    DynArray<JsonValue*> items;       // array elements or object values
    DynArray<std::string> keys;       // object keys (same order as items)

    JsonValue() : type(T_NULL), number(0), boolean(false) {}
    ~JsonValue();

    int count() const { return items.size(); }
    const JsonValue* at(int i) const;
    const JsonValue* get(const char* key) const;          // NULL if missing

    int         asInt(int fallback = 0) const;
    std::string asString(const std::string& fallback = "") const;

    // Convenience lookups on objects.
    int         getInt(const char* key, int fallback = 0) const;
    std::string getString(const char* key, const std::string& fallback = "") const;

private:
    JsonValue(const JsonValue&);              // not copyable (owns its children)
    JsonValue& operator=(const JsonValue&);
};

class JsonLoader
{
public:
    // Caller owns (and must delete) the result. Returns NULL on failure and fills `error`.
    static JsonValue* parseText(const std::string& text, std::string& error);
    static JsonValue* parseFile(const std::string& path, std::string& error);
};

#endif

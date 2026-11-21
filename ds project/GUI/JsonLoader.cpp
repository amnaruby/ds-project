#include "JsonLoader.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

JsonValue::~JsonValue()
{
    for (int i = 0; i < items.size(); i++)
        delete items[i];
}

const JsonValue* JsonValue::at(int i) const
{
    if (i < 0 || i >= items.size()) return NULL;
    return items[i];
}

const JsonValue* JsonValue::get(const char* key) const
{
    if (type != T_OBJ) return NULL;
    for (int i = 0; i < keys.size(); i++)
        if (keys[i] == key) return items[i];
    return NULL;
}

int JsonValue::asInt(int fallback) const
{
    return type == T_NUM ? (int)number : fallback;
}

std::string JsonValue::asString(const std::string& fallback) const
{
    return type == T_STR ? text : fallback;
}

int JsonValue::getInt(const char* key, int fallback) const
{
    const JsonValue* v = get(key);
    return v ? v->asInt(fallback) : fallback;
}

std::string JsonValue::getString(const char* key, const std::string& fallback) const
{
    const JsonValue* v = get(key);
    return v ? v->asString(fallback) : fallback;
}

                                                                            
namespace
{
    struct Parser
    {
        const std::string& s;
        size_t pos;
        std::string error;

        Parser(const std::string& text) : s(text), pos(0) {}

        void skip()
        {
            while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
                pos++;
        }

        bool fail(const char* msg)
        {
            if (error.empty())
                error = std::string(msg) + " at character " + std::to_string((int)pos);
            return false;
        }

        bool parseString(std::string& out)
        {
            if (pos >= s.size() || s[pos] != '"') return fail("expected string");
            pos++;
            out.clear();
            while (pos < s.size() && s[pos] != '"')
            {
                if (s[pos] == '\\' && pos + 1 < s.size())
                {
                    pos++;
                    char c = s[pos];
                    if (c == 'n') out += '\n';
                    else if (c == 't') out += '\t';
                    else out += c;
                }
                else
                    out += s[pos];
                pos++;
            }
            if (pos >= s.size()) return fail("unterminated string");
            pos++;
            return true;
        }

        JsonValue* parseValue()
        {
            skip();
            if (pos >= s.size()) { fail("unexpected end"); return NULL; }
            char c = s[pos];
            JsonValue* v = new JsonValue();

            if (c == '{')
            {
                v->type = JsonValue::T_OBJ;
                pos++;
                skip();
                if (pos < s.size() && s[pos] == '}') { pos++; return v; }
                while (true)
                {
                    skip();
                    std::string key;
                    if (!parseString(key)) { delete v; return NULL; }
                    skip();
                    if (pos >= s.size() || s[pos] != ':') { fail("expected ':'"); delete v; return NULL; }
                    pos++;
                    JsonValue* child = parseValue();
                    if (!child) { delete v; return NULL; }
                    v->keys.push_back(key);
                    v->items.push_back(child);
                    skip();
                    if (pos < s.size() && s[pos] == ',') { pos++; continue; }
                    if (pos < s.size() && s[pos] == '}') { pos++; return v; }
                    fail("expected ',' or '}'"); delete v; return NULL;
                }
            }
            if (c == '[')
            {
                v->type = JsonValue::T_ARR;
                pos++;
                skip();
                if (pos < s.size() && s[pos] == ']') { pos++; return v; }
                while (true)
                {
                    JsonValue* child = parseValue();
                    if (!child) { delete v; return NULL; }
                    v->items.push_back(child);
                    skip();
                    if (pos < s.size() && s[pos] == ',') { pos++; continue; }
                    if (pos < s.size() && s[pos] == ']') { pos++; return v; }
                    fail("expected ',' or ']'"); delete v; return NULL;
                }
            }
            if (c == '"')
            {
                v->type = JsonValue::T_STR;
                if (!parseString(v->text)) { delete v; return NULL; }
                return v;
            }
            if (s.compare(pos, 4, "true") == 0) { v->type = JsonValue::T_BOOL; v->boolean = true; pos += 4; return v; }
            if (s.compare(pos, 5, "false") == 0) { v->type = JsonValue::T_BOOL; v->boolean = false; pos += 5; return v; }
            if (s.compare(pos, 4, "null") == 0) { pos += 4; return v; }

            if (c == '-' || (c >= '0' && c <= '9'))
            {
                size_t start = pos;
                pos++;
                while (pos < s.size() && ((s[pos] >= '0' && s[pos] <= '9') || s[pos] == '.' ||
                    s[pos] == 'e' || s[pos] == 'E' || s[pos] == '+' || s[pos] == '-'))
                    pos++;
                v->type = JsonValue::T_NUM;
                v->number = std::atof(s.substr(start, pos - start).c_str());
                return v;
            }

            fail("unexpected character");
            delete v;
            return NULL;
        }
    };
}

JsonValue* JsonLoader::parseText(const std::string& text, std::string& error)
{
    Parser p(text);
    JsonValue* v = p.parseValue();
    if (!v) error = p.error;
    return v;
}

JsonValue* JsonLoader::parseFile(const std::string& path, std::string& error)
{
    std::ifstream in(path.c_str());
    if (!in.is_open())
    {
        error = "cannot open " + path;
        return NULL;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    return parseText(ss.str(), error);
}

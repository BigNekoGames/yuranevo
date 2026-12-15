#include "json.hpp"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace lac {
namespace {
// Return the first invalid byte. Reject overlong sequences, surrogate code
// points and values outside Unicode, including in unescaped member names.
size_t bad_byte(const std::string& text) {
    for (size_t i = 0; i < text.size();) {
        auto start = i;
        unsigned c = static_cast<unsigned char>(text[i++]);
        if (c < 128)
            continue;
        if (c < 0xc2 || c > 0xf4)
            return start;
        int left = c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
        uint32_t cp = c & (0x7f >> (left + 1));
        for (int j = 0; j < left; ++j) {
            if (i == text.size())
                return start;
            unsigned next = static_cast<unsigned char>(text[i++]);
            if ((next & 0xc0) != 0x80)
                return start;
            cp = (cp << 6) | (next & 63);
        }
        if ((left == 2 && cp < 0x800) || (left == 3 && cp < 0x10000) ||
            (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
            return start;
    }
    return std::string::npos;
}

void unicode(std::string& out, uint32_t c) {
    if (c < 128) {
        out += char(c);
        return;
    }
    if (c < 2048)
        out += char(0xc0 | (c >> 6));
    else {
        if (c < 65536)
            out += char(0xe0 | (c >> 12));
        else {
            out += char(0xf0 | (c >> 18));
            out += char(0x80 | ((c >> 12) & 63));
        }
        out += char(0x80 | ((c >> 6) & 63));
    }
    out += char(0x80 | (c & 63));
}

struct Reader {
    const std::string& s;
    size_t pos = 0, nodes = 0;
    [[noreturn]] void fail(const char* reason) const { throw Error("json", "", reason, pos); }
    char peek() const { return pos < s.size() ? s[pos] : '\0'; }
    bool take(char c) {
        if (peek() != c)
            return false;
        ++pos;
        return true;
    }
    void ws() {
        while (take(' ') || take('\n') || take('\t') || take('\r')) {
        }
    }
    bool digit() const { return peek() >= '0' && peek() <= '9'; }
    void digits() {
        if (!digit())
            fail("Expected digits");
        do {
            ++pos;
        } while (digit());
    }
    unsigned hex4() {
        unsigned n = 0;
        for (int i = 0; i < 4; ++i) {
            char c = peek();
            n <<= 4;
            if (digit())
                n += c - '0';
            else if (c >= 'a' && c <= 'f')
                n += c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                n += c - 'A' + 10;
            else
                fail("Invalid Unicode escape");
            ++pos;
        }
        return n;
    }
    std::string string() {
        if (!take('"'))
            fail("Expected a quoted string");
        std::string out;
        while (!take('"')) {
            if (static_cast<unsigned char>(peek()) < 32)
                fail("Control byte or unterminated string");
            if (!take('\\')) {
                out += s[pos++];
                continue;
            }
            if (pos == s.size())
                fail("Incomplete escape");
            auto c = s[pos++];
            switch (c) {
            case '\\':
            case '"':
            case '/':
                out += c;
                break;
            case 'b':
                out += '\b';
                break;
            case 'f':
                out += '\f';
                break;
            case 'n':
                out += '\n';
                break;
            case 'r':
                out += '\r';
                break;
            case 't':
                out += '\t';
                break;
            case 'u': {
                unsigned cp = hex4();
                if (cp >= 0xd800 && cp <= 0xdbff) {
                    if (!take('\\') || !take('u'))
                        fail("Missing low surrogate");
                    auto low = hex4();
                    if (low < 0xdc00 || low > 0xdfff)
                        fail("Invalid low surrogate");
                    cp = 0x10000 + (cp - 0xd800) * 1024 + (low - 0xdc00);
                } else if (cp >= 0xdc00 && cp <= 0xdfff)
                    fail("Unexpected low surrogate");
                unicode(out, cp);
                break;
            }
            default:
                fail("Invalid escape");
            }
        }
        return out;
    }
    double number() {
        auto begin = s.data() + pos;
        take('-');
        if (!take('0'))
            digits();
        if (take('.'))
            digits();
        if (take('E') || take('e')) {
            if (!take('-'))
                take('+');
            digits();
        }
        double d = 0;
        auto end = s.data() + pos;
        const auto r = std::from_chars(begin, end, d);
        if (r.ec != std::errc{} || r.ptr != end || !std::isfinite(d))
            fail("Number out of range");
        return d;
    }
    Json read(int depth) {
        if (depth > 32 || ++nodes > 400000)
            fail("JSON complexity limit exceeded");
        ws();
        if (take('{')) {
            Obj obj;
            ws();
            if (take('}'))
                return obj;
            do {
                ws();
                auto key = string();
                ws();
                if (!take(':'))
                    fail("Missing colon");
                if (!obj.emplace(std::move(key), read(depth + 1)).second)
                    fail("Duplicate field");
                ws();
            } while (take(','));
            if (!take('}'))
                fail("Expected comma or end of object");
            return obj;
        }
        if (take('[')) {
            Arr arr;
            ws();
            if (take(']'))
                return arr;
            do {
                arr.push_back(read(depth + 1));
                ws();
            } while (take(','));
            if (!take(']'))
                fail("Expected comma or end of array");
            return arr;
        }
        if (peek() == '"')
            return string();
        if (peek() == '-' || digit())
            return number();
        if (s.compare(pos, 4, "true") == 0) {
            pos += 4;
            return true;
        }
        if (s.compare(pos, 5, "false") == 0) {
            pos += 5;
            return false;
        }
        if (s.compare(pos, 4, "null") == 0) {
            pos += 4;
            return {};
        }
        fail("Expected a JSON value");
    }
};

void quote(std::string& out, const std::string& s) {
    const char* hex = "0123456789abcdef";
    out += '"';
    for (unsigned char c : s) {
        if (c < 32) {
            out += "\\u00";
            out += hex[c >> 4];
            out += hex[c & 15];
        } else {
            if (c == '\\' || c == '"')
                out += '\\';
            out += char(c);
        }
    }
    out += '"';
}
void encode(std::string& out, const Json& j) {
    if (auto obj = j.as<Obj>()) {
        out += '{';
        for (const auto& [key, member] : *obj) {
            if (out.back() != '{')
                out += ',';
            quote(out, key);
            out += ':';
            encode(out, member);
        }
        out += '}';
    } else if (auto arr = j.as<Arr>()) {
        out += '[';
        for (const auto& elem : *arr) {
            if (out.back() != '[')
                out += ',';
            encode(out, elem);
        }
        out += ']';
    } else if (auto str = j.as<std::string>())
        quote(out, *str);
    else if (auto n = j.as<double>()) {
        if (!std::isfinite(*n))
            throw Error("internal", "", "Non-finite result");
        char buf[64];
        // Keep integral counts such as 1041600 as JSON integers. A number
        // in exponential notation becomes a float in many agent clients.
        auto r = std::abs(*n) < 9007199254740992. && std::trunc(*n) == *n
                     ? std::to_chars(buf, buf + sizeof(buf), static_cast<int64_t>(*n))
                     : std::to_chars(buf, buf + sizeof(buf), *n, std::chars_format::general);
        if (r.ec != std::errc{})
            throw Error("internal", "", "Number encoding failed");
        out.append(buf, r.ptr);
    } else if (auto b = j.as<bool>())
        out += *b ? "true" : "false";
    else
        out += "null";
}
} // namespace

Json parse(const std::string& text) {
    if (text.size() > max_input_bytes)
        throw Error("limit", "", "Input exceeds 8 MiB");
    auto b = bad_byte(text);
    if (b != std::string::npos)
        throw Error("json", "", "Invalid UTF-8", b);
    Reader reader{text};
    if (text.compare(0, 3, "\xef\xbb\xbf") == 0)
        reader.pos = 3;
    auto result = reader.read(0);
    reader.ws();
    if (reader.pos != text.size())
        reader.fail("Unexpected trailing data");
    return result;
}
bool valid_utf8(const std::string& text) {
    return bad_byte(text) == std::string::npos;
}
std::string pointer_key(const std::string& key) {
    std::string s;
    for (char c : key) {
        if (c == '~')
            s += "~0";
        else if (c == '/')
            s += "~1";
        else
            s += c;
    }
    return s;
}
std::string Json::dump() const {
    std::string out;
    encode(out, *this);
    return out;
}
} // namespace lac

/**
 * @file json.cpp
 * @brief Implementacao do parser e serializer JSON RFC 8259 em C++17 puro
 */

#include "servicos/json.h"

#include <cctype>
#include <climits>
#include <sstream>

namespace json {

std::string escaparString(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2u);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20u) {
                    static const char* HEX = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(HEX[(c >> 4u) & 0x0Fu]);
                    out.push_back(HEX[c & 0x0Fu]);
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    return out;
}

namespace {

void dumpInterno(const Value& v, std::string& out, int indent, int nivel) {
    auto quebrar = [&](int n) {
        if (indent <= 0) return;
        out.push_back('\n');
        out.append(static_cast<size_t>(n * indent), ' ');
    };

    switch (v.tipo()) {
        case Value::Tipo::NULO:
            out += "null";
            break;
        case Value::Tipo::BOOLEANO:
            out += v.comoBool() ? "true" : "false";
            break;
        case Value::Tipo::NUMERO:
            out += std::to_string(v.comoNumero());
            break;
        case Value::Tipo::TEXTO:
            out.push_back('"');
            out += escaparString(v.comoTexto());
            out.push_back('"');
            break;
        case Value::Tipo::ARRAY: {
            const auto& arr = v.comoArray();
            if (arr.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (size_t i = 0; i < arr.size(); ++i) {
                if (i > 0) out.push_back(',');
                quebrar(nivel + 1);
                dumpInterno(arr[i], out, indent, nivel + 1);
            }
            quebrar(nivel);
            out.push_back(']');
            break;
        }
        case Value::Tipo::OBJETO: {
            const auto& obj = v.comoObjeto();
            if (obj.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            size_t i = 0;
            for (const auto& par : obj) {
                if (i++ > 0) out.push_back(',');
                quebrar(nivel + 1);
                out.push_back('"');
                out += escaparString(par.first);
                out += (indent > 0) ? "\": " : "\":";
                dumpInterno(par.second, out, indent, nivel + 1);
            }
            quebrar(nivel);
            out.push_back('}');
            break;
        }
    }
}

class Parser {
  public:
    explicit Parser(const std::string& s) : s_(s) {}

    bool lerRaiz(Value& out, std::string* erro) {
        pularEspacos();
        if (!lerValor(out, 0)) {
            if (erro) *erro = erro_.empty() ? "JSON invalido" : erro_;
            return false;
        }
        pularEspacos();
        if (pos_ != s_.size()) {
            if (erro) *erro = "Conteudo extra apos JSON na posicao " + std::to_string(pos_);
            return false;
        }
        return true;
    }

  private:
    const std::string& s_;
    size_t pos_ = 0;
    std::string erro_;

    void falhar(const std::string& msg) {
        if (erro_.empty()) {
            erro_ = msg + " (pos " + std::to_string(pos_) + ")";
        }
    }

    void pularEspacos() {
        while (pos_ < s_.size()) {
            char c = s_[pos_];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') ++pos_;
            else break;
        }
    }

    bool lerLiteral(const char* lit) {
        size_t len = 0;
        while (lit[len] != '\0') ++len;
        if (s_.compare(pos_, len, lit) == 0) {
            pos_ += len;
            return true;
        }
        return false;
    }

    int hexDig(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return -1;
    }

    bool lerString(std::string& out) {
        if (pos_ >= s_.size() || s_[pos_] != '"') {
            falhar("Esperado '\"'");
            return false;
        }
        ++pos_;
        out.clear();
        while (pos_ < s_.size()) {
            unsigned char c = static_cast<unsigned char>(s_[pos_++]);
            if (c == '"') return true;
            if (c < 0x20u) {
                falhar("Caractere de controle nao escapado em string");
                return false;
            }
            if (c == '\\') {
                if (pos_ >= s_.size()) {
                    falhar("Escape truncado");
                    return false;
                }
                char esc = s_[pos_++];
                switch (esc) {
                    case '"':  out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/'); break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4u > s_.size()) {
                            falhar("Escape \\u truncado");
                            return false;
                        }
                        uint32_t cp = 0;
                        for (int i = 0; i < 4; ++i) {
                            int h = hexDig(s_[pos_++]);
                            if (h < 0) {
                                falhar("Escape \\u invalido");
                                return false;
                            }
                            cp = (cp << 4u) | static_cast<uint32_t>(h);
                        }
                        if (cp <= 0x7Fu) {
                            out.push_back(static_cast<char>(cp));
                        } else if (cp <= 0x7FFu) {
                            out.push_back(static_cast<char>(0xC0u | (cp >> 6u)));
                            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                        } else {
                            out.push_back(static_cast<char>(0xE0u | (cp >> 12u)));
                            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3Fu)));
                            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                        }
                        break;
                    }
                    default:
                        falhar("Escape invalido");
                        return false;
                }
            } else {
                out.push_back(static_cast<char>(c));
            }
        }
        falhar("String nao fechada");
        return false;
    }

    bool lerNumero(int64_t& out) {
        size_t ini = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') ++pos_;
        if (pos_ >= s_.size() || !std::isdigit(static_cast<unsigned char>(s_[pos_]))) {
            falhar("Numero invalido");
            return false;
        }
        while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) ++pos_;
        try {
            out = std::stoll(s_.substr(ini, pos_ - ini));
        } catch (const std::exception&) {
            falhar("Numero fora do intervalo int64");
            return false;
        }
        return true;
    }

    bool lerArray(Value& out, int prof) {
        if (prof > 64) { falhar("Profundidade maxima excedida"); return false; }
        ++pos_; // '['
        out = Value::array();
        pularEspacos();
        if (pos_ < s_.size() && s_[pos_] == ']') { ++pos_; return true; }
        while (pos_ < s_.size()) {
            Value elem;
            if (!lerValor(elem, prof + 1)) return false;
            out.push(std::move(elem));
            pularEspacos();
            if (pos_ < s_.size() && s_[pos_] == ',') {
                ++pos_;
                pularEspacos();
                continue;
            }
            if (pos_ < s_.size() && s_[pos_] == ']') {
                ++pos_;
                return true;
            }
            falhar("Esperado ',' ou ']' em array");
            return false;
        }
        falhar("Array nao fechado");
        return false;
    }

    bool lerObjeto(Value& out, int prof) {
        if (prof > 64) { falhar("Profundidade maxima excedida"); return false; }
        ++pos_; // '{'
        out = Value::objeto();
        pularEspacos();
        if (pos_ < s_.size() && s_[pos_] == '}') { ++pos_; return true; }
        while (pos_ < s_.size()) {
            pularEspacos();
            std::string chave;
            if (!lerString(chave)) return false;
            pularEspacos();
            if (pos_ >= s_.size() || s_[pos_] != ':') {
                falhar("Esperado ':' apos chave");
                return false;
            }
            ++pos_;
            pularEspacos();
            Value val;
            if (!lerValor(val, prof + 1)) return false;
            out.set(chave, std::move(val));
            pularEspacos();
            if (pos_ < s_.size() && s_[pos_] == ',') {
                ++pos_;
                continue;
            }
            if (pos_ < s_.size() && s_[pos_] == '}') {
                ++pos_;
                return true;
            }
            falhar("Esperado ',' ou '}' em objeto");
            return false;
        }
        falhar("Objeto nao fechado");
        return false;
    }

    bool lerValor(Value& out, int prof) {
        pularEspacos();
        if (pos_ >= s_.size()) { falhar("Fim inesperado"); return false; }
        char c = s_[pos_];
        if (c == '{') return lerObjeto(out, prof);
        if (c == '[') return lerArray(out, prof);
        if (c == '"') {
            std::string str;
            if (!lerString(str)) return false;
            out = Value(std::move(str));
            return true;
        }
        if (c == 't' && lerLiteral("true")) { out = Value(true); return true; }
        if (c == 'f' && lerLiteral("false")) { out = Value(false); return true; }
        if (c == 'n' && lerLiteral("null")) { out = Value(); return true; }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            int64_t n = 0;
            if (!lerNumero(n)) return false;
            out = Value(n);
            return true;
        }
        falhar("Token JSON inesperado");
        return false;
    }
};

} // namespace

std::string Value::dump(int indent) const {
    std::string out;
    dumpInterno(*this, out, indent, 0);
    return out;
}

bool parse(const std::string& texto, Value& out, std::string* erro) {
    Parser p(texto);
    return p.lerRaiz(out, erro);
}

} // namespace json

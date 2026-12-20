/**
 * @file json.h
 * @brief Serializer e parser JSON RFC 8259 em C++17 puro (sem dependencias)
 */

#ifndef KANBAN_SERVICOS_JSON_H
#define KANBAN_SERVICOS_JSON_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace json {

class Value {
  public:
    enum class Tipo { NULO, BOOLEANO, NUMERO, TEXTO, ARRAY, OBJETO };

  private:
    Tipo tipo_ = Tipo::NULO;
    bool bool_ = false;
    int64_t num_ = 0;
    std::string str_;
    std::vector<Value> arr_;
    std::map<std::string, Value> obj_;

  public:
    Value() : tipo_(Tipo::NULO) {}
    explicit Value(bool b) : tipo_(Tipo::BOOLEANO), bool_(b) {}
    explicit Value(int64_t n) : tipo_(Tipo::NUMERO), num_(n) {}
    explicit Value(int n) : tipo_(Tipo::NUMERO), num_(n) {}
    explicit Value(std::string s) : tipo_(Tipo::TEXTO), str_(std::move(s)) {}
    explicit Value(const char* s) : tipo_(Tipo::TEXTO), str_(s ? s : "") {}

    static Value array() { Value v; v.tipo_ = Tipo::ARRAY; return v; }
    static Value objeto() { Value v; v.tipo_ = Tipo::OBJETO; return v; }

    Tipo tipo() const { return tipo_; }
    bool ehNulo() const { return tipo_ == Tipo::NULO; }
    bool ehBool() const { return tipo_ == Tipo::BOOLEANO; }
    bool ehNumero() const { return tipo_ == Tipo::NUMERO; }
    bool ehTexto() const { return tipo_ == Tipo::TEXTO; }
    bool ehArray() const { return tipo_ == Tipo::ARRAY; }
    bool ehObjeto() const { return tipo_ == Tipo::OBJETO; }

    bool comoBool(bool padrao = false) const { return ehBool() ? bool_ : padrao; }
    int64_t comoNumero(int64_t padrao = 0) const { return ehNumero() ? num_ : padrao; }
    const std::string& comoTexto() const { return str_; }
    const std::vector<Value>& comoArray() const { return arr_; }
    const std::map<std::string, Value>& comoObjeto() const { return obj_; }

    void push(Value v) { arr_.push_back(std::move(v)); }
    void set(const std::string& chave, Value v) { obj_[chave] = std::move(v); }
    bool contem(const std::string& chave) const { return obj_.find(chave) != obj_.end(); }
    const Value* get(const std::string& chave) const {
        auto it = obj_.find(chave);
        return (it == obj_.end()) ? nullptr : &it->second;
    }

    /**
     * @brief Serializa o valor JSON (bonito se indent > 0, compacto se indent == 0)
     */
    std::string dump(int indent = 2) const;
};

/**
 * @brief Faz parse estrito de uma string JSON
 * @param texto  Conteudo JSON
 * @param out    Valor resultante
 * @param erro   Mensagem de erro detalhada (opcional)
 * @return true se valido, false se sintaxe invalida
 */
bool parse(const std::string& texto, Value& out, std::string* erro = nullptr);

/**
 * @brief Escapa uma string segundo JSON RFC 8259
 */
std::string escaparString(const std::string& s);

} // namespace json

#endif // KANBAN_SERVICOS_JSON_H

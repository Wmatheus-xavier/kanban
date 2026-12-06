/**
 * @file persistencia.cpp
 * @brief Implementacao de Persistencia (arquivo local atras das interfaces de servico)
 */

#include "servicos/persistencia.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>
#include "utilitarios/utilitarios.h"

using namespace std;

namespace {

const char* const CABECALHO = "KANBAN-DADOS";
const char* const VERSAO    = "1";
const char        SEP       = '\t';

// ---------------------------------------------------------------------------
// Construtores de objetos de dominio (lancam invalid_argument se invalido)
// ---------------------------------------------------------------------------
Identificador mkId(const string& s)  { Identificador x; x.setValor(s);     return x; }
Nome          mkNome(const string& s) { Nome x;         x.setNome(s);      return x; }
Texto         mkTexto(const string& s){ Texto x;        x.setValor(s);     return x; }
Timestamp     mkTs(const string& s)  { Timestamp x;     x.setValor(s);     return x; }
Email         mkEmail(const string& s){ Email x;        x.setEmail(s);     return x; }
Senha         mkSenha(const string& s){ Senha x;        x.setSenha(s);     return x; }
Papel         mkPapel(const string& s){ Papel x;        x.setPapel(s);     return x; }
Prioridade    mkPrio(const string& s) { Prioridade x;   x.setPrioridade(s);return x; }
Estado        mkEstado(const string& s){ Estado x;      x.setEstado(s);    return x; }
Tamanho       mkTam(const string& s)  { Tamanho x;      x.setTamanho(s);   return x; }

Limite mkLimite(const string& s) {
    if (s.empty() || s.size() > 3) throw invalid_argument("Limite invalido.");
    Limite x;
    x.setLimite(paraInt(s));
    return x;
}

/// Divide a linha em campos separados por TAB (preserva campos vazios).
vector<string> dividir(const string& linha) {
    vector<string> campos;
    string atual;
    for (char c : linha) {
        if (c == SEP) {
            campos.push_back(atual);
            atual.clear();
        } else {
            atual += c;
        }
    }
    campos.push_back(atual);
    return campos;
}


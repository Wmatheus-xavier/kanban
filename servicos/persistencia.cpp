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

/// Conteudo ja validado do arquivo, pronto para ser aplicado aos containers.
struct Dados {
    struct Cartao {
        CartaoDeAtividade cartao;
        Identificador     quadro;
        Email             dev;
    };
    vector<Pessoa>                     pessoas;
    vector<pair<Projeto, Email>>       projetos;
    vector<pair<Quadro, Identificador>> quadros;
    vector<Cartao>                     cartoes;
};

/**
 * Le e valida o arquivo inteiro. Retorna false (com descricao em *erro) se
 * qualquer detalhe estiver errado; nada e aplicado nesse caso.
 */
bool lerArquivo(const string& caminho, Dados* dados, string* erro) {
    ifstream in(caminho, ios::binary);
    if (!in) {
        *erro = "Nao foi possivel abrir " + caminho;
        return false;
    }

    string linha;
    int numero = 0;
    bool temFim = false;
    size_t registros = 0;
    set<string> chavesP, chavesJ, chavesQ, chavesC;

    try {
        while (getline(in, linha)) {
            numero++;
            if (!linha.empty() && linha.back() == '\r') linha.pop_back();
            if (temFim) {
                if (linha.empty()) continue;
                throw invalid_argument("conteudo apos FIM");
            }
            vector<string> f = dividir(linha);

            if (numero == 1) {
                if (f.size() != 2 || f[0] != CABECALHO || f[1] != VERSAO) {
                    throw invalid_argument("cabecalho ou versao desconhecidos");
                }
                continue;
            }

            const string& tipo = f[0];
            if (tipo == "P" && f.size() == 5) {
                Pessoa p;
                p.setEmail(mkEmail(f[1]));
                p.setNome(mkNome(f[2]));
                p.setSenha(mkSenha(f[3]));
                p.setPapel(mkPapel(f[4]));
                if (!chavesP.insert(f[1]).second) throw invalid_argument("pessoa duplicada");
                dados->pessoas.push_back(p);
                registros++;
            } else if (tipo == "J" && f.size() == 7) {
                Projeto p;
                p.setIdentificador(mkId(f[1]));
                p.setNome(mkNome(f[2]));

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
                p.setDescricao(mkTexto(f[3]));
                p.setInicio(mkTs(f[4]));
                p.setTermino(mkTs(f[5]));
                if (!chavesJ.insert(f[1]).second) throw invalid_argument("projeto duplicado");
                dados->projetos.push_back(make_pair(p, mkEmail(f[6])));
                registros++;
            } else if (tipo == "Q" && f.size() == 5) {
                Quadro q;
                q.setIdentificador(mkId(f[1]));
                q.setNome(mkNome(f[2]));
                q.setLimite(mkLimite(f[3]));
                if (!chavesQ.insert(f[1]).second) throw invalid_argument("quadro duplicado");
                dados->quadros.push_back(make_pair(q, mkId(f[4])));
                registros++;
            } else if (tipo == "C" && f.size() == 12) {
                Dados::Cartao c;
                c.cartao.setIdentificador(mkId(f[1]));
                c.cartao.setNome(mkNome(f[2]));
                c.cartao.setDescricao(mkTexto(f[3]));
                c.cartao.setPrioridade(mkPrio(f[4]));
                c.cartao.setEstado(mkEstado(f[5]));
                c.cartao.setTamanho(mkTam(f[6]));
                c.cartao.setEntrada(mkTs(f[7]));
                c.cartao.setInicio(mkTs(f[8]));
                c.cartao.setTermino(mkTs(f[9]));
                c.quadro = mkId(f[10]);
                c.dev    = mkEmail(f[11]);
                if (!chavesC.insert(f[1]).second) throw invalid_argument("cartao duplicado");
                dados->cartoes.push_back(c);
                registros++;
            } else if (tipo == "FIM" && f.size() == 2) {
                if (f[1] != to_string(registros)) throw invalid_argument("contagem de registros");
                temFim = true;
            } else {
                throw invalid_argument("registro desconhecido ou incompleto");
            }
        }
        if (numero == 0 || !temFim) throw invalid_argument("arquivo truncado (sem FIM)");

        // Integridade referencial
        map<string, string> papeis;
        for (const Pessoa& p : dados->pessoas) {
            papeis[p.getEmail().getEmail()] = p.getPapel().getPapel();
        }
        for (const auto& par : dados->projetos) {
            auto it = papeis.find(par.second.getEmail());
            if (it == papeis.end() || it->second != "GESTOR") {
                throw invalid_argument("projeto com gestor invalido");
            }
        }
        for (const auto& par : dados->quadros) {
            if (!chavesJ.count(par.second.getValor())) {
                throw invalid_argument("quadro com projeto inexistente");
            }
        }
        for (const auto& c : dados->cartoes) {
            if (!chavesQ.count(c.quadro.getValor())) {
                throw invalid_argument("cartao com quadro inexistente");
            }
            auto it = papeis.find(c.dev.getEmail());
            if (it == papeis.end() || it->second != "DESENVOLVEDOR") {
                throw invalid_argument("cartao com desenvolvedor invalido");
            }
        }
    } catch (const invalid_argument& e) {
        *erro = "Arquivo " + caminho + " invalido (linha " + to_string(numero) + "): " + e.what();
        return false;
    }
    return true;
}

}  // namespace

// ---------------------------------------------------------------------------
// Persistencia
// ---------------------------------------------------------------------------

Persistencia::Persistencia(const string& caminho, ContainerPessoas* cntrPessoas,
                           ContainerProjetos* cntrProjetos, ContainerQuadros* cntrQuadros,
                           ContainerCartoes* cntrCartoes)
    : caminho(caminho), cntrPessoas(cntrPessoas), cntrProjetos(cntrProjetos),
      cntrQuadros(cntrQuadros), cntrCartoes(cntrCartoes), carregando(false) {}

string Persistencia::getCaminho() const { return caminho; }

string Persistencia::ultimoErro() const { return erro; }

Persistencia::Resultado Persistencia::carregar() {
    namespace fs = std::filesystem;
    erro.clear();
    error_code ec;
    const string bak = caminho + ".bak";

    Dados dados;
    bool aplicado = false;
    Resultado resultado = Resultado::ARQUIVO_NOVO;

    bool existePrincipal = fs::exists(caminho, ec);
    if (existePrincipal) {
        if (lerArquivo(caminho, &dados, &erro)) {
            aplicado  = true;
            resultado = Resultado::CARREGADO;
        } else {
            // Preserva o arquivo ruim para analise; nao sera sobrescrito
            fs::rename(caminho, caminho + ".corrompido", ec);
        }
    }
    if (!aplicado && fs::exists(bak, ec)) {
        Dados dadosBak;
        string erroBak;
        if (lerArquivo(bak, &dadosBak, &erroBak)) {
            dados     = std::move(dadosBak);
            aplicado  = true;
            resultado = Resultado::RECUPERADO_BACKUP;
        } else if (erro.empty()) {
            erro = erroBak;
        }
    }
    if (!aplicado) {
        return existePrincipal ? Resultado::CORROMPIDO : Resultado::ARQUIVO_NOVO;
    }

    carregando = true;
    for (const Pessoa& p : dados.pessoas)         cntrPessoas->incluir(p);
    for (const auto& par : dados.projetos)        cntrProjetos->incluir(par.first, par.second);
    for (const auto& par : dados.quadros)         cntrQuadros->incluir(par.first, par.second);
    for (const auto& c : dados.cartoes)           cntrCartoes->incluir(c.cartao, c.quadro, c.dev);
    carregando = false;

    if (resultado == Resultado::RECUPERADO_BACKUP) salvar();  // restaura o arquivo principal
    return resultado;
}

bool Persistencia::salvar() {
    namespace fs = std::filesystem;
    erro.clear();
    const string tmp = caminho + ".tmp";
    size_t registros = 0;

    {
        ofstream out(tmp, ios::binary | ios::trunc);
        if (!out) {
            erro = "Nao foi possivel criar " + tmp;
            return false;
        }
        error_code ecp;
        fs::permissions(tmp, fs::perms::owner_read | fs::perms::owner_write,
                        fs::perm_options::replace, ecp);

        out << CABECALHO << SEP << VERSAO << '\n';

        for (const Email& e : cntrPessoas->listar()) {
            Pessoa p;
            p.setEmail(e);
            if (!cntrPessoas->pesquisar(&p)) continue;
            out << 'P' << SEP << p.getEmail().getEmail() << SEP << p.getNome().getNome() << SEP
                << p.getSenha().getSenha() << SEP << p.getPapel().getPapel() << '\n';
            registros++;
        }
        for (const Identificador& id : cntrProjetos->listar()) {
            Projeto p;
            p.setIdentificador(id);
            Email gestor;
            if (!cntrProjetos->pesquisar(&p) || !cntrProjetos->pesquisarGestor(id, &gestor)) {
                erro = "Projeto inconsistente: " + id.getValor();
                out.close();
                fs::remove(tmp, ecp);
                return false;
            }
            out << 'J' << SEP << p.getIdentificador().getValor() << SEP << p.getNome().getNome()
                << SEP << p.getDescricao().getValor() << SEP << p.getInicio().getValor() << SEP
                << p.getTermino().getValor() << SEP << gestor.getEmail() << '\n';
            registros++;
        }
        for (const Identificador& id : cntrQuadros->listar()) {
            Quadro q;
            q.setIdentificador(id);
            Identificador projeto;
            if (!cntrQuadros->pesquisar(&q) || !cntrQuadros->pesquisarProjeto(id, &projeto)) {
                erro = "Quadro inconsistente: " + id.getValor();
                out.close();
                fs::remove(tmp, ecp);
                return false;
            }
            out << 'Q' << SEP << q.getIdentificador().getValor() << SEP << q.getNome().getNome()
                << SEP << q.getLimite().getLimite() << SEP << projeto.getValor() << '\n';
            registros++;
        }
        for (const Identificador& id : cntrCartoes->listar()) {
            CartaoDeAtividade c;
            c.setIdentificador(id);
            Identificador quadro;
            Email dev;
            if (!cntrCartoes->pesquisar(&c) || !cntrCartoes->pesquisarQuadro(id, &quadro) ||
                !cntrCartoes->pesquisarDesenvolvedor(id, &dev)) {
                erro = "Cartao inconsistente: " + id.getValor();
                out.close();
                fs::remove(tmp, ecp);
                return false;
            }
            out << 'C' << SEP << c.getIdentificador().getValor() << SEP << c.getNome().getNome()
                << SEP << c.getDescricao().getValor() << SEP << c.getPrioridade().getPrioridade()
                << SEP << c.getEstado().getEstado() << SEP << c.getTamanho().getTamanho() << SEP
                << c.getEntrada().getValor() << SEP << c.getInicio().getValor() << SEP
                << c.getTermino().getValor() << SEP << quadro.getValor() << SEP
                << dev.getEmail() << '\n';
            registros++;
        }
        out << "FIM" << SEP << registros << '\n';
        out.flush();
        if (!out) {
            erro = "Falha ao gravar " + tmp;
            out.close();
            fs::remove(tmp, ecp);
            return false;
        }
    }

    error_code ec;
    if (fs::exists(caminho, ec)) {
        // Guarda a ultima versao boa; falha aqui nao impede o salvamento
        fs::copy_file(caminho, caminho + ".bak", fs::copy_options::overwrite_existing, ec);
    }
    fs::rename(tmp, caminho, ec);
    if (ec) {
        erro = "Nao foi possivel atualizar " + caminho + ": " + ec.message();
        error_code ecr;
        fs::remove(tmp, ecr);
        return false;
    }
    return true;
}

void Persistencia::ativarAutoSalvar() {
    auto observador = [this]() {
        if (!carregando) salvar();
    };
    cntrPessoas->setObservador(observador);
    cntrProjetos->setObservador(observador);
    cntrQuadros->setObservador(observador);
    cntrCartoes->setObservador(observador);
}

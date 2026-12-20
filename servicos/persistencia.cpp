/**
 * @file persistencia.cpp
 * @brief Implementacao da Persistencia v2 (JSON + SHA-256 + PBKDF2 + escrita atomica)
 */

#include "servicos/persistencia.h"

#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>
#include "servicos/json.h"
#include "servicos/seguranca.h"
#include "utilitarios/utilitarios.h"

#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#endif

using namespace std;

namespace {

const char* const CABECALHO_TSV = "KANBAN-DADOS";
const char* const VERSAO_TSV    = "1";
const char        SEP_TSV       = '\t';
const int64_t     SCHEMA_JSON   = 2;

// Placeholder interno valido pelo dominio Senha (5 chars). Quando carregado do
// JSON v2, a autenticacao SEMPRE valida contra senhaHash (PBKDF2-HMAC-SHA256).
const char* const SENHA_SENTINELA = "x0x0x";

Identificador mkId(const string& s)   { Identificador x; x.setValor(s);     return x; }
Nome          mkNome(const string& s) { Nome x;          x.setNome(s);      return x; }
Texto         mkTexto(const string& s){ Texto x;         x.setValor(s);     return x; }
Timestamp     mkTs(const string& s)   { Timestamp x;     x.setValor(s);     return x; }
Email         mkEmail(const string& s){ Email x;         x.setEmail(s);     return x; }
Senha         mkSenha(const string& s){ Senha x;         x.setSenha(s);     return x; }
Papel         mkPapel(const string& s){ Papel x;         x.setPapel(s);     return x; }
Prioridade    mkPrio(const string& s) { Prioridade x;    x.setPrioridade(s);return x; }
Estado        mkEstado(const string& s){ Estado x;       x.setEstado(s);    return x; }
Tamanho       mkTam(const string& s)  { Tamanho x;       x.setTamanho(s);   return x; }

Limite mkLimite(const string& s) {
    Limite l;
    l.setLimite(paraInt(s));
    return l;
}

Limite mkLimiteInt(int64_t v) {
    if (v < 1 || v > 25) throw invalid_argument("limite fora de 1..25");
    Limite l;
    l.setLimite(static_cast<int>(v));
    return l;
}

vector<string> separarTsv(const string& linha) {
    vector<string> campos;
    size_t ini = 0;
    for (;;) {
        size_t pos = linha.find(SEP_TSV, ini);
        if (pos == string::npos) {
            campos.push_back(linha.substr(ini));
            return campos;
        }
        campos.push_back(linha.substr(ini, pos - ini));
        ini = pos + 1;
    }
}

struct Dados {
    struct PessoaReg {
        Pessoa pessoa;
        string senhaHash; // vazio se vindo do legado TSV (sera hasheado na carga)
    };
    struct CartaoReg {
        CartaoDeAtividade cartao;
        Identificador quadro;
        Email dev;
    };
    vector<PessoaReg>                 pessoas;
    vector<pair<Projeto, Email>>      projetos;
    vector<pair<Quadro, Identificador>> quadros;
    vector<CartaoReg>                 cartoes;
};

void validarIntegridadeReferencial(const Dados& dados) {
    map<string, string> papeis;
    for (const auto& pr : dados.pessoas) {
        papeis[pr.pessoa.getEmail().getEmail()] = pr.pessoa.getPapel().getPapel();
    }
    for (const auto& par : dados.projetos) {
        auto it = papeis.find(par.second.getEmail());
        if (it == papeis.end() || it->second != "GESTOR") {
            throw invalid_argument("projeto com gestor invalido");
        }
    }
    set<string> idsProjetos;
    for (const auto& par : dados.projetos) {
        idsProjetos.insert(par.first.getIdentificador().getValor());
    }
    for (const auto& par : dados.quadros) {
        if (!idsProjetos.count(par.second.getValor())) {
            throw invalid_argument("quadro com projeto inexistente");
        }
    }
    set<string> idsQuadros;
    for (const auto& par : dados.quadros) {
        idsQuadros.insert(par.first.getIdentificador().getValor());
    }
    for (const auto& c : dados.cartoes) {
        if (!idsQuadros.count(c.quadro.getValor())) {
            throw invalid_argument("cartao com quadro inexistente");
        }
        auto it = papeis.find(c.dev.getEmail());
        if (it == papeis.end() || it->second != "DESENVOLVEDOR") {
            throw invalid_argument("cartao com desenvolvedor invalido");
        }
    }
}

string exigirTexto(const json::Value& obj, const char* chave) {
    const json::Value* v = obj.get(chave);
    if (!v || !v->ehTexto()) {
        throw invalid_argument(string("campo texto ausente/invalido: ") + chave);
    }
    return v->comoTexto();
}

int64_t exigirNumero(const json::Value& obj, const char* chave) {
    const json::Value* v = obj.get(chave);
    if (!v || !v->ehNumero()) {
        throw invalid_argument(string("campo numero ausente/invalido: ") + chave);
    }
    return v->comoNumero();
}

const json::Value& exigirArray(const json::Value& obj, const char* chave) {
    const json::Value* v = obj.get(chave);
    if (!v || !v->ehArray()) {
        throw invalid_argument(string("campo array ausente/invalido: ") + chave);
    }
    return *v;
}

bool lerArquivoJson(const string& conteudo, Dados* dados, string* erro) {
    json::Value raiz;
    string errParse;
    if (!json::parse(conteudo, raiz, &errParse)) {
        *erro = "JSON invalido: " + errParse;
        return false;
    }
    try {
        if (!raiz.ehObjeto()) throw invalid_argument("raiz JSON deve ser objeto");
        int64_t ver = exigirNumero(raiz, "schemaVersion");
        if (ver != SCHEMA_JSON) throw invalid_argument("schemaVersion nao suportada");

        string checksumSalvo = exigirTexto(raiz, "checksum");
        const json::Value* dadosVal = raiz.get("dados");
        if (!dadosVal || !dadosVal->ehObjeto()) {
            throw invalid_argument("objeto 'dados' ausente");
        }

        string checksumCalculado = seguranca::sha256Hex(dadosVal->dump(0));
        if (!seguranca::compararTempoConstante(checksumSalvo, checksumCalculado)) {
            throw invalid_argument("checksum SHA-256 divergente (arquivo adulterado ou corrompido)");
        }

        set<string> chavesP, chavesJ, chavesQ, chavesC;

        for (const auto& item : exigirArray(*dadosVal, "pessoas").comoArray()) {
            if (!item.ehObjeto()) throw invalid_argument("registro pessoa invalido");
            Dados::PessoaReg pr;
            string email = exigirTexto(item, "email");
            string nome  = exigirTexto(item, "nome");
            string papel = exigirTexto(item, "papel");
            string hash  = exigirTexto(item, "senhaHash");
            if (!seguranca::ehHashSenha(hash)) {
                throw invalid_argument("senhaHash invalido");
            }
            pr.pessoa.setEmail(mkEmail(email));
            pr.pessoa.setNome(mkNome(nome));
            pr.pessoa.setSenha(mkSenha(SENHA_SENTINELA));
            pr.pessoa.setPapel(mkPapel(papel));
            pr.senhaHash = hash;
            if (!chavesP.insert(email).second) throw invalid_argument("pessoa duplicada");
            dados->pessoas.push_back(std::move(pr));
        }

        for (const auto& item : exigirArray(*dadosVal, "projetos").comoArray()) {
            if (!item.ehObjeto()) throw invalid_argument("registro projeto invalido");
            Projeto p;
            string id = exigirTexto(item, "id");
            p.setIdentificador(mkId(id));
            p.setNome(mkNome(exigirTexto(item, "nome")));
            p.setDescricao(mkTexto(exigirTexto(item, "descricao")));
            p.setInicio(mkTs(exigirTexto(item, "inicio")));
            p.setTermino(mkTs(exigirTexto(item, "termino")));
            if (timestampParaMinutos(p.getTermino().getValor()) <
                timestampParaMinutos(p.getInicio().getValor())) {
                throw invalid_argument("projeto com termino anterior ao inicio");
            }
            if (!chavesJ.insert(id).second) throw invalid_argument("projeto duplicado");
            dados->projetos.push_back(make_pair(p, mkEmail(exigirTexto(item, "gestor"))));
        }

        for (const auto& item : exigirArray(*dadosVal, "quadros").comoArray()) {
            if (!item.ehObjeto()) throw invalid_argument("registro quadro invalido");
            Quadro q;
            string id = exigirTexto(item, "id");
            q.setIdentificador(mkId(id));
            q.setNome(mkNome(exigirTexto(item, "nome")));
            q.setLimite(mkLimiteInt(exigirNumero(item, "limite")));
            if (!chavesQ.insert(id).second) throw invalid_argument("quadro duplicado");
            dados->quadros.push_back(make_pair(q, mkId(exigirTexto(item, "projeto"))));
        }

        for (const auto& item : exigirArray(*dadosVal, "cartoes").comoArray()) {
            if (!item.ehObjeto()) throw invalid_argument("registro cartao invalido");
            Dados::CartaoReg c;
            string id = exigirTexto(item, "id");
            c.cartao.setIdentificador(mkId(id));
            c.cartao.setNome(mkNome(exigirTexto(item, "nome")));
            c.cartao.setDescricao(mkTexto(exigirTexto(item, "descricao")));
            c.cartao.setPrioridade(mkPrio(exigirTexto(item, "prioridade")));
            c.cartao.setEstado(mkEstado(exigirTexto(item, "estado")));
            c.cartao.setTamanho(mkTam(exigirTexto(item, "tamanho")));
            c.cartao.setEntrada(mkTs(exigirTexto(item, "entrada")));
            c.cartao.setInicio(mkTs(exigirTexto(item, "inicio")));
            c.cartao.setTermino(mkTs(exigirTexto(item, "termino")));
            long minEnt = timestampParaMinutos(c.cartao.getEntrada().getValor());
            long minIni = timestampParaMinutos(c.cartao.getInicio().getValor());
            long minFim = timestampParaMinutos(c.cartao.getTermino().getValor());
            string estStr = c.cartao.getEstado().getEstado();
            if ((estStr == "FAZENDO" && minIni < minEnt) ||
                (estStr == "FEITO" && (minIni < minEnt || minFim < minIni))) {
                throw invalid_argument("cartao com timestamps fora de ordem");
            }
            c.quadro = mkId(exigirTexto(item, "quadro"));
            c.dev    = mkEmail(exigirTexto(item, "desenvolvedor"));
            if (!chavesC.insert(id).second) throw invalid_argument("cartao duplicado");
            dados->cartoes.push_back(std::move(c));
        }

        validarIntegridadeReferencial(*dados);
        return true;
    } catch (const exception& e) {
        *erro = string("JSON invalido: ") + e.what();
        return false;
    }
}

bool lerArquivoTsvLegado(const string& conteudo, Dados* dados, string* erro) {
    istringstream in(conteudo);
    string linha;
    size_t numero = 0;
    size_t registros = 0;
    bool temFim = false;
    set<string> chavesP, chavesJ, chavesQ, chavesC;

    try {
        while (getline(in, linha)) {
            if (!linha.empty() && linha.back() == '\r') linha.pop_back();
            numero++;
            if (temFim) throw invalid_argument("conteudo apos FIM");

            vector<string> f = separarTsv(linha);
            if (numero == 1) {
                if (f.size() != 2 || f[0] != CABECALHO_TSV || f[1] != VERSAO_TSV) {
                    throw invalid_argument("cabecalho invalido");
                }
                continue;
            }
            const string& tipo = f[0];
            if (tipo == "P" && f.size() == 5) {
                Dados::PessoaReg pr;
                pr.pessoa.setEmail(mkEmail(f[1]));
                pr.pessoa.setNome(mkNome(f[2]));
                pr.pessoa.setSenha(mkSenha(f[3]));
                pr.pessoa.setPapel(mkPapel(f[4]));
                if (!chavesP.insert(f[1]).second) throw invalid_argument("pessoa duplicada");
                dados->pessoas.push_back(std::move(pr));
                registros++;
            } else if (tipo == "J" && f.size() == 7) {
                Projeto p;
                p.setIdentificador(mkId(f[1]));
                p.setNome(mkNome(f[2]));
                p.setDescricao(mkTexto(f[3]));
                p.setInicio(mkTs(f[4]));
                p.setTermino(mkTs(f[5]));
                if (timestampParaMinutos(p.getTermino().getValor()) <
                    timestampParaMinutos(p.getInicio().getValor())) {
                    throw invalid_argument("projeto com termino anterior ao inicio");
                }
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
                Dados::CartaoReg c;
                c.cartao.setIdentificador(mkId(f[1]));
                c.cartao.setNome(mkNome(f[2]));
                c.cartao.setDescricao(mkTexto(f[3]));
                c.cartao.setPrioridade(mkPrio(f[4]));
                c.cartao.setEstado(mkEstado(f[5]));
                c.cartao.setTamanho(mkTam(f[6]));
                c.cartao.setEntrada(mkTs(f[7]));
                c.cartao.setInicio(mkTs(f[8]));
                c.cartao.setTermino(mkTs(f[9]));
                long minEnt = timestampParaMinutos(c.cartao.getEntrada().getValor());
                long minIni = timestampParaMinutos(c.cartao.getInicio().getValor());
                long minFim = timestampParaMinutos(c.cartao.getTermino().getValor());
                string estStr = c.cartao.getEstado().getEstado();
                if ((estStr == "FAZENDO" && minIni < minEnt) ||
                    (estStr == "FEITO" && (minIni < minEnt || minFim < minIni))) {
                    throw invalid_argument("cartao com timestamps fora de ordem");
                }
                c.quadro = mkId(f[10]);
                c.dev    = mkEmail(f[11]);
                if (!chavesC.insert(f[1]).second) throw invalid_argument("cartao duplicado");
                dados->cartoes.push_back(std::move(c));
                registros++;
            } else if (tipo == "FIM" && f.size() == 2) {
                if (f[1] != to_string(registros)) throw invalid_argument("contagem de registros");
                temFim = true;
            } else {
                throw invalid_argument("registro desconhecido ou incompleto");
            }
        }
        if (numero == 0 || !temFim) throw invalid_argument("arquivo truncado (sem FIM)");
        validarIntegridadeReferencial(*dados);
        return true;
    } catch (const exception& e) {
        *erro = "linha " + to_string(numero) + ": " + e.what();
        return false;
    }
}

bool lerArquivoAuto(const string& path, Dados* dados, string* erro) {
    ifstream in(path, ios::binary);
    if (!in) {
        *erro = "nao foi possivel abrir " + path;
        return false;
    }
    ostringstream buffer;
    buffer << in.rdbuf();
    string conteudo = buffer.str();

    // Detecta formato automaticamente (JSON v2 comeca com '{')
    size_t ini = 0;
    while (ini < conteudo.size() &&
           (conteudo[ini] == ' ' || conteudo[ini] == '\t' ||
            conteudo[ini] == '\r' || conteudo[ini] == '\n')) {
        ++ini;
    }
    if (ini < conteudo.size() && conteudo[ini] == '{') {
        return lerArquivoJson(conteudo, dados, erro);
    }
    return lerArquivoTsvLegado(conteudo, dados, erro);
}

bool escreverAtomico0600(const string& path, const string& conteudo, string* erro) {
#if defined(__unix__) || defined(__APPLE__)
    int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        *erro = "Nao foi possivel criar " + path;
        return false;
    }
    const char* ptr = conteudo.data();
    size_t restante = conteudo.size();
    while (restante > 0) {
        ssize_t escritos = write(fd, ptr, restante);
        if (escritos <= 0) {
            close(fd);
            *erro = "Falha ao gravar " + path;
            return false;
        }
        ptr += escritos;
        restante -= static_cast<size_t>(escritos);
    }
    fsync(fd);
    if (close(fd) != 0) {
        *erro = "Falha ao fechar " + path;
        return false;
    }
    return true;
#else
    ofstream out(path, ios::binary | ios::trunc);
    if (!out) {
        *erro = "Nao foi possivel criar " + path;
        return false;
    }
    out.write(conteudo.data(), static_cast<streamsize>(conteudo.size()));
    out.flush();
    if (!out) {
        *erro = "Falha ao gravar " + path;
        return false;
    }
    return true;
#endif
}

} // namespace

// ===========================================================================
// Persistencia
// ===========================================================================

Persistencia::Persistencia(const string& caminho, ContainerPessoas* cp,
                           ContainerProjetos* cj, ContainerQuadros* cq,
                           ContainerCartoes* cc)
    : caminho(caminho), cntrPessoas(cp), cntrProjetos(cj),
      cntrQuadros(cq), cntrCartoes(cc), carregando(false) {}

string Persistencia::getCaminho() const { return caminho; }
string Persistencia::ultimoErro() const { return erro; }

string Persistencia::obterOuGerarHash(const Pessoa& p) {
    string email = p.getEmail().getEmail();
    string existente = cntrPessoas->obterHash(p.getEmail());
    if (seguranca::ehHashSenha(existente)) {
        return existente;
    }
    string senhaAtual = p.getSenha().getSenha();
    auto it = cacheHashes_.find(email);
    if (it != cacheHashes_.end() && it->second.first == senhaAtual) {
        return it->second.second;
    }
    string novoHash = seguranca::gerarHashSenha(senhaAtual);
    cacheHashes_[email] = make_pair(senhaAtual, novoHash);
    return novoHash;
}

Persistencia::Resultado Persistencia::carregar() {
    namespace fs = std::filesystem;
    erro.clear();
    const string bak = caminho + ".bak";
    error_code ec;

    Dados dados;
    bool aplicado = false;
    Resultado resultado = Resultado::ARQUIVO_NOVO;

    bool existePrincipal = fs::exists(caminho, ec);
    if (existePrincipal) {
        if (lerArquivoAuto(caminho, &dados, &erro)) {
            aplicado  = true;
            resultado = Resultado::CARREGADO;
        } else {
            error_code ecRen;
            fs::rename(caminho, caminho + ".corrompido", ecRen);
            if (auditLog) auditLog->registrar("ARQUIVO_CORROMPIDO", caminho, erro);
        }
    }
    if (!aplicado && fs::exists(bak, ec)) {
        Dados dadosBak;
        string erroBak;
        if (lerArquivoAuto(bak, &dadosBak, &erroBak)) {
            dados     = std::move(dadosBak);
            aplicado  = true;
            resultado = Resultado::RECUPERADO_BACKUP;
            if (auditLog) auditLog->registrar("RECUPERADO_BACKUP", bak, "backup restaurado");
        } else if (erro.empty()) {
            erro = erroBak;
        }
    }
    if (!aplicado) {
        return existePrincipal ? Resultado::CORROMPIDO : Resultado::ARQUIVO_NOVO;
    }

    carregando = true;
    for (const auto& pr : dados.pessoas) {
        if (seguranca::ehHashSenha(pr.senhaHash)) {
            cntrPessoas->incluirComHash(pr.pessoa, pr.senhaHash);
        } else {
            cntrPessoas->incluir(pr.pessoa);
        }
    }
    for (const auto& par : dados.projetos) cntrProjetos->incluir(par.first, par.second);
    for (const auto& par : dados.quadros)  cntrQuadros->incluir(par.first, par.second);
    for (const auto& c : dados.cartoes)    cntrCartoes->incluir(c.cartao, c.quadro, c.dev);
    carregando = false;

    if (resultado == Resultado::RECUPERADO_BACKUP) {
        string erroAntes = erro;
        if (!salvar() && erro.empty()) {
            erro = erroAntes;
        }
    }
    if (auditLog) {
        auditLog->registrar("DADOS_CARREGADOS", caminho,
                            "pessoas=" + to_string(dados.pessoas.size()) +
                            ",projetos=" + to_string(dados.projetos.size()) +
                            ",quadros=" + to_string(dados.quadros.size()) +
                            ",cartoes=" + to_string(dados.cartoes.size()));
    }
    return resultado;
}

bool Persistencia::salvar() {
    namespace fs = std::filesystem;
    erro.clear();
    const string tmp = caminho + ".tmp";

    json::Value dadosObj = json::Value::objeto();
    json::Value arrPessoas = json::Value::array();
    json::Value arrProjetos = json::Value::array();
    json::Value arrQuadros = json::Value::array();
    json::Value arrCartoes = json::Value::array();

    for (const Email& e : cntrPessoas->listar()) {
        Pessoa p;
        p.setEmail(e);
        if (!cntrPessoas->pesquisar(&p)) continue;
        json::Value obj = json::Value::objeto();
        obj.set("email", json::Value(p.getEmail().getEmail()));
        obj.set("nome", json::Value(p.getNome().getNome()));
        obj.set("senhaHash", json::Value(obterOuGerarHash(p)));
        obj.set("papel", json::Value(p.getPapel().getPapel()));
        arrPessoas.push(std::move(obj));
    }

    for (const Identificador& id : cntrProjetos->listar()) {
        Projeto p;
        p.setIdentificador(id);
        Email gestor;
        if (!cntrProjetos->pesquisar(&p) || !cntrProjetos->pesquisarGestor(id, &gestor)) {
            erro = "Projeto inconsistente: " + id.getValor();
            return false;
        }
        json::Value obj = json::Value::objeto();
        obj.set("id", json::Value(p.getIdentificador().getValor()));
        obj.set("nome", json::Value(p.getNome().getNome()));
        obj.set("descricao", json::Value(p.getDescricao().getValor()));
        obj.set("inicio", json::Value(p.getInicio().getValor()));
        obj.set("termino", json::Value(p.getTermino().getValor()));
        obj.set("gestor", json::Value(gestor.getEmail()));
        arrProjetos.push(std::move(obj));
    }

    for (const Identificador& id : cntrQuadros->listar()) {
        Quadro q;
        q.setIdentificador(id);
        Identificador projeto;
        if (!cntrQuadros->pesquisar(&q) || !cntrQuadros->pesquisarProjeto(id, &projeto)) {
            erro = "Quadro inconsistente: " + id.getValor();
            return false;
        }
        json::Value obj = json::Value::objeto();
        obj.set("id", json::Value(q.getIdentificador().getValor()));
        obj.set("nome", json::Value(q.getNome().getNome()));
        obj.set("limite", json::Value(q.getLimite().getLimite()));
        obj.set("projeto", json::Value(projeto.getValor()));
        arrQuadros.push(std::move(obj));
    }

    for (const Identificador& id : cntrCartoes->listar()) {
        CartaoDeAtividade c;
        c.setIdentificador(id);
        Identificador quadro;
        Email dev;
        if (!cntrCartoes->pesquisar(&c) || !cntrCartoes->pesquisarQuadro(id, &quadro) ||
            !cntrCartoes->pesquisarDesenvolvedor(id, &dev)) {
            erro = "Cartao inconsistente: " + id.getValor();
            return false;
        }
        json::Value obj = json::Value::objeto();
        obj.set("id", json::Value(c.getIdentificador().getValor()));
        obj.set("nome", json::Value(c.getNome().getNome()));
        obj.set("descricao", json::Value(c.getDescricao().getValor()));
        obj.set("prioridade", json::Value(c.getPrioridade().getPrioridade()));
        obj.set("estado", json::Value(c.getEstado().getEstado()));
        obj.set("tamanho", json::Value(c.getTamanho().getTamanho()));
        obj.set("entrada", json::Value(c.getEntrada().getValor()));
        obj.set("inicio", json::Value(c.getInicio().getValor()));
        obj.set("termino", json::Value(c.getTermino().getValor()));
        obj.set("quadro", json::Value(quadro.getValor()));
        obj.set("desenvolvedor", json::Value(dev.getEmail()));
        arrCartoes.push(std::move(obj));
    }

    dadosObj.set("pessoas", std::move(arrPessoas));
    dadosObj.set("projetos", std::move(arrProjetos));
    dadosObj.set("quadros", std::move(arrQuadros));
    dadosObj.set("cartoes", std::move(arrCartoes));

    string checksum = seguranca::sha256Hex(dadosObj.dump(0));
    string atualizadoEm;
    try {
        atualizadoEm = timestampAgora();
    } catch (const exception&) {
        atualizadoEm = "01-JAN-2000-00:00";
    }

    json::Value raiz = json::Value::objeto();
    raiz.set("schemaVersion", json::Value(SCHEMA_JSON));
    raiz.set("updatedAt", json::Value(atualizadoEm));
    raiz.set("checksum", json::Value(checksum));
    raiz.set("dados", std::move(dadosObj));

    string payload = raiz.dump(2) + "\n";

    error_code ecTmp;
    if (!escreverAtomico0600(tmp, payload, &erro)) {
        fs::remove(tmp, ecTmp);
        return false;
    }

    error_code ec;
    if (fs::exists(caminho, ec)) {
        const string bak = caminho + ".bak";
        error_code ecBak;
        fs::copy_file(caminho, bak, fs::copy_options::overwrite_existing, ecBak);
        if (!ecBak) {
            error_code ecPerm;
            fs::permissions(bak, fs::perms::owner_read | fs::perms::owner_write,
                            fs::perm_options::replace, ecPerm);
        }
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
        if (!carregando) {
            if (!salvar() && callbackErro) {
                callbackErro(erro);
            }
        }
    };
    cntrPessoas->setObservador(observador);
    cntrProjetos->setObservador(observador);
    cntrQuadros->setObservador(observador);
    cntrCartoes->setObservador(observador);
}

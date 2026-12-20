/**
 * @file servicos_usuarios.cpp
 * @brief Implementacao thread-safe de ContainerPessoas, CntrServicosAutenticacao e CntrServicosPessoas
 *
 * Senhas sao protegidas com PBKDF2-HMAC-SHA256 + salt aleatorio de 16 bytes e
 * verificadas em tempo constante.
 */

#include "servicos/servicos_usuarios.h"
#include "servicos/seguranca.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_cartoes.h"

using namespace std;

// ===========================================================================
// ContainerPessoas
// ===========================================================================

bool ContainerPessoas::incluir(const Pessoa& pessoa) {
    string chave = pessoa.getEmail().getEmail();
    {
        lock_guard<recursive_mutex> lock(mtx);
        if (dados.count(chave)) return false;
        dados[chave] = pessoa;
        if (!pessoa.getSenha().getSenha().empty()) {
            hashesSenha[chave] = seguranca::gerarHashSenha(pessoa.getSenha().getSenha());
        }
    }
    notificar();
    return true;
}

bool ContainerPessoas::incluirComHash(const Pessoa& pessoa, const string& hashSenha) {
    string chave = pessoa.getEmail().getEmail();
    {
        lock_guard<recursive_mutex> lock(mtx);
        if (dados.count(chave)) return false;
        dados[chave] = pessoa;
        if (seguranca::ehHashSenha(hashSenha)) {
            hashesSenha[chave] = hashSenha;
        } else if (!pessoa.getSenha().getSenha().empty()) {
            hashesSenha[chave] = seguranca::gerarHashSenha(pessoa.getSenha().getSenha());
        }
    }
    notificar();
    return true;
}

string ContainerPessoas::obterHash(const Email& email) const {
    lock_guard<recursive_mutex> lock(mtx);
    auto it = hashesSenha.find(email.getEmail());
    return (it == hashesSenha.end()) ? "" : it->second;
}

bool ContainerPessoas::pesquisar(Pessoa* pessoa) const {
    if (!pessoa) return false;
    lock_guard<recursive_mutex> lock(mtx);
    string chave = pessoa->getEmail().getEmail();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    *pessoa = it->second;
    return true;
}

bool ContainerPessoas::atualizar(const Pessoa& pessoa) {
    string chave = pessoa.getEmail().getEmail();
    {
        lock_guard<recursive_mutex> lock(mtx);
        auto it = dados.find(chave);
        if (it == dados.end()) return false;
        bool senhaMudou = (it->second.getSenha().getSenha() != pessoa.getSenha().getSenha());
        it->second = pessoa;
        if (senhaMudou && !pessoa.getSenha().getSenha().empty()) {
            hashesSenha[chave] = seguranca::gerarHashSenha(pessoa.getSenha().getSenha());
        }
    }
    notificar();
    return true;
}

bool ContainerPessoas::remover(const Email& email) {
    {
        lock_guard<recursive_mutex> lock(mtx);
        auto it = dados.find(email.getEmail());
        if (it == dados.end()) return false;
        dados.erase(it);
        hashesSenha.erase(email.getEmail());
    }
    notificar();
    return true;
}

bool ContainerPessoas::existe(const Email& email) const {
    lock_guard<recursive_mutex> lock(mtx);
    return dados.count(email.getEmail()) > 0;
}

list<Email> ContainerPessoas::listar() const {
    lock_guard<recursive_mutex> lock(mtx);
    list<Email> resultado;
    for (const auto& par : dados) {
        resultado.push_back(par.second.getEmail());
    }
    return resultado;
}

// ===========================================================================
// CntrServicosAutenticacao
// ===========================================================================

CntrServicosAutenticacao::CntrServicosAutenticacao(ContainerPessoas* cp)
    : cntrPessoas(cp) {}

bool CntrServicosAutenticacao::autenticar(const Email& email,
                                           const Senha& senha,
                                           Papel* papel) {
    if (!cntrPessoas || !papel) return false;
    Pessoa p;
    p.setEmail(email);
    if (!cntrPessoas->pesquisar(&p)) {
        if (auditLog) auditLog->registrar("LOGIN_FALHA", email.getEmail(), "usuario_nao_encontrado");
        return false;
    }

    string hash = cntrPessoas->obterHash(email);
    bool valido = seguranca::ehHashSenha(hash)
        ? seguranca::verificarHashSenha(senha.getSenha(), hash)
        : seguranca::compararTempoConstante(p.getSenha().getSenha(), senha.getSenha());

    if (!valido) {
        if (auditLog) auditLog->registrar("LOGIN_FALHA", email.getEmail(), "senha_incorreta");
        return false;
    }

    *papel = p.getPapel();
    if (auditLog) auditLog->registrar("LOGIN_OK", email.getEmail(), papel->getPapel());
    return true;
}

// ===========================================================================
// CntrServicosPessoas
// ===========================================================================

CntrServicosPessoas::CntrServicosPessoas(ContainerPessoas*  cntrPessoas,
                                          ContainerProjetos* cntrProjetos,
                                          ContainerCartoes*  cntrCartoes)
    : cntrPessoas(cntrPessoas), cntrProjetos(cntrProjetos), cntrCartoes(cntrCartoes) {}

static bool pessoaCompleta(const Pessoa& p) {
    return !p.getEmail().getEmail().empty() && !p.getNome().getNome().empty() &&
           !p.getSenha().getSenha().empty() && !p.getPapel().getPapel().empty();
}

bool CntrServicosPessoas::criar(const Pessoa& pessoa) {
    if (!pessoaCompleta(pessoa)) return false;
    return cntrPessoas->incluir(pessoa);
}

bool CntrServicosPessoas::ler(Pessoa* pessoa) {
    if (!pessoa) return false;
    return cntrPessoas->pesquisar(pessoa);
}

bool CntrServicosPessoas::atualizar(const Pessoa& pessoa) {
    if (!pessoaCompleta(pessoa)) return false;
    Pessoa atual;
    atual.setEmail(pessoa.getEmail());
    if (!cntrPessoas->pesquisar(&atual)) return false;
    if (atual.getPapel().getPapel() != pessoa.getPapel().getPapel()) return false;
    return cntrPessoas->atualizar(pessoa);
}

bool CntrServicosPessoas::atualizarPapel(const Email& solicitante, const Email& alvo,
                                         const Papel& papel) {
    if (papel.getPapel().empty()) return false;
    Pessoa quem;
    quem.setEmail(solicitante);
    if (!cntrPessoas->pesquisar(&quem)) return false;
    if (quem.getPapel().getPapel() != "GESTOR") return false;

    Pessoa p;
    p.setEmail(alvo);
    if (!cntrPessoas->pesquisar(&p)) return false;
    if (p.getPapel().getPapel() == papel.getPapel()) return true;

    if (cntrProjetos->gestorTemProjetos(alvo)) return false;
    if (cntrCartoes->desenvolvedorTemCartoes(alvo)) return false;

    p.setPapel(papel);
    return cntrPessoas->atualizar(p);
}

bool CntrServicosPessoas::excluir(const Email& email) {
    if (!cntrPessoas->existe(email)) return false;
    if (cntrProjetos->gestorTemProjetos(email)) return false;
    if (cntrCartoes->desenvolvedorTemCartoes(email)) return false;
    return cntrPessoas->remover(email);
}

bool CntrServicosPessoas::listar(list<Email>* lista) {
    if (!lista) return false;
    *lista = cntrPessoas->listar();
    return true;
}

/**
 * @file servicos_usuarios.cpp
 * @brief Implementacao de ContainerPessoas, CntrServicosAutenticacao e CntrServicosPessoas
 */

#include "servicos/servicos_usuarios.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_cartoes.h"

using namespace std;

// ===========================================================================
// ContainerPessoas
// ===========================================================================

bool ContainerPessoas::incluir(const Pessoa& pessoa) {
    string chave = pessoa.getEmail().getEmail();
    if (dados.count(chave)) return false;
    dados[chave] = pessoa;
    notificar();
    return true;
}

bool ContainerPessoas::pesquisar(Pessoa* pessoa) const {
    string chave = pessoa->getEmail().getEmail();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    *pessoa = it->second;
    return true;
}

bool ContainerPessoas::atualizar(const Pessoa& pessoa) {
    string chave = pessoa.getEmail().getEmail();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    it->second = pessoa;  // substitui todo o objeto; email (chave) nao muda
    notificar();
    return true;
}

bool ContainerPessoas::remover(const Email& email) {
    auto it = dados.find(email.getEmail());
    if (it == dados.end()) return false;
    dados.erase(it);
    notificar();
    return true;
}

bool ContainerPessoas::existe(const Email& email) const {
    return dados.count(email.getEmail()) > 0;
}

list<Email> ContainerPessoas::listar() const {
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
    Pessoa p;
    p.setEmail(email);
    if (!cntrPessoas->pesquisar(&p)) return false;
    if (p.getSenha().getSenha() != senha.getSenha()) return false;
    *papel = p.getPapel();
    return true;
}

// ===========================================================================
// CntrServicosPessoas
// ===========================================================================

CntrServicosPessoas::CntrServicosPessoas(ContainerPessoas*  cntrPessoas,
                                          ContainerProjetos* cntrProjetos,
                                          ContainerCartoes*  cntrCartoes)
    : cntrPessoas(cntrPessoas), cntrProjetos(cntrProjetos), cntrCartoes(cntrCartoes) {}

// Uma pessoa so e valida se nome, senha e papel foram preenchidos (os setters dos
// dominios ja garantem o formato; aqui se evita o valor vazio padrao).
static bool pessoaCompleta(const Pessoa& p) {
    return !p.getEmail().getEmail().empty() && !p.getNome().getNome().empty() &&
           !p.getSenha().getSenha().empty() && !p.getPapel().getPapel().empty();
}

bool CntrServicosPessoas::criar(const Pessoa& pessoa) {
    if (!pessoaCompleta(pessoa)) return false;
    return cntrPessoas->incluir(pessoa);
}

bool CntrServicosPessoas::ler(Pessoa* pessoa) {
    return cntrPessoas->pesquisar(pessoa);
}

bool CntrServicosPessoas::atualizar(const Pessoa& pessoa) {
    if (!pessoaCompleta(pessoa)) return false;
    // O papel nao muda por aqui: impede que qualquer usuario se promova a GESTOR
    // (ou rebaixe quem tem vinculos). Troca de papel: atualizarPapel().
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

    // Trocar o papel de quem ja tem vinculos deixaria projetos/cartoes inconsistentes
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
    *lista = cntrPessoas->listar();
    return true;
}

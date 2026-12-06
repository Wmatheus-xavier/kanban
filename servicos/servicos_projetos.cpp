/**
 * @file servicos_projetos.cpp
 * @brief Implementacao de ContainerProjetos e CntrServicosProjetos
 */

#include "servicos/servicos_projetos.h"
#include "servicos/servicos_usuarios.h"
#include "servicos/servicos_quadros.h"
#include "utilitarios/utilitarios.h"

using namespace std;

// ---------------------------------------------------------------------------
// ContainerProjetos
// ---------------------------------------------------------------------------

bool ContainerProjetos::incluir(const Projeto& projeto, const Email& gestor) {
    string chave = projeto.getIdentificador().getValor();
    if (dados.count(chave)) return false;
    dados[chave]   = projeto;
    gestores[chave] = gestor.getEmail();
    notificar();
    return true;
}

bool ContainerProjetos::pesquisar(Projeto* projeto) const {
    string chave = projeto->getIdentificador().getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    *projeto = it->second;
    return true;
}

bool ContainerProjetos::pesquisarGestor(const Identificador& identificador, Email* gestor) const {
    auto it = gestores.find(identificador.getValor());
    if (it == gestores.end()) return false;
    Email e;
    e.setEmail(it->second);
    *gestor = e;
    return true;
}

bool ContainerProjetos::atualizar(const Projeto& projeto) {
    string chave = projeto.getIdentificador().getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    it->second = projeto;
    notificar();
    return true;
}

bool ContainerProjetos::remover(const Identificador& identificador) {
    string chave = identificador.getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    dados.erase(it);
    gestores.erase(chave);
    notificar();
    return true;
}

bool ContainerProjetos::existe(const Identificador& identificador) const {
    return dados.count(identificador.getValor()) > 0;
}

list<Identificador> ContainerProjetos::listar() const {
    list<Identificador> resultado;
    for (auto& par : dados) {
        resultado.push_back(par.second.getIdentificador());
    }
    return resultado;
}

bool ContainerProjetos::gestorTemProjetos(const Email& email) const {
    for (auto& par : gestores) {
        if (par.second == email.getEmail()) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// CntrServicosProjetos
// ---------------------------------------------------------------------------

CntrServicosProjetos::CntrServicosProjetos(ContainerProjetos* cntrProjetos,
                                            ContainerPessoas*  cntrPessoas,
                                            ContainerQuadros*  cntrQuadros)
    : cntrProjetos(cntrProjetos), cntrPessoas(cntrPessoas), cntrQuadros(cntrQuadros) {}

// Projeto valido: todos os campos preenchidos e termino nao anterior ao inicio.
static bool projetoValido(const Projeto& p) {
    if (p.getIdentificador().getValor().empty() || p.getNome().getNome().empty() ||
        p.getDescricao().getValor().empty() || p.getInicio().getValor().empty() ||
        p.getTermino().getValor().empty()) {
        return false;
    }
    return timestampParaMinutos(p.getTermino().getValor()) >=
           timestampParaMinutos(p.getInicio().getValor());
}

bool CntrServicosProjetos::criar(const Projeto& projeto, const Email& gestor) {
    if (!projetoValido(projeto)) return false;
    // Gestor deve existir e ter papel GESTOR
    Pessoa g;
    g.setEmail(gestor);
    if (!cntrPessoas->pesquisar(&g)) return false;
    if (g.getPapel().getPapel() != "GESTOR") return false;
    return cntrProjetos->incluir(projeto, gestor);
}

bool CntrServicosProjetos::ler(Projeto* projeto) {
    return cntrProjetos->pesquisar(projeto);
}

bool CntrServicosProjetos::atualizar(const Projeto& projeto) {
    if (!cntrProjetos->existe(projeto.getIdentificador())) return false;
    if (!projetoValido(projeto)) return false;
    return cntrProjetos->atualizar(projeto);
}

bool CntrServicosProjetos::excluir(const Identificador& identificador) {
    if (!cntrProjetos->existe(identificador)) return false;
    // Nao pode excluir se tiver quadros
    if (cntrQuadros->projetoTemQuadros(identificador)) return false;
    return cntrProjetos->remover(identificador);
}

bool CntrServicosProjetos::listar(list<Identificador>* lista) {
    *lista = cntrProjetos->listar();
    return true;
}

bool CntrServicosProjetos::lerGestor(const Identificador& projeto, Email* gestor) {
    return cntrProjetos->pesquisarGestor(projeto, gestor);
}

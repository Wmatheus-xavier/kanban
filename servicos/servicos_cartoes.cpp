/**
 * @file servicos_cartoes.cpp
 * @brief Implementacao de ContainerCartoes e CntrServicosCartaoDeAtividade
 */

#include "servicos/servicos_cartoes.h"
#include <stdexcept>
#include "servicos/servicos_quadros.h"
#include "servicos/servicos_usuarios.h"
#include "utilitarios/utilitarios.h"

using namespace std;

// ---------------------------------------------------------------------------
// ContainerCartoes
// ---------------------------------------------------------------------------

bool ContainerCartoes::incluir(const CartaoDeAtividade& cartao, const Identificador& quadro,
                                const Email& desenvolvedor) {
    string chave = cartao.getIdentificador().getValor();
    if (dados.count(chave)) return false;
    dados[chave]           = cartao;
    quadros[chave]         = quadro.getValor();
    desenvolvedores[chave] = desenvolvedor.getEmail();
    notificar();
    return true;
}

bool ContainerCartoes::pesquisar(CartaoDeAtividade* cartao) const {
    string chave = cartao->getIdentificador().getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    *cartao = it->second;
    return true;
}

bool ContainerCartoes::pesquisarQuadro(const Identificador& cartao, Identificador* quadro) const {
    auto it = quadros.find(cartao.getValor());
    if (it == quadros.end()) return false;
    Identificador id;
    id.setValor(it->second);
    *quadro = id;
    return true;
}

bool ContainerCartoes::pesquisarDesenvolvedor(const Identificador& cartao,
                                              Email* desenvolvedor) const {
    auto it = desenvolvedores.find(cartao.getValor());
    if (it == desenvolvedores.end()) return false;
    Email e;
    e.setEmail(it->second);
    *desenvolvedor = e;
    return true;
}

bool ContainerCartoes::atualizar(const CartaoDeAtividade& cartao) {
    string chave = cartao.getIdentificador().getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    // Preservar estado, entrada, inicio, termino e relacoes
    CartaoDeAtividade preservado = it->second;
    preservado.setNome(cartao.getNome());
    preservado.setDescricao(cartao.getDescricao());
    preservado.setPrioridade(cartao.getPrioridade());
    preservado.setTamanho(cartao.getTamanho());
    it->second = preservado;
    notificar();
    return true;
}

bool ContainerCartoes::atualizarCompleto(const CartaoDeAtividade& cartao) {
    string chave = cartao.getIdentificador().getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    // Substitui o objeto inteiro; as relacoes ficam nos mapas separados e nao sao tocadas
    it->second = cartao;
    notificar();
    return true;
}

bool ContainerCartoes::remover(const Identificador& identificador) {
    string chave = identificador.getValor();
    auto it = dados.find(chave);
    if (it == dados.end()) return false;
    dados.erase(it);
    quadros.erase(chave);
    desenvolvedores.erase(chave);
    notificar();
    return true;
}

bool ContainerCartoes::existe(const Identificador& identificador) const {
    return dados.count(identificador.getValor()) > 0;
}

list<Identificador> ContainerCartoes::listar() const {
    list<Identificador> resultado;
    for (auto& par : dados) {
        resultado.push_back(par.second.getIdentificador());
    }
    return resultado;
}

list<CartaoDeAtividade> ContainerCartoes::listarPorQuadro(const Identificador& quadro) const {
    list<CartaoDeAtividade> resultado;
    for (auto& par : quadros) {
        if (par.second == quadro.getValor()) {
            auto it = dados.find(par.first);
            if (it != dados.end()) {
                resultado.push_back(it->second);
            }
        }
    }
    return resultado;
}

list<CartaoDeAtividade> ContainerCartoes::listarPorDesenvolvedor(const Email& email) const {
    list<CartaoDeAtividade> resultado;
    for (auto& par : desenvolvedores) {
        if (par.second == email.getEmail()) {
            auto it = dados.find(par.first);
            if (it != dados.end()) {
                resultado.push_back(it->second);
            }
        }
    }
    return resultado;
}

bool ContainerCartoes::quadroTemCartoes(const Identificador& quadro) const {
    for (auto& par : quadros) {
        if (par.second == quadro.getValor()) return true;
    }
    return false;
}

bool ContainerCartoes::desenvolvedorTemCartoes(const Email& email) const {
    for (auto& par : desenvolvedores) {
        if (par.second == email.getEmail()) return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// CntrServicosCartaoDeAtividade
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Auxiliares internos
// ---------------------------------------------------------------------------

/// Verifica se os campos editaveis do cartao foram preenchidos (nao vazios).
static bool dadosCartaoCompletos(const CartaoDeAtividade& c) {
    return !c.getIdentificador().getValor().empty() && !c.getNome().getNome().empty() &&
           !c.getDescricao().getValor().empty() &&
           !c.getPrioridade().getPrioridade().empty() &&
           !c.getTamanho().getTamanho().empty();
}

/// Converte um Timestamp em minutos; false se vazio ou malformado.
static bool paraMinutos(const Timestamp& t, long* minutos) {
    try {
        *minutos = timestampParaMinutos(t.getValor());
        return true;
    } catch (const invalid_argument&) {
        return false;
    }
}

/// Posicao da prioridade na ordenacao (ALTA primeiro).
static int ordemPrioridade(const CartaoDeAtividade& c) {
    const string p = c.getPrioridade().getPrioridade();
    if (p == "ALTA")  return 0;
    if (p == "MEDIA") return 1;
    return 2;
}

/// Ordena por prioridade, entrada (mais antiga primeiro) e identificador.
static void ordenarCartoes(list<CartaoDeAtividade>* lista) {
    lista->sort([](const CartaoDeAtividade& a, const CartaoDeAtividade& b) {
        int pa = ordemPrioridade(a);
        int pb = ordemPrioridade(b);
        if (pa != pb) return pa < pb;
        long ea = 0, eb = 0;
        paraMinutos(a.getEntrada(), &ea);
        paraMinutos(b.getEntrada(), &eb);
        if (ea != eb) return ea < eb;
        return a.getIdentificador().getValor() < b.getIdentificador().getValor();
    });
}

CntrServicosCartaoDeAtividade::CntrServicosCartaoDeAtividade(ContainerCartoes* cntrCartoes,
                                                              ContainerQuadros* cntrQuadros,
                                                              ContainerPessoas* cntrPessoas)
    : cntrCartoes(cntrCartoes), cntrQuadros(cntrQuadros), cntrPessoas(cntrPessoas) {}

bool CntrServicosCartaoDeAtividade::criar(const CartaoDeAtividade& cartao,
                                           const Identificador& quadro,
                                           const Email& desenvolvedor) {
    if (!cntrQuadros->existe(quadro)) return false;
    if (cartao.getEstado().getEstado() != "A FAZER") return false;
    if (!dadosCartaoCompletos(cartao)) return false;

    // O desenvolvedor deve existir e ter o papel DESENVOLVEDOR
    Pessoa dev;
    dev.setEmail(desenvolvedor);
    if (!cntrPessoas->pesquisar(&dev)) return false;
    if (dev.getPapel().getPapel() != "DESENVOLVEDOR") return false;

    // O servico carimba a entrada (quando nao informada) e preenche inicio/termino
    // com marcadores iguais a entrada, que sao substituidos ao mover.
    CartaoDeAtividade novo = cartao;
    try {
        if (novo.getEntrada().getValor().empty()) {
            Timestamp agora;
            agora.setValor(timestampAgora());
            novo.setEntrada(agora);
        }
        if (novo.getInicio().getValor().empty())  novo.setInicio(novo.getEntrada());
        if (novo.getTermino().getValor().empty()) novo.setTermino(novo.getEntrada());

        long minEntrada = 0, minInicio = 0, minTermino = 0;
        if (!paraMinutos(novo.getEntrada(), &minEntrada) ||
            !paraMinutos(novo.getInicio(), &minInicio) ||
            !paraMinutos(novo.getTermino(), &minTermino)) {
            return false;
        }
        if (minInicio < minEntrada || minTermino < minInicio) {
            return false;
        }
    } catch (const exception&) {
        return false;  // relogio do sistema fora da faixa aceita pelo dominio
    }
    return cntrCartoes->incluir(novo, quadro, desenvolvedor);
}

bool CntrServicosCartaoDeAtividade::ler(CartaoDeAtividade* cartao) {
    if (!cartao) return false;
    return cntrCartoes->pesquisar(cartao);
}

bool CntrServicosCartaoDeAtividade::atualizar(const CartaoDeAtividade& cartao) {
    if (!cntrCartoes->existe(cartao.getIdentificador())) return false;
    if (!dadosCartaoCompletos(cartao)) return false;
    return cntrCartoes->atualizar(cartao);
}

bool CntrServicosCartaoDeAtividade::excluir(const Identificador& identificador) {
    return cntrCartoes->remover(identificador);
}

bool CntrServicosCartaoDeAtividade::listar(list<Identificador>* lista) {
    if (!lista) return false;
    *lista = cntrCartoes->listar();
    return true;
}

bool CntrServicosCartaoDeAtividade::mover(const Identificador& cartao,
                                           const Estado& destino,
                                           const Timestamp& momento) {
    return moverComMotivo(cartao, destino, momento, nullptr);
}

bool CntrServicosCartaoDeAtividade::moverComMotivo(const Identificador& cartao,
                                                    const Estado& destino,
                                                    const Timestamp& momento,
                                                    string* motivo) {
    auto falhar = [motivo](const string& texto) {
        if (motivo) *motivo = texto;
        return false;
    };

    CartaoDeAtividade c;
    c.setIdentificador(cartao);
    if (!cntrCartoes->pesquisar(&c)) return falhar("Cartao nao encontrado.");

    string estadoAtual   = c.getEstado().getEstado();
    string estadoDestino = destino.getEstado();

    long minMomento = 0;
    if (!paraMinutos(momento, &minMomento)) return falhar("Momento invalido.");

    if (estadoAtual == "A FAZER" && estadoDestino == "FAZENDO") {
        // Verificar WIP
        Identificador idQuadro;
        if (!cntrCartoes->pesquisarQuadro(cartao, &idQuadro)) {
            return falhar("Quadro do cartao nao encontrado.");
        }
        Quadro q;
        q.setIdentificador(idQuadro);
        if (!cntrQuadros->pesquisar(&q)) return falhar("Quadro do cartao nao encontrado.");

        int wip = 0;
        list<CartaoDeAtividade> lst = cntrCartoes->listarPorQuadro(idQuadro);
        for (auto& item : lst) {
            if (item.getEstado().getEstado() == "FAZENDO") wip++;
        }
        if (wip >= q.getLimite().getLimite()) {
            return falhar("Limite de cartoes em FAZENDO (WIP) atingido.");
        }

        // momento deve ser >= entrada
        long minEntrada = 0;
        if (!paraMinutos(c.getEntrada(), &minEntrada)) return falhar("Entrada do cartao invalida.");
        if (minMomento < minEntrada) return falhar("Momento anterior a entrada do cartao.");

        c.setEstado(destino);
        c.setInicio(momento);
        return cntrCartoes->atualizarCompleto(c) ? true : falhar("Falha ao gravar o cartao.");

    } else if (estadoAtual == "FAZENDO" && estadoDestino == "FEITO") {
        long minInicio = 0;
        if (!paraMinutos(c.getInicio(), &minInicio)) return falhar("Inicio do cartao invalido.");
        if (minMomento < minInicio) return falhar("Momento anterior ao inicio do cartao.");

        c.setEstado(destino);
        c.setTermino(momento);
        return cntrCartoes->atualizarCompleto(c) ? true : falhar("Falha ao gravar o cartao.");
    }

    return falhar("Movimentacao invalida: so e permitido A FAZER -> FAZENDO -> FEITO.");
}

bool CntrServicosCartaoDeAtividade::lerTempoCiclo(const Identificador& cartao, double& minutos) {
    CartaoDeAtividade c;
    c.setIdentificador(cartao);
    if (!cntrCartoes->pesquisar(&c)) return false;
    if (c.getEstado().getEstado() != "FEITO") return false;
    long minIni = 0, minFim = 0;
    if (!paraMinutos(c.getInicio(), &minIni) || !paraMinutos(c.getTermino(), &minFim)) {
        return false;
    }
    minutos = static_cast<double>(minFim - minIni);
    return true;
}

bool CntrServicosCartaoDeAtividade::lerTempoCicloMedio(const Identificador& quadro, double& minutos) {
    if (!cntrQuadros->existe(quadro)) return false;
    list<CartaoDeAtividade> lst = cntrCartoes->listarPorQuadro(quadro);
    double soma = 0;
    int    n    = 0;
    for (auto& c : lst) {
        if (c.getEstado().getEstado() == "FEITO") {
            long minIni = 0, minFim = 0;
            if (paraMinutos(c.getInicio(), &minIni) && paraMinutos(c.getTermino(), &minFim)) {
                soma += static_cast<double>(minFim - minIni);
                n++;
            }
        }
    }
    if (n == 0) return false;
    minutos = soma / n;
    return true;
}

bool CntrServicosCartaoDeAtividade::lerLeadTime(const Identificador& cartao, double& minutos) {
    CartaoDeAtividade c;
    c.setIdentificador(cartao);
    if (!cntrCartoes->pesquisar(&c)) return false;
    if (c.getEstado().getEstado() != "FEITO") return false;
    long minEnt = 0, minFim = 0;
    if (!paraMinutos(c.getEntrada(), &minEnt) || !paraMinutos(c.getTermino(), &minFim)) {
        return false;
    }
    minutos = static_cast<double>(minFim - minEnt);
    return true;
}

bool CntrServicosCartaoDeAtividade::lerLeadTimeMedio(const Identificador& quadro, double& minutos) {
    if (!cntrQuadros->existe(quadro)) return false;
    list<CartaoDeAtividade> lst = cntrCartoes->listarPorQuadro(quadro);
    double soma = 0;
    int    n    = 0;
    for (auto& c : lst) {
        if (c.getEstado().getEstado() == "FEITO") {
            long minEnt = 0, minFim = 0;
            if (paraMinutos(c.getEntrada(), &minEnt) && paraMinutos(c.getTermino(), &minFim)) {
                soma += static_cast<double>(minFim - minEnt);
                n++;
            }
        }
    }
    if (n == 0) return false;
    minutos = soma / n;
    return true;
}

bool CntrServicosCartaoDeAtividade::lerWip(const Identificador& quadro, int& wip) {
    if (!cntrQuadros->existe(quadro)) return false;
    wip = 0;
    list<CartaoDeAtividade> lst = cntrCartoes->listarPorQuadro(quadro);
    for (auto& c : lst) {
        if (c.getEstado().getEstado() == "FAZENDO") wip++;
    }
    return true;
}

bool CntrServicosCartaoDeAtividade::lerQuadro(const Identificador& cartao, Identificador* quadro) {
    return cntrCartoes->pesquisarQuadro(cartao, quadro);
}

bool CntrServicosCartaoDeAtividade::lerDesenvolvedor(const Identificador& cartao,
                                                      Email* desenvolvedor) {
    return cntrCartoes->pesquisarDesenvolvedor(cartao, desenvolvedor);
}

bool CntrServicosCartaoDeAtividade::listarPorQuadro(const Identificador& quadro,
                                                     list<CartaoDeAtividade>* lista) {
    if (!cntrQuadros->existe(quadro)) return false;
    *lista = cntrCartoes->listarPorQuadro(quadro);
    ordenarCartoes(lista);
    return true;
}

bool CntrServicosCartaoDeAtividade::listarPorQuadroEEstado(const Identificador& quadro,
                                                            const Estado& estado,
                                                            list<CartaoDeAtividade>* lista) {
    if (!cntrQuadros->existe(quadro)) return false;
    list<CartaoDeAtividade> todos = cntrCartoes->listarPorQuadro(quadro);
    lista->clear();
    for (auto& c : todos) {
        if (c.getEstado().getEstado() == estado.getEstado()) lista->push_back(c);
    }
    ordenarCartoes(lista);
    return true;
}

bool CntrServicosCartaoDeAtividade::listarPorDesenvolvedor(const Email& desenvolvedor,
                                                            list<CartaoDeAtividade>* lista) {
    if (!cntrPessoas->existe(desenvolvedor)) return false;
    *lista = cntrCartoes->listarPorDesenvolvedor(desenvolvedor);
    ordenarCartoes(lista);
    return true;
}

bool CntrServicosCartaoDeAtividade::lerContagem(const Identificador& quadro, int& aFazer,
                                                 int& fazendo, int& feito) {
    if (!cntrQuadros->existe(quadro)) return false;
    aFazer = fazendo = feito = 0;
    list<CartaoDeAtividade> lst = cntrCartoes->listarPorQuadro(quadro);
    for (auto& c : lst) {
        const string e = c.getEstado().getEstado();
        if (e == "A FAZER")      aFazer++;
        else if (e == "FAZENDO") fazendo++;
        else if (e == "FEITO")   feito++;
    }
    return true;
}

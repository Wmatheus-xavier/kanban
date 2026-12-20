/**
 * @file componentes.h
 * @brief Componentes visuais reutilizaveis e validacao via dominios para a TUI
 *
 * Contem cabecalho com breadcrumb, barra de mensagens, rodape de atalhos,
 * barra WIP, renderizador de cartoes e funcoes auxiliares de validacao inline.
 */

#ifndef KANBAN_APRESENTACAO_COMPONENTES_H
#define KANBAN_APRESENTACAO_COMPONENTES_H

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <ftxui/dom/elements.hpp>
#include "apresentacao/tema.h"
#include "dominio/dominios.h"
#include "entidades/entidades.h"
#include "utilitarios/utilitarios.h"

using namespace std;

/**
 * @brief Tipo da mensagem exibida na barra de status inferior
 */
enum class TipoMensagem {
    NENHUMA, ///< Nenhuma mensagem ativa
    SUCESSO, ///< Operacao concluida (auto-oculta em 4s)
    AVISO,   ///< Aviso ao usuario (auto-oculta em 6s)
    ERRO     ///< Erro (permanece ate a proxima tecla)
};

// ---------------------------------------------------------------------------
// Validacao via Dominios (retorna string vazia se valido, ou erro pt-BR)
// ---------------------------------------------------------------------------

/**
 * @brief Valida um Identificador usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarIdentificadorCampo(const string& valor) {
    try {
        Identificador id;
        id.setValor(valor);
        return "";
    } catch (const invalid_argument&) {
        return "ID invalido. Use 3 letras e 3 numeros (ex.: ABC123).";
    }
}

/**
 * @brief Valida um Nome usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarNomeCampo(const string& valor) {
    try {
        Nome n;
        n.setNome(valor);
        return "";
    } catch (const invalid_argument&) {
        return "Nome: 1 a 15 letras, sem acentos nem numeros.";
    }
}

/**
 * @brief Valida um Texto usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarTextoCampo(const string& valor) {
    try {
        Texto t;
        t.setValor(valor);
        return "";
    } catch (const invalid_argument&) {
        return "Texto: 1 a 30 caracteres, inicie com maiuscula e termine com '.'.";
    }
}

/**
 * @brief Valida um Timestamp usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarTimestampCampo(const string& valor) {
    try {
        Timestamp ts;
        ts.setValor(valor);
        return "";
    } catch (const invalid_argument&) {
        return "Data invalida. Use DD-MES-AAAA-HH:MM (ex.: 05-MAR-2026-08:00).";
    }
}

/**
 * @brief Valida um Limite WIP (1 a 25) usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarLimiteCampo(const string& valor) {
    if (valor.empty()) {
        return "Limite deve ser de 1 a 25.";
    }
    for (char c : valor) {
        if (c < '0' || c > '9') {
            return "Limite deve ser de 1 a 25.";
        }
    }
    try {
        int n = stoi(valor);
        Limite l;
        l.setLimite(n);
        return "";
    } catch (const exception&) {
        return "Limite deve ser de 1 a 25.";
    }
}

/**
 * @brief Valida um Email usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarEmailCampo(const string& valor) {
    try {
        Email e;
        e.setEmail(valor);
        return "";
    } catch (const invalid_argument&) {
        return "E-mail: letras minusculas, numeros, ponto e hifen (ex.: ana@ex.com).";
    }
}

/**
 * @brief Valida uma Senha usando o dominio correspondente
 * @param valor Texto digitado
 * @return Mensagem de erro em pt-BR ou string vazia se valido
 */
inline string validarSenhaCampo(const string& valor) {
    try {
        Senha s;
        s.setSenha(valor);
        return "";
    } catch (const invalid_argument&) {
        return "Senha: 5 caracteres, com ao menos 1 letra e 1 numero.";
    }
}

// ---------------------------------------------------------------------------
// Componentes visuais FTXUI
// ---------------------------------------------------------------------------

/**
 * @brief Renderiza o cabecalho superior (1 linha) com breadcrumb e usuario logado
 * @param breadcrumb Texto de navegacao (ex.: "Kanban > Projetos")
 * @param email      Email do usuario logado (vazio antes do login)
 * @param papel      Papel do usuario logado (vazio antes do login)
 * @param t          Tema ativo
 * @return Elemento FTXUI do cabecalho
 */
inline ftxui::Element renderCabecalho(const string& breadcrumb,
                                      const string& email,
                                      const string& papel,
                                      const Tema& t) {
    using namespace ftxui;
    auto marca = text(" " + t.symLogo + " KANBAN ") | bold | color(t.foco) | bgcolor(t.teclaFundo);
    string trilha = breadcrumb;
    if (trilha.rfind("Kanban", 0) == 0) {
        trilha = trilha.substr(6);
    }
    auto esq = hbox({
        marca,
        text(" " + trilha) | bold | color(t.texto)
    });
    if (email.empty()) {
        return vbox({
            hbox({esq, filler()}) | bgcolor(t.superficieHeader),
            separator() | color(t.bordaSuave)
        });
    }
    auto corPapel = (papel == "GESTOR") ? t.foco : t.colFeito;
    string tagPapel = (papel == "GESTOR") ? " GESTOR " : " DEV ";
    auto dir = hbox({
        text("@" + email + " ") | color(t.textoSuave),
        text(tagPapel) | bold | color(corPapel) | bgcolor(t.teclaFundo),
        text(" ")
    });
    return vbox({
        hbox({esq, filler(), dir}) | bgcolor(t.superficieHeader),
        separator() | color(t.bordaSuave)
    });
}

/**
 * @brief Renderiza a barra de mensagem (1 linha acima do rodape)
 * @param tipo  Tipo da mensagem
 * @param texto Conteudo da mensagem
 * @param t     Tema ativo
 * @return Elemento FTXUI da barra de mensagem
 */
inline ftxui::Element renderBarraMensagem(TipoMensagem tipo,
                                          const string& texto,
                                          const Tema& t) {
    using namespace ftxui;
    if (tipo == TipoMensagem::NENHUMA || texto.empty()) {
        return text(" ");
    }
    string icone = "";
    Color cor = t.texto;
    if (tipo == TipoMensagem::SUCESSO) {
        icone = t.symOk + " ";
        cor = t.sucesso;
    } else if (tipo == TipoMensagem::AVISO) {
        icone = t.symAviso + " ";
        cor = t.aviso;
    } else if (tipo == TipoMensagem::ERRO) {
        icone = t.symErro + " ";
        cor = t.erro;
    }
    return text(" " + icone + texto) | color(cor) | bold;
}

/**
 * @brief Renderiza o rodape de atalhos (1 linha)
 * @param atalhos Texto com atalhos contextuais
 * @param t       Tema ativo
 * @return Elemento FTXUI do rodape
 */
inline ftxui::Element renderRodape(const string& atalhos, const Tema& t) {
    using namespace ftxui;
    return text(" " + atalhos) | color(t.textoSuave) | bgcolor(t.superficieHeader);
}

/**
 * @brief Renderiza o rodape com badges estilo tecla (keycaps)
 * @param itens Lista de pares {tecla, acao}
 * @param t     Tema ativo
 * @return Elemento FTXUI do rodape estilizado
 */
inline ftxui::Element renderRodapeAtalhos(const vector<pair<string, string>>& itens,
                                          const Tema& t) {
    using namespace ftxui;
    Elements els;
    els.push_back(text(" "));
    for (size_t i = 0; i < itens.size(); ++i) {
        if (i > 0) {
            els.push_back(text("  "));
        }
        els.push_back(text(" " + itens[i].first + " ") | bold | color(t.foco) | bgcolor(t.teclaFundo));
        els.push_back(text(" " + itens[i].second) | color(t.textoSuave));
    }
    els.push_back(filler());
    return hbox(std::move(els)) | bgcolor(t.superficieHeader);
}

/**
 * @brief Renderiza a barra visual de progresso de conclusao do quadro
 * @param concluidos Quantidade de cartoes em FEITO
 * @param total      Total de cartoes no quadro
 * @param t          Tema ativo
 * @return Elemento FTXUI da barra de progresso
 */
inline ftxui::Element renderBarraProgresso(int concluidos, int total, const Tema& t) {
    using namespace ftxui;
    const int largura = 10;
    int cheios = (total > 0) ? (concluidos * largura) / total : 0;
    if (cheios > largura) cheios = largura;
    int pct = (total > 0) ? (concluidos * 100) / total : 0;

    string parteCheia;
    string parteVazia;
    for (int i = 0; i < cheios; ++i) parteCheia += t.symProgCheio;
    for (int i = cheios; i < largura; ++i) parteVazia += t.symProgVazio;

    return hbox({
        text("Progresso ") | color(t.textoSuave),
        text(parteCheia) | color(t.colFeito),
        text(parteVazia) | color(t.borda),
        text(" " + to_string(concluidos) + "/" + to_string(total) + " (" + to_string(pct) + "%)") |
            color(pct == 100 && total > 0 ? t.sucesso : t.texto)
    });
}

/**
 * @brief Renderiza a barra visual de WIP (ex.: "WIP ##- 2/3")
 * @param wip    Quantidade atual em FAZENDO
 * @param limite Limite WIP configurado no quadro
 * @param t      Tema ativo
 * @return Elemento FTXUI da barra WIP
 */
inline ftxui::Element renderBarraWip(int wip, int limite, const Tema& t) {
    using namespace ftxui;
    string parteCheia;
    string parteVazia;
    int totalBlocos = (limite > 0 && limite <= 8) ? limite : 6;
    int cheios = 0;
    if (limite > 0) {
        cheios = (wip * totalBlocos + limite - 1) / limite;
        if (cheios > totalBlocos) cheios = totalBlocos;
        if (wip == 0) cheios = 0;
    }
    for (int i = 0; i < totalBlocos; ++i) {
        if (i < cheios) parteCheia += t.symWipCheio;
        else parteVazia += t.symWipVazio;
    }
    bool noLimite = (limite > 0 && wip >= limite);
    Color corBarra = noLimite ? t.aviso : t.colFazendo;
    Color corTexto = noLimite ? t.aviso : t.texto;
    return hbox({
        text("WIP ") | color(t.textoSuave),
        text(parteCheia) | color(corBarra),
        text(parteVazia) | color(t.borda),
        text(" " + to_string(wip) + "/" + to_string(limite)) | color(corTexto) | bold
    });
}

/**
 * @brief Retorna sigla de tamanho em formato badge (G, M, P)
 * @param tamanho Valor do dominio Tamanho
 * @return Badge curto
 */
inline string badgeTamanho(const string& tamanho) {
    if (tamanho == "GRANDE") return "G";
    if (tamanho == "MEDIO") return "M";
    return "P";
}

/**
 * @brief Renderiza um cartao individual dentro de uma coluna do quadro Kanban
 * @param cartao      Entidade CartaoDeAtividade
 * @param emailDev    Email do desenvolvedor responsavel
 * @param selecionado true se o cartao esta selecionado na coluna
 * @param colFocada   true se a coluna deste cartao esta com o foco
 * @param cicloMin    Tempo de ciclo em minutos (quando FEITO)
 * @param temCiclo    true se cicloMin e valido
 * @param compacto    true para terminal estreito (<100 col), omitindo extras
 * @param t           Tema ativo
 * @return Elemento FTXUI do cartao
 */
inline ftxui::Element renderCartao(const CartaoDeAtividade& cartao,
                                   const string& emailDev,
                                   bool selecionado,
                                   bool colFocada,
                                   double cicloMin,
                                   bool temCiclo,
                                   bool compacto,
                                   const Tema& t) {
    using namespace ftxui;

    string prio = cartao.getPrioridade().getPrioridade();
    string symPrio = t.symPrioBaixa;
    Color corPrio = t.prioBaixa;
    if (prio == "ALTA") {
        symPrio = t.symPrioAlta;
        corPrio = t.prioAlta;
    } else if (prio == "MEDIA") {
        symPrio = t.symPrioMedia;
        corPrio = t.prioMedia;
    }

    bool ativo = selecionado && colFocada;
    bool feito = (cartao.getEstado().getEstado() == "FEITO");
    string tam = badgeTamanho(cartao.getTamanho().getTamanho());
    string idStr = cartao.getIdentificador().getValor();
    string nomeStr = cartao.getNome().getNome();
    string descStr = cartao.getDescricao().getValor();

    // Linha 1: ID discreto + prioridade + badge de tamanho
    auto linhaMeta = hbox({
        text(idStr) | color(ativo ? t.foco : t.textoSuave) | bold,
        text(" "),
        text(symPrio + " " + prio) | color(corPrio) | bold,
        filler(),
        text(" " + tam + " ") | color(t.textoSuave) | bgcolor(t.teclaFundo)
    });

    // Linha 2: Titulo em destaque
    string titulo = truncarTexto(nomeStr, compacto ? 18 : 26, t);
    auto linhaTitulo = text(titulo) | bold | color(ativo ? t.selecionadoTexto : t.texto);

    Elements corpoLinhas = {linhaMeta, linhaTitulo};

    // Linha 3 (opcional): preview da descricao em terminais largos
    if (!compacto && !descStr.empty()) {
        string prev = truncarTexto(descStr, 28, t);
        corpoLinhas.push_back(text(prev) | color(t.textoSuave));
    }

    // Linha 4: responsavel + status/tempo de ciclo
    if (!compacto) {
        string devTxt = truncarTexto("@" + emailDev, 16, t);
        if (feito) {
            string metaCiclo = t.symOk;
            if (temCiclo) {
                long minArred = static_cast<long>(llround(cicloMin));
                metaCiclo += " " + to_string(minArred) + "m";
            }
            corpoLinhas.push_back(hbox({
                text(devTxt) | color(t.textoSuave),
                filler(),
                text(metaCiclo) | color(t.sucesso) | bold
            }));
        } else {
            corpoLinhas.push_back(hbox({
                text(devTxt) | color(t.textoSuave),
                filler(),
                text(ativo ? t.symSel : "") | color(t.foco) | bold
            }));
        }
    } else if (feito && temCiclo) {
        long minArred = static_cast<long>(llround(cicloMin));
        corpoLinhas.push_back(text(t.symOk + " " + to_string(minArred) + "m") | color(t.sucesso));
    }

    // Faixa lateral vertical na cor da prioridade (estilo cartao Jira/Linear/Trello)
    Color corFundo = ativo ? t.selecionadoFundo : t.superficieCartao;
    Color corBorda = ativo ? t.foco : t.bordaSuave;

    auto interior = hbox({
        text(t.symBarraEsq) | color(corPrio),
        text(" "),
        vbox(std::move(corpoLinhas)) | flex,
        text(" ")
    }) | bgcolor(corFundo);

    return bordaPadrao(interior, t) | color(corBorda);
}

/**
 * @brief Renderiza um campo de formulario com rotulo fixo, dica e erro inline
 * @param rotulo    Texto do rotulo (14 colunas)
 * @param campo     Elemento de entrada FTXUI
 * @param dica      Texto de dica de formato (opcional)
 * @param erroCampo Mensagem de erro inline (vazia se valido)
 * @param t         Tema ativo
 * @return Elemento FTXUI da linha de formulario
 */
inline ftxui::Element renderCampoForm(const string& rotulo,
                                      ftxui::Element campo,
                                      const string& dica,
                                      const string& erroCampo,
                                      const Tema& t) {
    using namespace ftxui;
    Elements bloco;
    bloco.push_back(hbox({
        text(rotulo) | size(WIDTH, EQUAL, 14) | color(t.texto),
        campo | flex
    }));
    if (!erroCampo.empty()) {
        bloco.push_back(text("  " + t.symErro + " " + erroCampo) | color(t.erro));
    } else if (!dica.empty()) {
        bloco.push_back(text("  " + dica) | color(t.textoSuave));
    }
    return vbox(std::move(bloco));
}

/**
 * @brief Formata minutos medios para exibicao nas metricas do quadro
 * @param valido  true se houver cartoes concluidos
 * @param minutos Valor medio em minutos
 * @param t       Tema ativo
 * @return Texto formatado (ex.: "95 min" ou "—")
 */
inline string formatarMinutos(bool valido, double minutos, const Tema& t) {
    if (!valido) return t.symTraco;
    long m = static_cast<long>(llround(minutos));
    return to_string(m) + " min";
}

#endif // KANBAN_APRESENTACAO_COMPONENTES_H

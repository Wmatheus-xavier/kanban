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
    auto esq = text(" " + breadcrumb) | bold | color(t.texto);
    if (email.empty()) {
        return hbox({esq, filler()}) | bgcolor(t.fundo);
    }
    auto corPapel = (papel == "GESTOR") ? t.foco : t.textoSuave;
    auto dir = text("@" + email + " " + t.symSep + " " + papel + " ") | color(corPapel);
    return hbox({esq, filler(), dir}) | bgcolor(t.fundo);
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
    return text(" " + atalhos) | color(t.textoSuave);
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
    string barra;
    int totalBlocos = (limite > 0 && limite <= 10) ? limite : 5;
    int cheios = 0;
    if (limite > 0) {
        cheios = (wip * totalBlocos + limite - 1) / limite;
        if (cheios > totalBlocos) cheios = totalBlocos;
        if (wip == 0) cheios = 0;
    }
    for (int i = 0; i < totalBlocos; ++i) {
        barra += (i < cheios) ? t.symWipCheio : t.symWipVazio;
    }
    string rotulo = "WIP " + barra + " " + to_string(wip) + "/" + to_string(limite);
    Color cor = (wip >= limite) ? t.aviso : t.textoSuave;
    return text(rotulo) | color(cor);
}

/**
 * @brief Retorna sigla de tamanho em formato badge ([G], [M], [P])
 * @param tamanho Valor do dominio Tamanho
 * @return Badge curto
 */
inline string badgeTamanho(const string& tamanho) {
    if (tamanho == "GRANDE") return "[G]";
    if (tamanho == "MEDIO") return "[M]";
    return "[P]";
}

/**
 * @brief Renderiza um cartao individual dentro de uma coluna do quadro Kanban
 * @param cartao      Entidade CartaoDeAtividade
 * @param emailDev    Email do desenvolvedor responsavel
 * @param selecionado true se o cartao esta selecionado na coluna
 * @param colFocada   true se a coluna deste cartao esta com o foco
 * @param cicloMin    Tempo de ciclo em minutos (quando FEITO)
 * @param temCiclo    true se cicloMin e valido
 * @param compacto    true para terminal estreito (<100 col), omitindo email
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

    string tam = badgeTamanho(cartao.getTamanho().getTamanho());
    string prefixo = (selecionado && colFocada) ? (t.symSel + " ") : "  ";

    auto linha1 = hbox({
        text(prefixo + symPrio + " " + prio) | color(corPrio) | bold,
        filler(),
        text(tam + " ") | color(t.textoSuave)
    });

    string idStr = cartao.getIdentificador().getValor();
    string nomeStr = cartao.getNome().getNome();
    string titulo = truncarTexto(idStr + " " + nomeStr, compacto ? 19 : 22, t);
    auto linha2 = text("  " + titulo) | color(t.texto);
    if (selecionado && colFocada) {
        linha2 = linha2 | bold;
    }

    Elements linhas = {linha1, linha2};

    if (!compacto) {
        string devTxt = truncarTexto("@" + emailDev, 18, t);
        if (cartao.getEstado().getEstado() == "FEITO") {
            linhas.push_back(hbox({
                text("  " + devTxt) | color(t.textoSuave),
                filler(),
                text(t.symOk + " ") | color(t.sucesso)
            }));
        } else {
            linhas.push_back(text("  " + devTxt) | color(t.textoSuave));
        }
    }

    if (cartao.getEstado().getEstado() == "FEITO" && temCiclo) {
        long minArred = static_cast<long>(llround(cicloMin));
        linhas.push_back(text("  " + t.symTempo + " ciclo " + to_string(minArred) + " min") |
                         color(t.textoSuave));
    }

    auto conteudo = vbox(std::move(linhas));
    if (selecionado && colFocada) {
        conteudo = conteudo | bgcolor(t.selecionadoFundo);
    }

    Color corBorda = (selecionado && colFocada) ? t.foco : corPrio;
    return bordaPadrao(conteudo, t) | color(corBorda);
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

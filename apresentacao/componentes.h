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

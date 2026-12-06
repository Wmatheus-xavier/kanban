/**
 * @file tema.h
 * @brief Sistema de design, paleta de cores e simbolos da TUI Kanban
 *
 * Implementa a especificacao visual definida para o sistema Kanban (truecolor
 * vs 16 cores ANSI e fallback ASCII quando o terminal nao suportar UTF-8).
 */

#ifndef KANBAN_APRESENTACAO_TEMA_H
#define KANBAN_APRESENTACAO_TEMA_H

#include <cstdlib>
#include <string>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

using namespace std;

/**
 * @brief Conjunto de tokens visuais (cores e simbolos) da interface TUI
 */
struct Tema {
    bool truecolor = false; ///< Indica suporte a cores 24-bit
    bool utf8 = true;       ///< Indica suporte a caracteres UTF-8
    bool semCor = false;    ///< Indica se NO_COLOR esta ativo

    // Cores semanticas
    ftxui::Color fundo = ftxui::Color::Default;               ///< Cor de fundo geral
    ftxui::Color texto = ftxui::Color::White;                 ///< Cor de texto padrao
    ftxui::Color textoSuave = ftxui::Color::GrayDark;         ///< Cor para dicas e textos secundarios
    ftxui::Color borda = ftxui::Color::GrayDark;              ///< Cor de bordas inativas
    ftxui::Color foco = ftxui::Color::CyanLight;              ///< Cor de destaque em foco
    ftxui::Color selecionadoFundo = ftxui::Color::Cyan;       ///< Cor de fundo de item selecionado
    ftxui::Color selecionadoTexto = ftxui::Color::Black;      ///< Cor de texto de item selecionado

    ftxui::Color prioAlta = ftxui::Color::Red;                ///< Cor para prioridade ALTA
    ftxui::Color prioMedia = ftxui::Color::Yellow;            ///< Cor para prioridade MEDIA
    ftxui::Color prioBaixa = ftxui::Color::Green;             ///< Cor para prioridade BAIXA

    ftxui::Color erro = ftxui::Color::RedLight;               ///< Cor para mensagens e campos em erro
    ftxui::Color sucesso = ftxui::Color::GreenLight;          ///< Cor para confirmacoes de sucesso
    ftxui::Color aviso = ftxui::Color::YellowLight;           ///< Cor para avisos e alerta de WIP
    ftxui::Color desabilitado = ftxui::Color::GrayDark;       ///< Cor para elementos desabilitados

    ftxui::Color colAFazer = ftxui::Color::Blue;              ///< Cor do titulo da coluna A FAZER
    ftxui::Color colFazendo = ftxui::Color::Yellow;           ///< Cor do titulo da coluna FAZENDO
    ftxui::Color colFeito = ftxui::Color::Green;              ///< Cor do titulo da coluna FEITO

    // Simbolos (UTF-8 ou fallback ASCII)
    string symOk = "✔";                                       ///< Simbolo de sucesso/concluido
    string symErro = "✖";                                     ///< Simbolo de erro
    string symAviso = "⚠";                                    ///< Simbolo de aviso
    string symSel = "›";                                      ///< Prefixo de item selecionado
    string symTempo = "⏱";                                    ///< Simbolo de tempo/ciclo
    string symReticencias = "…";                              ///< Reticencias de truncamento
    string symSetaDir = "›";                                  ///< Seta de navegacao para direita
    string symPrioAlta = "▲";                                 ///< Simbolo de prioridade ALTA
    string symPrioMedia = "●";                                ///< Simbolo de prioridade MEDIA
    string symPrioBaixa = "▼";                                ///< Simbolo de prioridade BAIXA
    string symWipCheio = "▰";                                 ///< Bloco preenchido da barra WIP
    string symWipVazio = "▱";                                 ///< Bloco vazio da barra WIP
    string symSep = "·";                                      ///< Separador de rodape
    string symTraco = "—";                                    ///< Traco para valores ausentes
};

/**
 * @brief Verifica se uma string contem outra (case-insensitive simples ASCII)
 * @param texto Texto onde buscar
 * @param sub   Subtexto esperado em minusculas
 * @return true se encontrado
 */
inline bool contemCaseInsensitive(const char* texto, const string& sub) {
    if (!texto) return false;
    string s(texto);
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s.find(sub) != string::npos;
}

/**
 * @brief Detecta se o terminal atual suporta codificacao UTF-8
 * @return true se LC_ALL, LC_CTYPE ou LANG indicar UTF-8
 */
inline bool terminalUtf8() {
    const char* vars[] = {getenv("LC_ALL"), getenv("LC_CTYPE"), getenv("LANG")};
    for (const char* v : vars) {
        if (v && v[0] != '\0') {
            return contemCaseInsensitive(v, "utf-8") || contemCaseInsensitive(v, "utf8");
        }
    }
    return false;
}

/**
 * @brief Detecta capacidades do terminal e constroi o Tema correspondente
 * @return Estrutura Tema configurada para truecolor/16 cores e UTF-8/ASCII
 */
inline Tema detectarTema() {
    Tema t;
    const char* noColor = getenv("NO_COLOR");
    t.semCor = (noColor != nullptr && noColor[0] != '\0');

    const char* colorTerm = getenv("COLORTERM");
    t.truecolor = !t.semCor &&
                  (contemCaseInsensitive(colorTerm, "truecolor") ||
                   contemCaseInsensitive(colorTerm, "24bit"));

    t.utf8 = terminalUtf8();

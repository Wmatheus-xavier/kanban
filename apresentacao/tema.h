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

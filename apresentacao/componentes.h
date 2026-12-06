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

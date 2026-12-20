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
    ftxui::Color fundo = ftxui::Color::Default;               ///< Cor de fundo geral (canvas do board)
    ftxui::Color superficieHeader = ftxui::Color::Default;    ///< Fundo da barra superior
    ftxui::Color superficieColuna = ftxui::Color::Default;    ///< Fundo de cada coluna Kanban
    ftxui::Color superficieCartao = ftxui::Color::Default;    ///< Fundo de cada cartao nao selecionado
    ftxui::Color fundoModal = ftxui::Color::Default;          ///< Fundo de modais
    ftxui::Color texto = ftxui::Color::White;                 ///< Cor de texto padrao
    ftxui::Color textoSuave = ftxui::Color::GrayDark;         ///< Cor para dicas e textos secundarios
    ftxui::Color borda = ftxui::Color::GrayDark;              ///< Cor de bordas inativas
    ftxui::Color bordaSuave = ftxui::Color::GrayDark;         ///< Cor de bordas internas discretas
    ftxui::Color foco = ftxui::Color::CyanLight;              ///< Cor de destaque em foco
    ftxui::Color selecionadoFundo = ftxui::Color::Cyan;       ///< Cor de fundo de item selecionado
    ftxui::Color selecionadoTexto = ftxui::Color::Black;      ///< Cor de texto de item selecionado
    ftxui::Color teclaFundo = ftxui::Color::Default;          ///< Fundo de keycaps no rodape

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
    string symSel = "▸";                                      ///< Prefixo de item selecionado
    string symTempo = "⏱";                                    ///< Simbolo de tempo/ciclo
    string symReticencias = "…";                              ///< Reticencias de truncamento
    string symSetaDir = "›";                                  ///< Seta de navegacao para direita
    string symPrioAlta = "▲";                                 ///< Simbolo de prioridade ALTA
    string symPrioMedia = "●";                                ///< Simbolo de prioridade MEDIA
    string symPrioBaixa = "▼";                                ///< Simbolo de prioridade BAIXA
    string symWipCheio = "▰";                                 ///< Bloco preenchido da barra WIP
    string symWipVazio = "▱";                                 ///< Bloco vazio da barra WIP
    string symProgCheio = "█";                                ///< Bloco preenchido da barra de progresso
    string symProgVazio = "░";                                ///< Bloco vazio da barra de progresso
    string symBarraEsq = "┃";                                 ///< Faixa lateral de prioridade no cartao
    string symColAFazer = "○";                                ///< Icone da coluna A FAZER
    string symColFazendo = "◐";                               ///< Icone da coluna FAZENDO
    string symColFeito = "●";                                 ///< Icone da coluna FEITO
    string symLogo = "▣";                                     ///< Icone da marca no cabecalho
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

    if (t.semCor) {
        t.fundo = ftxui::Color::Default;
        t.superficieHeader = ftxui::Color::Default;
        t.superficieColuna = ftxui::Color::Default;
        t.superficieCartao = ftxui::Color::Default;
        t.fundoModal = ftxui::Color::Default;
        t.texto = ftxui::Color::Default;
        t.textoSuave = ftxui::Color::Default;
        t.borda = ftxui::Color::Default;
        t.bordaSuave = ftxui::Color::Default;
        t.foco = ftxui::Color::Default;
        t.selecionadoFundo = ftxui::Color::Default;
        t.selecionadoTexto = ftxui::Color::Default;
        t.teclaFundo = ftxui::Color::Default;
        t.prioAlta = ftxui::Color::Default;
        t.prioMedia = ftxui::Color::Default;
        t.prioBaixa = ftxui::Color::Default;
        t.erro = ftxui::Color::Default;
        t.sucesso = ftxui::Color::Default;
        t.aviso = ftxui::Color::Default;
        t.desabilitado = ftxui::Color::Default;
        t.colAFazer = ftxui::Color::Default;
        t.colFazendo = ftxui::Color::Default;
        t.colFeito = ftxui::Color::Default;
    } else if (t.truecolor) {
        // Paleta escura com camadas de profundidade (canvas -> coluna -> cartao -> selecionado)
        t.fundo = ftxui::Color::RGB(0x13, 0x16, 0x1F);
        t.superficieHeader = ftxui::Color::RGB(0x1B, 0x20, 0x30);
        t.superficieColuna = ftxui::Color::RGB(0x17, 0x1B, 0x26);
        t.superficieCartao = ftxui::Color::RGB(0x21, 0x26, 0x36);
        t.fundoModal = ftxui::Color::RGB(0x1B, 0x20, 0x30);
        t.texto = ftxui::Color::RGB(0xE2, 0xE8, 0xF0);
        t.textoSuave = ftxui::Color::RGB(0x7B, 0x86, 0xA2);
        t.borda = ftxui::Color::RGB(0x36, 0x3E, 0x57);
        t.bordaSuave = ftxui::Color::RGB(0x28, 0x2F, 0x44);
        t.foco = ftxui::Color::RGB(0x7A, 0xA2, 0xF7);
        t.selecionadoFundo = ftxui::Color::RGB(0x2B, 0x35, 0x52);
        t.selecionadoTexto = ftxui::Color::RGB(0xF8, 0xFA, 0xFC);
        t.teclaFundo = ftxui::Color::RGB(0x28, 0x2F, 0x44);

        t.prioAlta = ftxui::Color::RGB(0xF7, 0x76, 0x8E);
        t.prioMedia = ftxui::Color::RGB(0xE0, 0xAF, 0x68);
        t.prioBaixa = ftxui::Color::RGB(0x9E, 0xCE, 0x6A);

        t.erro = ftxui::Color::RGB(0xF7, 0x76, 0x8E);
        t.sucesso = ftxui::Color::RGB(0x9E, 0xCE, 0x6A);
        t.aviso = ftxui::Color::RGB(0xFF, 0x9E, 0x64);
        t.desabilitado = ftxui::Color::RGB(0x64, 0x6E, 0x87);

        t.colAFazer = ftxui::Color::RGB(0x7A, 0xA2, 0xF7);
        t.colFazendo = ftxui::Color::RGB(0xE0, 0xAF, 0x68);
        t.colFeito = ftxui::Color::RGB(0x73, 0xDA, 0xCA);
    }

    if (!t.utf8) {
        t.symOk = "[OK]";
        t.symErro = "[X]";
        t.symAviso = "[!]";
        t.symSel = ">";
        t.symTempo = "t:";
        t.symReticencias = "...";
        t.symSetaDir = ">";
        t.symPrioAlta = "!";
        t.symPrioMedia = "=";
        t.symPrioBaixa = "-";
        t.symWipCheio = "#";
        t.symWipVazio = "-";
        t.symProgCheio = "#";
        t.symProgVazio = ".";
        t.symBarraEsq = "|";
        t.symColAFazer = "o";
        t.symColFazendo = "*";
        t.symColFeito = "+";
        t.symLogo = "#";
        t.symSep = "|";
        t.symTraco = "--";
    }

    return t;
}

/**
 * @brief Aplica decorador de borda adequado ao suporte UTF-8 (arredondada ou ASCII)
 * @param el Elemento FTXUI
 * @param t  Tema ativo
 * @return Elemento com borda aplicada
 */
inline ftxui::Element bordaPadrao(ftxui::Element el, const Tema& t) {
    if (t.utf8) {
        return el | ftxui::borderRounded;
    }
    return el | ftxui::border;
}

/**
 * @brief Aplica decorador de borda de modal (dupla em UTF-8, simples em fallback)
 * @param el Elemento FTXUI
 * @param t  Tema ativo
 * @return Elemento com borda de modal aplicada
 */
inline ftxui::Element bordaModal(ftxui::Element el, const Tema& t) {
    if (t.utf8) {
        return el | ftxui::borderDouble;
    }
    return el | ftxui::border;
}

/**
 * @brief Trunca uma string UTF-8/ASCII para caber em largura maxima aproximada
 * @param texto Texto original
 * @param maxChars Quantidade maxima de caracteres visiveis
 * @param t Tema (para reticencias UTF-8 ou ASCII)
 * @return Texto truncado com reticencias se necessario
 */
inline string truncarTexto(const string& texto, size_t maxChars, const Tema& t) {
    if (maxChars == 0) return "";
    // Conta codepoints UTF-8 para nao fatiar caracteres multibyte
    size_t totalCp = 0;
    for (size_t i = 0; i < texto.size(); ++i) {
        if ((static_cast<unsigned char>(texto[i]) & 0xC0) != 0x80) {
            ++totalCp;
        }
    }
    if (totalCp <= maxChars) return texto;

    size_t sufixoLen = t.utf8 ? 1 : 3;
    if (maxChars <= sufixoLen) {
        size_t cp = 0;
        size_t pos = 0;
        while (pos < texto.size() && cp < maxChars) {
            ++pos;
            while (pos < texto.size() && (static_cast<unsigned char>(texto[pos]) & 0xC0) == 0x80) {
                ++pos;
            }
            ++cp;
        }
        return texto.substr(0, pos);
    }

    size_t alvoCp = maxChars - sufixoLen;
    size_t cp = 0;
    size_t pos = 0;
    while (pos < texto.size() && cp < alvoCp) {
        ++pos;
        while (pos < texto.size() && (static_cast<unsigned char>(texto[pos]) & 0xC0) == 0x80) {
            ++pos;
        }
        ++cp;
    }
    return texto.substr(0, pos) + t.symReticencias;
}

#endif // KANBAN_APRESENTACAO_TEMA_H

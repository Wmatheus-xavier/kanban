/**
 * @file onboarding.cpp
 * @brief Implementacao do tutorial interativo, ajuda contextual, glossario e projeto demo
 */

#include "apresentacao/onboarding.h"

#include <algorithm>
#include <vector>
#include "apresentacao/componentes.h"
#include "utilitarios/utilitarios.h"

using namespace std;

string tituloPassoTutorial(PassoTutorial passo) {
    switch (passo) {
        case PassoTutorial::CRIAR_PROJETO: return "Tutorial (Passo 1/4): Criar Projeto";
        case PassoTutorial::CRIAR_QUADRO:  return "Tutorial (Passo 2/4): Criar Quadro";
        case PassoTutorial::CRIAR_CARTAO:  return "Tutorial (Passo 3/4): Criar Cartao";
        case PassoTutorial::MOVER_CARTAO:  return "Tutorial (Passo 4/4): Mover Cartao";
        case PassoTutorial::CONCLUIDO:     return "Tutorial concluido!";
        case PassoTutorial::INATIVO:       return "";
    }
    return "";
}

string instrucaoPassoTutorial(PassoTutorial passo, bool ehGestor) {
    switch (passo) {
        case PassoTutorial::CRIAR_PROJETO:
            return ehGestor
                ? "Na tela Projetos, pressione 'n' para criar seu primeiro projeto (ex.: ID PRJ001)."
                : "Entre como Gestor para criar projetos, ou abra um projeto existente com Enter.";
        case PassoTutorial::CRIAR_QUADRO:
            return "Abra o projeto com Enter e pressione 'n' para criar um quadro (ex.: ID QDR001, limite 3).";
        case PassoTutorial::CRIAR_CARTAO:
            return "Abra o quadro com Enter e pressione 'n' para criar um cartao (ex.: ID CRT001).";
        case PassoTutorial::MOVER_CARTAO:
            return "Selecione um cartao e pressione 'm' ou Espaco (ou arraste) para move-lo de coluna.";
        case PassoTutorial::CONCLUIDO:
            return "Voce criou seu primeiro fluxo Kanban! Pressione F3 se quiser rever o tutorial.";
        case PassoTutorial::INATIVO:
            return "";
    }
    return "";
}

ftxui::Element renderBannerTutorial(const EstadoTutorial& estado,
                                    bool ehGestor,
                                    const Tema& tema) {
    using namespace ftxui;
    if (!estado.ativo || estado.passo == PassoTutorial::INATIVO) {
        return text("");
    }

    return vbox({
        hbox({
            text(" " + tema.symSetaDir + " " + tituloPassoTutorial(estado.passo)) | bold | color(tema.foco),
            text("  [F3: opcoes/pular]") | color(tema.textoSuave) | align_right | flex
        }),
        text("   " + instrucaoPassoTutorial(estado.passo, ehGestor)) | color(tema.texto),
        separator()
    });
}

ftxui::Element renderModalTutorial(const EstadoTutorial& estado,
                                   ftxui::Component botoes,
                                   int larguraMax,
                                   const Tema& tema) {
    using namespace ftxui;
    int larg = min(64, max(48, larguraMax - 6));

    Elements corpo;
    corpo.push_back(text(" Bem-vindo ao Kanban TP1 ") | bold | color(tema.foco) | center);
    corpo.push_back(separator());
    if (estado.ativo && estado.passo != PassoTutorial::INATIVO) {
        corpo.push_back(text(" Tutorial em andamento: " + tituloPassoTutorial(estado.passo)) | bold | color(tema.texto));
        corpo.push_back(text(" " + instrucaoPassoTutorial(estado.passo, true)) | color(tema.textoSuave));
    } else {
        corpo.push_back(text(" Novo por aqui? Escolha como comecar:") | bold | color(tema.texto));
        corpo.push_back(text(" - Tutorial guiado: cria projeto, quadro, cartao e move.") | color(tema.textoSuave));
        corpo.push_back(text(" - Projeto demo: carrega exemplos prontos para explorar.") | color(tema.textoSuave));
    }
    corpo.push_back(text(""));
    corpo.push_back(text(" Dica: pressione F1 ou '?' a qualquer momento para ajuda.") | color(tema.textoSuave));
    corpo.push_back(text(""));
    corpo.push_back(botoes->Render() | center);

    return bordaModal(vbox(std::move(corpo)) | size(WIDTH, EQUAL, larg), tema) |
           color(tema.foco) | bgcolor(tema.fundo);
}

ftxui::Element renderModalAjudaContextual(int telaIdx,
                                          bool ehGestor,
                                          bool logado,
                                          AbaAjuda aba,
                                          ftxui::Component btnAtalhos,
                                          ftxui::Component btnGloss,
                                          ftxui::Component btnFechar,
                                          int larguraMax,
                                          const Tema& tema) {
    using namespace ftxui;
    auto sec = [&](const string& titulo, const string& corpo, bool destaque) {
        return hbox({
            text(titulo) | size(WIDTH, EQUAL, 13) | bold | color(destaque ? tema.foco : tema.texto),
            text(corpo) | color(destaque ? tema.texto : tema.textoSuave) | flex
        });
    };

    Elements linhas;
    linhas.push_back(hbox({
        btnAtalhos->Render(),
        text(" "),
        btnGloss->Render()
    }) | center);
    linhas.push_back(separator());

    if (aba == AbaAjuda::ATALHOS) {
        // telaIdx: 0=BOAS_VINDAS, 1=PROJETOS, 2=QUADROS, 3=KANBAN, 4=USUARIOS
        linhas.push_back(sec("NAVEGACAO", "Setas/hjkl mover . Tab proximo . Enter abrir . Esc voltar",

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

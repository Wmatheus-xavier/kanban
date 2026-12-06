/**
 * @file tui_app.cpp
 * @brief Implementacao da interface TUI principal do sistema Kanban (FTXUI)
 */

#include "apresentacao/tui_app.h"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <ftxui/component/event.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/dom/elements.hpp>
#include "teste/teste_fumaca.h"
#include "utilitarios/utilitarios.h"

using namespace std;

namespace {

const vector<string> OPCOES_PAPEL = {"Gestor", "Desenvolvedor"};
const vector<string> OPCOES_PRIO = {"BAIXA", "MEDIA", "ALTA"};
const vector<string> OPCOES_TAM = {"PEQUENO", "MEDIO", "GRANDE"};

bool ehCtrl(const ftxui::Event& ev, char letraCtrl) {
    return ev == ftxui::Event::Character(string(1, letraCtrl));
}

bool ehMouseClique(ftxui::Event& ev) {
    return ev.is_mouse() && ev.mouse().button == ftxui::Mouse::Left &&
           ev.mouse().motion == ftxui::Mouse::Pressed;
}

bool ehMouseSolto(ftxui::Event& ev) {
    return ev.is_mouse() && ev.mouse().button == ftxui::Mouse::Left &&
           ev.mouse().motion == ftxui::Mouse::Released;
}

bool contemPonto(const ftxui::Box& b, int x, int y) {
    return x >= b.x_min && x <= b.x_max && y >= b.y_min && y <= b.y_max;
}

int indiceFocadoNoContainer(const vector<ftxui::Component>& filhos) {
    for (size_t i = 0; i < filhos.size(); ++i) {
        if (filhos[i] && filhos[i]->Focused()) return static_cast<int>(i);
    }
    return -1;
}

} // namespace

// ---------------------------------------------------------------------------
// Construtor e inicializacao
// ---------------------------------------------------------------------------

TuiApp::TuiApp(IServicosAutenticacao* auth,
               IServicosPessoas* pessoas,
               IServicosProjetos* projetos,
               IServicosQuadros* quadros,
               IServicosCartaoDeAtividade* cartoes)
    : svcAuth(auth),
      svcPessoas(pessoas),
      svcProjetos(projetos),
      svcQuadros(quadros),
      svcCartoes(cartoes),
      tema(detectarTema()),
      screen(ftxui::ScreenInteractive::Fullscreen()) {
    construirComponentes();
}

void TuiApp::definirMensagemInicial(TipoMensagem tipo, const string& texto) {
    msgTipo = tipo;
    msgTexto = texto;
    msgExpiraEm = chrono::steady_clock::now() + chrono::seconds(6);
    msgRecemDefinida = false;
}

bool TuiApp::ehGestor() const {
    return logado && papelLogado.getPapel() == "GESTOR";
}

void TuiApp::definirMensagem(TipoMensagem tipo, const string& texto) {
    msgTipo = tipo;
    msgTexto = texto;
    msgRecemDefinida = true;
    auto agora = chrono::steady_clock::now();
    if (tipo == TipoMensagem::SUCESSO) {
        msgExpiraEm = agora + chrono::seconds(4);
    } else if (tipo == TipoMensagem::AVISO) {
        msgExpiraEm = agora + chrono::seconds(6);
    }
}

void TuiApp::atualizarExpiracaoMensagem() {
    if (msgTipo == TipoMensagem::SUCESSO || msgTipo == TipoMensagem::AVISO) {
        if (chrono::steady_clock::now() >= msgExpiraEm) {
            msgTipo = TipoMensagem::NENHUMA;
            msgTexto.clear();
        }
    }
}

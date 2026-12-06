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

void TuiApp::construirComponentes() {
    using namespace ftxui;

    InputOption optSenha;
    optSenha.password = true;

    // --- Login ---
    auto inLoginEmail = Input(&loginEmail, "email@exemplo.com");
    auto inLoginSenha = Input(&loginSenha, "*****", optSenha);
    auto btnEntrar = Button(" Entrar ", [this] { submeterLogin(); }, ButtonOption::Ascii());
    auto btnLoginCancelar = Button(" Cancelar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    compLogin = Container::Vertical({
        inLoginEmail,
        inLoginSenha,
        Container::Horizontal({btnEntrar, btnLoginCancelar})
    });

    // --- Cadastro ---
    auto inCadEmail = Input(&cadEmail, "email@exemplo.com");
    auto inCadNome = Input(&cadNome, "Nome completo");
    auto inCadSenha = Input(&cadSenha, "5 chars (letra+num)", optSenha);
    auto rbCadPapel = Radiobox(&OPCOES_PAPEL, &cadPapelIdx);
    auto btnCriarConta = Button(" Criar conta ", [this] { submeterCadastro(); }, ButtonOption::Ascii());
    auto btnCadCancelar = Button(" Cancelar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    compCadastro = Container::Vertical({
        inCadEmail,
        inCadNome,
        inCadSenha,
        rbCadPapel,
        Container::Horizontal({btnCriarConta, btnCadCancelar})
    });

    // --- Projeto ---
    auto inProjId = Input(&projId, "ABC123");
    auto inProjNome = Input(&projNome, "Nome do projeto");
    auto inProjDesc = Input(&projDesc, "Descricao com ponto final.");
    auto inProjIni = Input(&projInicio, "DD-MES-AAAA-HH:MM");
    auto inProjFim = Input(&projTermino, "DD-MES-AAAA-HH:MM");
    auto btnProjSalvar = Button(" Salvar ", [this] { submeterProjeto(); }, ButtonOption::Ascii());
    auto btnProjCancelar = Button(" Cancelar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    compProjeto = Container::Vertical({
        inProjId | Maybe([this] { return !projModoEdicao; }),
        inProjNome,
        inProjDesc,
        inProjIni,
        inProjFim,
        Container::Horizontal({btnProjSalvar, btnProjCancelar})
    });

    // --- Quadro ---
    auto inQdrId = Input(&qdrId, "QDR001");
    auto inQdrNome = Input(&qdrNome, "Nome do quadro");
    auto inQdrLim = Input(&qdrLimite, "1 a 25");
    auto btnQdrSalvar = Button(" Salvar ", [this] { submeterQuadro(); }, ButtonOption::Ascii());
    auto btnQdrCancelar = Button(" Cancelar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    compQuadro = Container::Vertical({
        inQdrId | Maybe([this] { return !qdrModoEdicao; }),
        inQdrNome,
        inQdrLim,
        Container::Horizontal({btnQdrSalvar, btnQdrCancelar})
    });

    // --- Cartao ---
    auto inCrtId = Input(&crtId, "CRT001");
    auto inCrtNome = Input(&crtNome, "Nome do cartao");
    auto inCrtDesc = Input(&crtDesc, "Descricao com ponto final.");
    auto rbCrtPrio = Radiobox(&OPCOES_PRIO, &crtPrioIdx);
    auto rbCrtTam = Radiobox(&OPCOES_TAM, &crtTamIdx);
    auto mnCrtDev = Menu(&crtDevs, &crtDevIdx);
    auto btnCrtSalvar = Button(" Salvar ", [this] { submeterCartao(); }, ButtonOption::Ascii());
    auto btnCrtMover = Button(" Mover > ", [this] {
        modal = Modal::NENHUM;
        moverCartaoSelecionado(colAtiva, selCol[colAtiva]);
    }, ButtonOption::Ascii());
    auto btnCrtExcluir = Button(" Excluir ", [this] {
        acaoConfirmar = AcaoConfirmar::EXCLUIR_CARTAO;
        confTitulo = "Excluir cartao?";
        confSubtitulo = crtId + " " + crtNome;
        confBotaoAcao = " Excluir ";
        modal = Modal::CONFIRMAR;
    }, ButtonOption::Ascii());
    auto btnCrtFechar = Button(" Fechar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    compCartao = Container::Vertical({
        inCrtId | Maybe([this] { return crtModoCriacao; }),
        inCrtNome | Maybe([this] { return ehGestor(); }),
        inCrtDesc | Maybe([this] { return ehGestor(); }),
        rbCrtPrio | Maybe([this] { return ehGestor(); }),
        rbCrtTam | Maybe([this] { return ehGestor(); }),
        mnCrtDev | Maybe([this] { return crtModoCriacao; }),
        Container::Horizontal({
            btnCrtSalvar | Maybe([this] { return ehGestor(); }),
            btnCrtMover | Maybe([this] { return !crtModoCriacao; }),
            btnCrtExcluir | Maybe([this] { return !crtModoCriacao && ehGestor(); }),
            btnCrtFechar
        })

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
        abrirConfirmacao(AcaoConfirmar::EXCLUIR_CARTAO, "Excluir cartao?",
                         crtId + " " + crtNome, " Excluir ");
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
            btnCrtMover | Maybe([this] { return !crtModoCriacao && crtEstado != "FEITO"; }),
            btnCrtExcluir | Maybe([this] { return !crtModoCriacao && ehGestor(); }),
            btnCrtFechar
        })
    });

    // --- Usuarios (Meu perfil) ---
    auto inUsuNome = Input(&usuNome, "Seu nome");
    auto inUsuSenha = Input(&usuSenha, "nova senha (opcional)", optSenha);
    auto rbUsuPapel = Radiobox(&OPCOES_PAPEL, &usuPapelIdx);
    auto btnUsuSalvar = Button(" Salvar ", [this] { salvarMeuPerfil(); }, ButtonOption::Ascii());
    auto btnUsuExcluir = Button(" Excluir minha conta ", [this] {
        abrirConfirmacao(AcaoConfirmar::EXCLUIR_CONTA, "Excluir minha conta?",
                         emailLogado.getEmail(), " Excluir ");
    }, ButtonOption::Ascii());

    compUsuarios = Container::Vertical({
        inUsuNome,
        inUsuSenha,
        rbUsuPapel | Maybe([this] { return ehGestor(); }),
        Container::Horizontal({btnUsuSalvar, btnUsuExcluir})
    });

    // --- Confirmar (foco inicial em Cancelar) ---
    auto btnConfCancelar = Button(" Cancelar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());
    auto btnConfAcao = Button(&confBotaoAcao, [this] { executarConfirmacao(); }, ButtonOption::Ascii());
    compConfirmar = Container::Horizontal({btnConfCancelar, btnConfAcao});

    // --- Fechar modal simples (Metricas / Teste) ---
    compBotaoFecharModal = Button(" Fechar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());

    // --- Ajuda contextual + Glossario ---
    auto btnAbaAtalhos = Button(" Atalhos ", [this] { abaAjuda = AbaAjuda::ATALHOS; }, ButtonOption::Ascii());
    auto btnAbaGlossario = Button(" Glossario ", [this] { abaAjuda = AbaAjuda::GLOSSARIO; }, ButtonOption::Ascii());
    auto btnAjudaFechar = Button(" Fechar ", [this] { modal = Modal::NENHUM; }, ButtonOption::Ascii());
    compAjuda = Container::Horizontal({btnAbaAtalhos, btnAbaGlossario, btnAjudaFechar});

    // --- Tutorial interativo / Projeto demo ---
    auto btnTutIniciar = Button(" Iniciar tutorial ", [this] {
        tutorial.ativo = true;
        tutorial.passo = PassoTutorial::CRIAR_PROJETO;
        tutorial.primeiraVezOferecido = true;
        modal = Modal::NENHUM;
        definirMensagem(TipoMensagem::SUCESSO, "Tutorial iniciado! Siga o passo no topo da tela.");
    }, ButtonOption::Ascii());
    auto btnTutDemo = Button(" Carregar demo ", [this] {
        acaoCarregarDemo();
    }, ButtonOption::Ascii());
    auto btnTutPular = Button(" Pular ", [this] {
        tutorial.ativo = false;
        tutorial.passo = PassoTutorial::INATIVO;
        tutorial.primeiraVezOferecido = true;
        modal = Modal::NENHUM;
    }, ButtonOption::Ascii());
    compTutorial = Container::Horizontal({btnTutIniciar, btnTutDemo, btnTutPular});
}

// ---------------------------------------------------------------------------
// Carregamento de dados via IServicos*
// ---------------------------------------------------------------------------

void TuiApp::carregarProjetos() {
    projetos.clear();
    list<Identificador> ids;
    if (!svcProjetos || !svcProjetos->listar(&ids)) {
        selProjeto = 0;
        return;
    }
    for (const auto& id : ids) {
        Projeto p;
        p.setIdentificador(id);
        if (svcProjetos->ler(&p)) {
            Email g;
            string gestorStr;
            if (svcProjetos->lerGestor(id, &g)) gestorStr = g.getEmail();
            projetos.push_back({p, gestorStr});
        }
    }
    if (projetos.empty()) selProjeto = 0;
    else if (selProjeto >= static_cast<int>(projetos.size())) {
        selProjeto = static_cast<int>(projetos.size()) - 1;
    }
}

void TuiApp::carregarQuadros() {
    quadros.clear();
    if (!svcQuadros || projetoAtualId.empty()) {
        selQuadro = 0;
        return;
    }
    Identificador idProj;
    idProj.setValor(projetoAtualId);
    list<Identificador> ids;
    if (!svcQuadros->listarPorProjeto(idProj, &ids)) {
        selQuadro = 0;
        return;
    }
    for (const auto& id : ids) {
        Quadro q;
        q.setIdentificador(id);
        if (svcQuadros->ler(&q)) {
            int af = 0, fz = 0, ft = 0;
            if (svcCartoes) svcCartoes->lerContagem(id, af, fz, ft);
            quadros.push_back({q, af, fz, ft});
        }
    }
    if (quadros.empty()) selQuadro = 0;
    else if (selQuadro >= static_cast<int>(quadros.size())) {
        selQuadro = static_cast<int>(quadros.size()) - 1;
    }
}

void TuiApp::carregarKanban() {
    for (int c = 0; c < 3; ++c) colunas[c].clear();
    wipAtual = 0;
    temCicloMedio = false;
    temLeadMedio = false;

    if (!svcCartoes || !svcQuadros || quadroAtualId.empty()) return;

    Identificador idQ;
    idQ.setValor(quadroAtualId);
    Quadro q;
    q.setIdentificador(idQ);
    if (svcQuadros->ler(&q)) {
        quadroAtualNome = q.getNome().getNome();
        quadroAtualLimite = q.getLimite().getLimite();
    }

    const char* nomesEstados[3] = {"A FAZER", "FAZENDO", "FEITO"};
    for (int c = 0; c < 3; ++c) {
        Estado est;
        est.setEstado(nomesEstados[c]);
        list<CartaoDeAtividade> lista;
        if (svcCartoes->listarPorQuadroEEstado(idQ, est, &lista)) {
            for (const auto& crt : lista) {
                ItemCartao item;
                item.cartao = crt;
                Email dev;
                if (svcCartoes->lerDesenvolvedor(crt.getIdentificador(), &dev)) {
                    item.emailDev = dev.getEmail();
                }
                if (c == 2) {
                    item.temCiclo = svcCartoes->lerTempoCiclo(crt.getIdentificador(), item.cicloMin);
                    item.temLead = svcCartoes->lerLeadTime(crt.getIdentificador(), item.leadMin);
                }
                colunas[c].push_back(item);
            }
        }
        if (colunas[c].empty()) selCol[c] = 0;
        else if (selCol[c] >= static_cast<int>(colunas[c].size())) {
            selCol[c] = static_cast<int>(colunas[c].size()) - 1;
        }
    }

    svcCartoes->lerWip(idQ, wipAtual);
    temCicloMedio = svcCartoes->lerTempoCicloMedio(idQ, cicloMedio);
    temLeadMedio = svcCartoes->lerLeadTimeMedio(idQ, leadMedio);
}

void TuiApp::carregarUsuarios() {
    listaEmails.clear();
    list<Email> emails;
    if (svcPessoas && svcPessoas->listar(&emails)) {
        for (const auto& e : emails) listaEmails.push_back(e.getEmail());
    }
    if (listaEmails.empty()) {
        selUsuario = 0;
        temPessoaSelecionada = false;
        return;
    }
    if (selUsuario >= static_cast<int>(listaEmails.size())) {
        selUsuario = static_cast<int>(listaEmails.size()) - 1;
    }
    selecionarPessoaAtual();
}

void TuiApp::selecionarPessoaAtual() {
    temPessoaSelecionada = false;
    if (selUsuario < 0 || selUsuario >= static_cast<int>(listaEmails.size())) return;
    Email e;
    e.setEmail(listaEmails[selUsuario]);
    Pessoa p;
    p.setEmail(e);
    if (svcPessoas && svcPessoas->ler(&p)) {
        pessoaSelecionada = p;
        temPessoaSelecionada = true;
        if (p.getEmail().getEmail() == emailLogado.getEmail()) {
            usuNome = p.getNome().getNome();
            usuSenha.clear();
            usuPapelIdx = (p.getPapel().getPapel() == "GESTOR") ? 0 : 1;
            usuErroNome.clear();
            usuErroSenha.clear();
        }
    }
}

void TuiApp::deslogar() {
    logado = false;
    emailLogado = Email();
    papelLogado = Papel();
    projetoAtualId.clear();
    quadroAtualId.clear();
    tela = Tela::BOAS_VINDAS;
    modal = Modal::NENHUM;
    selBoasVindas = 0;
}

// ---------------------------------------------------------------------------
// Validacao inline e submissoes
// ---------------------------------------------------------------------------

void TuiApp::validarCamposLogin(bool validarTodos) {
    int foco = indiceFocadoNoContainer({compLogin->ChildAt(0), compLogin->ChildAt(1)});
    if (validarTodos || (loginFocoAnt == 0 && foco != 0)) {
        loginErroEmail = validarEmailCampo(loginEmail);
    }
    if (validarTodos || (loginFocoAnt == 1 && foco != 1)) {
        loginErroSenha = validarSenhaCampo(loginSenha);
    }
    loginFocoAnt = foco;
}

void TuiApp::abrirLogin() {
    loginEmail.clear();
    loginSenha.clear();
    loginErroEmail.clear();
    loginErroSenha.clear();
    loginErroGeral.clear();
    loginFocoAnt = -1;
    modal = Modal::LOGIN;
    compLogin->ChildAt(0)->TakeFocus();
}

void TuiApp::submeterLogin() {
    validarCamposLogin(true);
    loginErroGeral.clear();
    if (!loginErroEmail.empty()) {
        compLogin->ChildAt(0)->TakeFocus();
        return;
    }
    if (!loginErroSenha.empty()) {
        compLogin->ChildAt(1)->TakeFocus();
        return;
    }

    Email e;
    Senha s;
    e.setEmail(loginEmail);
    s.setSenha(loginSenha);
    Papel p;
    if (svcAuth && svcAuth->autenticar(e, s, &p)) {
        logado = true;
        emailLogado = e;
        papelLogado = p;
        modal = Modal::NENHUM;
        tela = Tela::PROJETOS;
        carregarProjetos();
        definirMensagem(TipoMensagem::SUCESSO, "Bem-vindo(a), " + emailLogado.getEmail() + ".");
        if (!tutorial.primeiraVezOferecido && projetos.empty() && ehGestor()) {
            tutorial.primeiraVezOferecido = true;
            abrirTutorial();
        }
    } else {
        loginErroGeral = "E-mail ou senha incorretos.";
    }
}

void TuiApp::validarCamposCadastro(bool validarTodos) {
    int foco = indiceFocadoNoContainer({compCadastro->ChildAt(0), compCadastro->ChildAt(1), compCadastro->ChildAt(2)});
    if (validarTodos || (cadFocoAnt == 0 && foco != 0)) {
        cadErroEmail = validarEmailCampo(cadEmail);
    }
    if (validarTodos || (cadFocoAnt == 1 && foco != 1)) {
        cadErroNome = validarNomeCampo(cadNome);
    }
    if (validarTodos || (cadFocoAnt == 2 && foco != 2)) {
        cadErroSenha = validarSenhaCampo(cadSenha);
    }
    cadFocoAnt = foco;
}

void TuiApp::abrirCadastro() {
    cadEmail.clear();
    cadNome.clear();
    cadSenha.clear();
    cadPapelIdx = 0;
    cadErroEmail.clear();
    cadErroNome.clear();
    cadErroSenha.clear();
    cadErroGeral.clear();
    cadFocoAnt = -1;
    modal = Modal::CADASTRO;
    compCadastro->ChildAt(0)->TakeFocus();
}

void TuiApp::submeterCadastro() {
    validarCamposCadastro(true);
    cadErroGeral.clear();
    if (!cadErroEmail.empty()) { compCadastro->ChildAt(0)->TakeFocus(); return; }
    if (!cadErroNome.empty()) { compCadastro->ChildAt(1)->TakeFocus(); return; }
    if (!cadErroSenha.empty()) { compCadastro->ChildAt(2)->TakeFocus(); return; }

    Pessoa p;
    Email e; e.setEmail(cadEmail);
    Nome n; n.setNome(cadNome);
    Senha s; s.setSenha(cadSenha);
    Papel pa; pa.setPapel(cadPapelIdx == 0 ? "GESTOR" : "DESENVOLVEDOR");
    p.setEmail(e);
    p.setNome(n);
    p.setSenha(s);
    p.setPapel(pa);

    if (svcPessoas && svcPessoas->criar(p)) {
        modal = Modal::NENHUM;
        definirMensagem(TipoMensagem::SUCESSO, "Conta criada. Entre com suas credenciais.");
        abrirLogin();
        loginEmail = cadEmail;
        compLogin->ChildAt(1)->TakeFocus();
    } else {
        cadErroGeral = "E-mail ja cadastrado. Use outro ou entre.";
    }
}

void TuiApp::abrirConfirmacao(AcaoConfirmar acao, const string& titulo,
                              const string& subtitulo, const string& botao) {
    resetarArraste();
    acaoConfirmar = acao;
    confTitulo = titulo;
    confSubtitulo = subtitulo;
    confBotaoAcao = botao;
    modal = Modal::CONFIRMAR;
    // Sempre inicia o foco em "Cancelar" para evitar exclusao/saida acidental
    compConfirmar->ChildAt(0)->TakeFocus();
}

void TuiApp::resetarArraste() {
    arrastando = false;
    arrasteCol = -1;
    arrasteIdx = -1;
    arrasteHoverCol = -1;
}

int TuiApp::indiceTabAtivo() const {
    if (modal != Modal::NENHUM) {
        switch (modal) {
            case Modal::LOGIN:        return 0;
            case Modal::CADASTRO:     return 1;
            case Modal::FORM_PROJETO: return 2;
            case Modal::FORM_QUADRO:  return 3;
            case Modal::FORM_CARTAO:  return 4;
            case Modal::CONFIRMAR:    return 6;
            case Modal::AJUDA:        return 7;
            case Modal::TUTORIAL:     return 8;
            case Modal::METRICAS:
            case Modal::TESTE_FUMACA: return 9;
            case Modal::NENHUM:       break;
        }
    }
    if (tela == Tela::USUARIOS) return 5;
    return 0;
}

void TuiApp::validarCamposProjeto(bool validarTodos) {
    int foco = indiceFocadoNoContainer({
        compProjeto->ChildAt(0), compProjeto->ChildAt(1),
        compProjeto->ChildAt(2), compProjeto->ChildAt(3), compProjeto->ChildAt(4)
    });
    if (!projModoEdicao && (validarTodos || (projFocoAnt == 0 && foco != 0))) {
        projErroId = validarIdentificadorCampo(projId);
    }
    if (validarTodos || (projFocoAnt == 1 && foco != 1)) {
        projErroNome = validarNomeCampo(projNome);
    }
    if (validarTodos || (projFocoAnt == 2 && foco != 2)) {
        projErroDesc = validarTextoCampo(projDesc);
    }
    if (validarTodos || (projFocoAnt == 3 && foco != 3)) {
        projErroInicio = validarTimestampCampo(projInicio);
    }
    if (validarTodos || (projFocoAnt == 4 && foco != 4)) {
        projErroTermino = validarTimestampCampo(projTermino);
    }
    projFocoAnt = foco;
}

void TuiApp::abrirFormProjeto(bool editar) {
    if (!ehGestor()) return;
    projModoEdicao = editar;
    projErroId.clear();
    projErroNome.clear();
    projErroDesc.clear();
    projErroInicio.clear();
    projErroTermino.clear();
    projErroGeral.clear();
    projFocoAnt = -1;

    if (editar) {
        if (selProjeto < 0 || selProjeto >= static_cast<int>(projetos.size())) return;
        const Projeto& p = projetos[selProjeto].projeto;
        projId = p.getIdentificador().getValor();
        projNome = p.getNome().getNome();
        projDesc = p.getDescricao().getValor();
        projInicio = p.getInicio().getValor();
        projTermino = p.getTermino().getValor();
    } else {
        projId.clear();
        projNome.clear();
        projDesc.clear();
        projInicio = timestampAgora();
        projTermino = timestampAgora();
    }
    modal = Modal::FORM_PROJETO;
    compProjeto->ChildAt(editar ? 1 : 0)->TakeFocus();
}

void TuiApp::submeterProjeto() {
    validarCamposProjeto(true);
    projErroGeral.clear();
    if (!projModoEdicao && !projErroId.empty()) { compProjeto->ChildAt(0)->TakeFocus(); return; }
    if (!projErroNome.empty()) { compProjeto->ChildAt(1)->TakeFocus(); return; }
    if (!projErroDesc.empty()) { compProjeto->ChildAt(2)->TakeFocus(); return; }
    if (!projErroInicio.empty()) { compProjeto->ChildAt(3)->TakeFocus(); return; }
    if (!projErroTermino.empty()) { compProjeto->ChildAt(4)->TakeFocus(); return; }

    if (timestampParaMinutos(projTermino) < timestampParaMinutos(projInicio)) {
        projErroTermino = "Termino nao pode ser anterior ao inicio.";
        compProjeto->ChildAt(4)->TakeFocus();
        return;
    }

    Projeto p;
    Identificador id; id.setValor(projId);
    Nome n; n.setNome(projNome);
    Texto d; d.setValor(projDesc);
    Timestamp ini; ini.setValor(projInicio);
    Timestamp fim; fim.setValor(projTermino);
    p.setIdentificador(id);
    p.setNome(n);
    p.setDescricao(d);
    p.setInicio(ini);
    p.setTermino(fim);

    if (projModoEdicao) {
        if (svcProjetos && svcProjetos->atualizar(p)) {
            modal = Modal::NENHUM;
            carregarProjetos();
            definirMensagem(TipoMensagem::SUCESSO, "Projeto atualizado.");
        } else {
            projErroGeral = "Nao foi possivel atualizar o projeto. Confira os campos e tente novamente.";
        }
    } else {
        if (svcProjetos && svcProjetos->criar(p, emailLogado)) {
            modal = Modal::NENHUM;
            carregarProjetos();
            definirMensagem(TipoMensagem::SUCESSO, "Projeto criado.");
            avancarTutorialSeNoPasso(PassoTutorial::CRIAR_PROJETO);
        } else {
            projErroGeral = "Ja existe um item com esse ID.";
        }
    }
}

void TuiApp::validarCamposQuadro(bool validarTodos) {
    int foco = indiceFocadoNoContainer({
        compQuadro->ChildAt(0), compQuadro->ChildAt(1), compQuadro->ChildAt(2)
    });
    if (!qdrModoEdicao && (validarTodos || (qdrFocoAnt == 0 && foco != 0))) {
        qdrErroId = validarIdentificadorCampo(qdrId);
    }
    if (validarTodos || (qdrFocoAnt == 1 && foco != 1)) {
        qdrErroNome = validarNomeCampo(qdrNome);
    }
    if (validarTodos || (qdrFocoAnt == 2 && foco != 2)) {
        qdrErroLimite = validarLimiteCampo(qdrLimite);
    }
    qdrFocoAnt = foco;
}

void TuiApp::abrirFormQuadro(bool editar) {
    if (!ehGestor()) return;
    qdrModoEdicao = editar;
    qdrErroId.clear();
    qdrErroNome.clear();
    qdrErroLimite.clear();
    qdrErroGeral.clear();
    qdrFocoAnt = -1;

    if (editar) {
        if (selQuadro < 0 || selQuadro >= static_cast<int>(quadros.size())) return;
        const Quadro& q = quadros[selQuadro].quadro;
        qdrId = q.getIdentificador().getValor();
        qdrNome = q.getNome().getNome();
        qdrLimite = to_string(q.getLimite().getLimite());
    } else {
        qdrId.clear();
        qdrNome.clear();
        qdrLimite = "3";
    }
    modal = Modal::FORM_QUADRO;
    compQuadro->ChildAt(editar ? 1 : 0)->TakeFocus();
}

void TuiApp::submeterQuadro() {
    validarCamposQuadro(true);
    qdrErroGeral.clear();
    if (!qdrModoEdicao && !qdrErroId.empty()) { compQuadro->ChildAt(0)->TakeFocus(); return; }
    if (!qdrErroNome.empty()) { compQuadro->ChildAt(1)->TakeFocus(); return; }
    if (!qdrErroLimite.empty()) { compQuadro->ChildAt(2)->TakeFocus(); return; }

    Quadro q;
    Identificador id; id.setValor(qdrId);
    Nome n; n.setNome(qdrNome);
    Limite l; l.setLimite(stoi(qdrLimite));
    q.setIdentificador(id);
    q.setNome(n);
    q.setLimite(l);

    if (qdrModoEdicao) {
        int wip = 0;
        if (svcCartoes) svcCartoes->lerWip(id, wip);
        if (svcQuadros && svcQuadros->atualizar(q)) {
            modal = Modal::NENHUM;
            carregarQuadros();
            definirMensagem(TipoMensagem::SUCESSO, "Quadro atualizado.");
        } else {
            qdrErroLimite = "Limite menor que os cartoes em FAZENDO (" + to_string(wip) + ").";
        }
    } else {
        Identificador idProj;
        idProj.setValor(projetoAtualId);
        if (svcQuadros && svcQuadros->criar(q, idProj)) {
            modal = Modal::NENHUM;
            carregarQuadros();
            definirMensagem(TipoMensagem::SUCESSO, "Quadro criado.");
            avancarTutorialSeNoPasso(PassoTutorial::CRIAR_QUADRO);
        } else {
            qdrErroGeral = "Ja existe um item com esse ID.";
        }
    }
}

void TuiApp::validarCamposCartao(bool validarTodos) {
    if (!ehGestor()) return;
    int foco = indiceFocadoNoContainer({
        compCartao->ChildAt(0), compCartao->ChildAt(1), compCartao->ChildAt(2)
    });
    if (crtModoCriacao && (validarTodos || (crtFocoAnt == 0 && foco != 0))) {
        crtErroId = validarIdentificadorCampo(crtId);
    }
    if (validarTodos || (crtFocoAnt == 1 && foco != 1)) {
        crtErroNome = validarNomeCampo(crtNome);
    }
    if (validarTodos || (crtFocoAnt == 2 && foco != 2)) {
        crtErroDesc = validarTextoCampo(crtDesc);
    }
    crtFocoAnt = foco;
}

void TuiApp::abrirFormCartao(bool criar) {
    if (criar && !ehGestor()) return;
    crtModoCriacao = criar;
    crtErroId.clear();
    crtErroNome.clear();
    crtErroDesc.clear();
    crtErroGeral.clear();
    crtFocoAnt = -1;

    if (criar) {
        crtDevs.clear();
        list<Email> emails;
        if (svcPessoas && svcPessoas->listar(&emails)) {
            for (const auto& e : emails) {
                Pessoa p;
                p.setEmail(e);
                if (svcPessoas->ler(&p) && p.getPapel().getPapel() == "DESENVOLVEDOR") {
                    crtDevs.push_back(e.getEmail());
                }
            }
        }
        if (crtDevs.empty()) {
            definirMensagem(TipoMensagem::AVISO, "Cadastre um desenvolvedor antes de criar cartoes.");
            return;
        }
        crtId.clear();
        crtNome.clear();
        crtDesc.clear();
        crtPrioIdx = 1;
        crtTamIdx = 1;
        crtDevIdx = 0;
        crtEstado = "A FAZER";
        crtEntrada.clear();
        crtInicio.clear();
        crtTermino.clear();
        crtCicloLead = tema.symTraco + " / " + tema.symTraco;
        modal = Modal::FORM_CARTAO;
        compCartao->ChildAt(0)->TakeFocus();
    } else {
        if (selCol[colAtiva] < 0 || selCol[colAtiva] >= static_cast<int>(colunas[colAtiva].size())) return;
        const ItemCartao& item = colunas[colAtiva][selCol[colAtiva]];
        const CartaoDeAtividade& c = item.cartao;
        crtId = c.getIdentificador().getValor();
        crtNome = c.getNome().getNome();
        crtDesc = c.getDescricao().getValor();
        string prio = c.getPrioridade().getPrioridade();
        crtPrioIdx = (prio == "BAIXA") ? 0 : (prio == "MEDIA" ? 1 : 2);
        string tam = c.getTamanho().getTamanho();
        crtTamIdx = (tam == "PEQUENO") ? 0 : (tam == "MEDIO" ? 1 : 2);
        crtDevLeitura = item.emailDev;
        crtEstado = c.getEstado().getEstado();
        crtEntrada = c.getEntrada().getValor();
        crtInicio = (crtEstado == "A FAZER") ? tema.symTraco : c.getInicio().getValor();
        crtTermino = (crtEstado == "FEITO") ? c.getTermino().getValor() : tema.symTraco;
        crtCicloLead = formatarMinutos(item.temCiclo, item.cicloMin, tema) + " / " +
                       formatarMinutos(item.temLead, item.leadMin, tema);
        modal = Modal::FORM_CARTAO;
        if (ehGestor()) compCartao->ChildAt(1)->TakeFocus();
        else compCartao->ChildAt(6)->TakeFocus();
    }
}

void TuiApp::submeterCartao() {
    if (!ehGestor()) return;
    validarCamposCartao(true);
    crtErroGeral.clear();
    if (crtModoCriacao && !crtErroId.empty()) { compCartao->ChildAt(0)->TakeFocus(); return; }
    if (!crtErroNome.empty()) { compCartao->ChildAt(1)->TakeFocus(); return; }
    if (!crtErroDesc.empty()) { compCartao->ChildAt(2)->TakeFocus(); return; }

    CartaoDeAtividade c;
    Identificador id; id.setValor(crtId);
    Nome n; n.setNome(crtNome);
    Texto d; d.setValor(crtDesc);
    Prioridade pr; pr.setPrioridade(OPCOES_PRIO[crtPrioIdx]);
    Tamanho tm; tm.setTamanho(OPCOES_TAM[crtTamIdx]);
    c.setIdentificador(id);
    c.setNome(n);
    c.setDescricao(d);
    c.setPrioridade(pr);
    c.setTamanho(tm);

    if (crtModoCriacao) {
        Estado est; est.setEstado("A FAZER");
        c.setEstado(est);
        // Timestamp de entrada fica vazio para o servico carimbar o instante atual
        Identificador idQ; idQ.setValor(quadroAtualId);
        Email dev; dev.setEmail(crtDevs[crtDevIdx]);
        if (svcCartoes && svcCartoes->criar(c, idQ, dev)) {
            modal = Modal::NENHUM;
            carregarKanban();
            definirMensagem(TipoMensagem::SUCESSO, "Cartao criado.");
            avancarTutorialSeNoPasso(PassoTutorial::CRIAR_CARTAO);
        } else {
            crtErroGeral = "Ja existe um item com esse ID.";
        }
    } else {
        if (svcCartoes && svcCartoes->atualizar(c)) {
            modal = Modal::NENHUM;
            carregarKanban();
            definirMensagem(TipoMensagem::SUCESSO, "Cartao atualizado.");
        } else {
            crtErroGeral = "Nao foi possivel atualizar o cartao. Confira os campos e tente novamente.";
        }
    }
}

void TuiApp::moverCartaoSelecionado(int colOrigem, int idxOrigem) {
    if (colOrigem < 0 || colOrigem > 2) return;
    if (idxOrigem < 0 || idxOrigem >= static_cast<int>(colunas[colOrigem].size())) return;
    if (colOrigem == 2) {
        definirMensagem(TipoMensagem::AVISO, "Este cartao ja esta FEITO.");
        return;
    }

    const string destinoStr = (colOrigem == 0) ? "FAZENDO" : "FEITO";
    Estado destino;
    destino.setEstado(destinoStr);
    Timestamp agora;
    agora.setValor(timestampAgora());

    string motivo;
    if (svcCartoes && svcCartoes->moverComMotivo(
                          colunas[colOrigem][idxOrigem].cartao.getIdentificador(),
                          destino, agora, &motivo)) {
        colAtiva = colOrigem + 1;
        carregarKanban();
        definirMensagem(TipoMensagem::SUCESSO, "Cartao movido para " + destinoStr + ".");
        avancarTutorialSeNoPasso(PassoTutorial::MOVER_CARTAO);
    } else {
        definirMensagem(TipoMensagem::ERRO,
                        motivo.empty()
                            ? "Nao foi possivel mover o cartao. Verifique o limite WIP ou se ja esta FEITO."
                            : motivo);
    }
}

void TuiApp::validarCamposUsuario(bool validarTodos) {
    int foco = indiceFocadoNoContainer({compUsuarios->ChildAt(0), compUsuarios->ChildAt(1)});
    if (validarTodos || (usuFocoAnt == 0 && foco != 0)) {
        usuErroNome = validarNomeCampo(usuNome);
    }
    if (validarTodos || (usuFocoAnt == 1 && foco != 1)) {
        usuErroSenha = usuSenha.empty() ? "" : validarSenhaCampo(usuSenha);
    }
    usuFocoAnt = foco;
}

void TuiApp::salvarMeuPerfil() {
    validarCamposUsuario(true);
    if (!usuErroNome.empty() || !usuErroSenha.empty()) return;

    Pessoa p = pessoaSelecionada;
    Nome n; n.setNome(usuNome);
    p.setNome(n);
    if (!usuSenha.empty()) {
        Senha s; s.setSenha(usuSenha);
        p.setSenha(s);
    }

    if (ehGestor()) {
        string novoPapelStr = (usuPapelIdx == 0) ? "GESTOR" : "DESENVOLVEDOR";
        if (novoPapelStr != papelLogado.getPapel()) {
            Papel novoPapel;
            novoPapel.setPapel(novoPapelStr);
            if (!svcPessoas->atualizarPapel(emailLogado, emailLogado, novoPapel)) {
                definirMensagem(TipoMensagem::ERRO,
                                "Nao foi possivel trocar o papel: exclua antes os projetos vinculados.");
                usuPapelIdx = 0;
                return;
            }
            papelLogado = novoPapel;
            p.setPapel(novoPapel);
        }
    }

    if (svcPessoas && svcPessoas->atualizar(p)) {
        carregarUsuarios();
        definirMensagem(TipoMensagem::SUCESSO, "Perfil atualizado.");
    } else {
        definirMensagem(TipoMensagem::ERRO, "Nao foi possivel atualizar o perfil. Confira nome e senha.");
    }
}

void TuiApp::executarConfirmacao() {
    modal = Modal::NENHUM;
    switch (acaoConfirmar) {
        case AcaoConfirmar::SAIR_PROGRAMA:
            screen.Exit();
            break;
        case AcaoConfirmar::DESLOGAR:
            deslogar();
            definirMensagem(TipoMensagem::SUCESSO, "Sessao encerrada.");
            break;
        case AcaoConfirmar::EXCLUIR_PROJETO: {
            if (selProjeto >= 0 && selProjeto < static_cast<int>(projetos.size())) {
                if (svcProjetos->excluir(projetos[selProjeto].projeto.getIdentificador())) {
                    carregarProjetos();
                    definirMensagem(TipoMensagem::SUCESSO, "Projeto excluido.");
                } else {
                    definirMensagem(TipoMensagem::ERRO, "Exclua antes os quadros deste projeto.");
                }
            }
            break;
        }
        case AcaoConfirmar::EXCLUIR_QUADRO: {
            if (selQuadro >= 0 && selQuadro < static_cast<int>(quadros.size())) {
                if (svcQuadros->excluir(quadros[selQuadro].quadro.getIdentificador())) {
                    carregarQuadros();
                    definirMensagem(TipoMensagem::SUCESSO, "Quadro excluido.");
                } else {
                    definirMensagem(TipoMensagem::ERRO,
                                    "Exclua ou conclua antes os cartoes deste quadro.");
                }
            }
            break;
        }
        case AcaoConfirmar::EXCLUIR_CARTAO: {
            if (selCol[colAtiva] >= 0 && selCol[colAtiva] < static_cast<int>(colunas[colAtiva].size())) {
                if (svcCartoes->excluir(colunas[colAtiva][selCol[colAtiva]].cartao.getIdentificador())) {
                    carregarKanban();
                    definirMensagem(TipoMensagem::SUCESSO, "Cartao excluido.");
                } else {
                    definirMensagem(TipoMensagem::ERRO,
                                    "Nao foi possivel excluir o cartao. Atualize o quadro (r) e tente novamente.");
                }
            }
            break;
        }
        case AcaoConfirmar::EXCLUIR_CONTA: {
            if (svcPessoas && svcPessoas->excluir(emailLogado)) {
                deslogar();
                definirMensagem(TipoMensagem::SUCESSO, "Conta excluida.");
            } else {
                definirMensagem(TipoMensagem::ERRO,
                                "Nao e possivel excluir: voce ainda e responsavel por projetos ou cartoes.");
            }
            break;
        }
        case AcaoConfirmar::NENHUMA:
            break;
    }
    acaoConfirmar = AcaoConfirmar::NENHUMA;
}

void TuiApp::rodarTesteFumaca() {
    ostringstream buffer;
    streambuf* antigo = cout.rdbuf(buffer.rdbuf());
    executarTesteFumaca();
    cout.rdbuf(antigo);
    smokeSaida = buffer.str();
    modal = Modal::TESTE_FUMACA;
    compBotaoFecharModal->TakeFocus();
}

void TuiApp::abrirTutorial() {
    modal = Modal::TUTORIAL;
    compTutorial->ChildAt(0)->TakeFocus();
}

void TuiApp::acaoCarregarDemo() {
    string msg;
    const Email* gestorPref = (logado && ehGestor()) ? &emailLogado : nullptr;
    bool ok = carregarProjetoDemo(svcPessoas, svcProjetos, svcQuadros, svcCartoes, gestorPref, msg);
    modal = Modal::NENHUM;
    if (ok) {
        if (!logado) {
            loginEmail = "gestor@demo.com";
        } else {
            carregarProjetos();
            if (tela == Tela::QUADROS) carregarQuadros();
            if (tela == Tela::KANBAN) carregarKanban();
        }
        tutorial.ativo = false;
        tutorial.passo = PassoTutorial::INATIVO;
        definirMensagem(TipoMensagem::SUCESSO, msg);
    } else {
        definirMensagem(TipoMensagem::AVISO, msg);
    }
}

void TuiApp::avancarTutorialSeNoPasso(PassoTutorial passoEsperado) {
    if (!tutorial.ativo || tutorial.passo != passoEsperado) return;
    switch (passoEsperado) {
        case PassoTutorial::CRIAR_PROJETO:
            tutorial.passo = PassoTutorial::CRIAR_QUADRO;
            break;
        case PassoTutorial::CRIAR_QUADRO:
            tutorial.passo = PassoTutorial::CRIAR_CARTAO;
            break;
        case PassoTutorial::CRIAR_CARTAO:
            tutorial.passo = PassoTutorial::MOVER_CARTAO;
            break;
        case PassoTutorial::MOVER_CARTAO:
            tutorial.passo = PassoTutorial::CONCLUIDO;
            tutorial.ativo = false;
            definirMensagem(TipoMensagem::SUCESSO,
                            "Parabens! Voce concluiu o tutorial criando e movendo seu primeiro cartao.");
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Renderizacao das telas e modais
// ---------------------------------------------------------------------------

ftxui::Element TuiApp::renderBoasVindas() {
    using namespace ftxui;
    const vector<string> itens = {"Entrar", "Criar conta", "Carregar projeto demo", "Sair"};
    Elements linhas;
    for (int i = 0; i < 4; ++i) {
        bool sel = (selBoasVindas == i);
        string pref = sel ? (" " + tema.symSel + "  ") : "    ";
        auto el = text(pref + itens[i] + " ") | size(WIDTH, GREATER_THAN, 30);
        if (sel) el = el | bold | color(tema.selecionadoTexto) | bgcolor(tema.selecionadoFundo);
        else el = el | color(tema.texto);
        linhas.push_back(el);
    }

    // Mini icone representando 3 colunas de um quadro Kanban
    auto miniBoard = hbox({
        text(tema.symProgCheio + tema.symProgCheio + tema.symProgCheio) | color(tema.colAFazer),
        text(" "),
        text(tema.symProgCheio + tema.symProgCheio + tema.symProgCheio) | color(tema.colFazendo),
        text(" "),
        text(tema.symProgCheio + tema.symProgCheio + tema.symProgCheio) | color(tema.colFeito)
    }) | center;

    auto caixa = vbox({
        text(""),
        miniBoard,
        text("  KANBAN TP1  ") | bold | color(tema.foco) | center,
        text("Gestao visual de fluxo de trabalho") | color(tema.textoSuave) | center,
        text(""),
        separator() | color(tema.bordaSuave),
        text(""),
        vbox(std::move(linhas)) | center,
        text("")
    }) | size(WIDTH, EQUAL, 42) | bgcolor(tema.superficieCartao);

    return bordaPadrao(caixa, tema) | color(tema.foco) | center | flex;
}

ftxui::Element TuiApp::renderProjetos() {
    using namespace ftxui;
    if (projetos.empty()) {
        boxesProjetos.clear();
        string msg = ehGestor()
            ? "Nenhum projeto ainda. Pressione n para criar o primeiro."
            : "Nenhum projeto disponivel. Peca a um gestor para criar.";
        return bordaPadrao(
            vbox({
                text(tema.symLogo) | bold | color(tema.foco) | center,
                text(msg) | color(tema.textoSuave) | center
            }) | bgcolor(tema.superficieColuna) | size(WIDTH, GREATER_THAN, 50),
            tema) | color(tema.borda) | center | flex;
    }

    boxesProjetos.resize(projetos.size());
    Elements linhas;
    linhas.push_back(hbox({
        text("  ID      ") | size(WIDTH, EQUAL, 10),
        text("NOME             ") | size(WIDTH, EQUAL, 18),
        text("INICIO             ") | size(WIDTH, EQUAL, 19),
        text("TERMINO") | flex
    }) | bold | color(tema.textoSuave) | bgcolor(tema.superficieHeader));
    linhas.push_back(separator() | color(tema.bordaSuave));

    for (size_t i = 0; i < projetos.size(); ++i) {
        bool sel = (static_cast<int>(i) == selProjeto);
        const Projeto& p = projetos[i].projeto;
        string ini = p.getInicio().getValor();
        string fim = p.getTermino().getValor();
        if (ini.empty()) ini = tema.symTraco;
        if (fim.empty()) fim = tema.symTraco;

        string pref = sel ? (tema.symSel + " ") : "  ";
        auto row = hbox({
            text(pref + p.getIdentificador().getValor()) | size(WIDTH, EQUAL, 10) | color(sel ? tema.foco : tema.textoSuave),
            text(truncarTexto(p.getNome().getNome(), 16, tema)) | size(WIDTH, EQUAL, 18),
            text(ini) | size(WIDTH, EQUAL, 19),
            text(fim) | flex
        }) | reflect(boxesProjetos[i]);

        if (sel) {
            row = row | bold | color(tema.selecionadoTexto) | bgcolor(tema.selecionadoFundo) | focus;
        } else {
            row = row | color(tema.texto);
        }
        linhas.push_back(row);
    }

    auto tabela = bordaPadrao(
        vbox(std::move(linhas)) | yframe | flex | bgcolor(tema.superficieColuna),
        tema) | color(tema.foco);

    const auto& atual = projetos[selProjeto];
    auto detalhes = bordaPadrao(
        hbox({
            text(" " + tema.symBarraEsq + " ") | color(tema.foco),
            vbox({
                hbox({
                    text(atual.projeto.getIdentificador().getValor() + " " + atual.projeto.getNome().getNome()) | bold | color(tema.texto),
                    filler(),
                    text("Gestor: @" + atual.gestor + " ") | color(tema.textoSuave)
                }),
                text(atual.projeto.getDescricao().getValor()) | color(tema.textoSuave)
            }) | flex
        }) | bgcolor(tema.superficieCartao),
        tema) | color(tema.bordaSuave);

    return vbox({tabela | flex, detalhes}) | flex;
}

ftxui::Element TuiApp::renderQuadros() {
    using namespace ftxui;
    if (quadros.empty()) {
        boxesQuadros.clear();
        string msg = ehGestor()
            ? "Este projeto nao tem quadros. Pressione n para criar."
            : "Este projeto nao tem quadros.";
        return bordaPadrao(
            vbox({
                text(tema.symLogo) | bold | color(tema.foco) | center,
                text(msg) | color(tema.textoSuave) | center
            }) | bgcolor(tema.superficieColuna) | size(WIDTH, GREATER_THAN, 50),
            tema) | color(tema.borda) | center | flex;
    }

    boxesQuadros.resize(quadros.size());
    Elements linhas;
    linhas.push_back(hbox({
        text("  ID      ") | size(WIDTH, EQUAL, 10),
        text("NOME              ") | size(WIDTH, EQUAL, 18),
        text("A FAZER ") | size(WIDTH, EQUAL, 9) | color(tema.colAFazer),
        text("FAZENDO ") | size(WIDTH, EQUAL, 9) | color(tema.colFazendo),
        text("FEITO ") | size(WIDTH, EQUAL, 7) | color(tema.colFeito),
        text("LIMITE WIP") | flex
    }) | bold | color(tema.textoSuave) | bgcolor(tema.superficieHeader));
    linhas.push_back(separator() | color(tema.bordaSuave));

    for (size_t i = 0; i < quadros.size(); ++i) {
        bool sel = (static_cast<int>(i) == selQuadro);
        const auto& q = quadros[i];
        int lim = q.quadro.getLimite().getLimite();
        string pref = sel ? (tema.symSel + " ") : "  ";

        auto row = hbox({
            text(pref + q.quadro.getIdentificador().getValor()) | size(WIDTH, EQUAL, 10) | color(sel ? tema.foco : tema.textoSuave),
            text(truncarTexto(q.quadro.getNome().getNome(), 16, tema)) | size(WIDTH, EQUAL, 18),
            text(to_string(q.aFazer)) | size(WIDTH, EQUAL, 9) | color(tema.colAFazer),
            text(to_string(q.fazendo)) | size(WIDTH, EQUAL, 9) | color(tema.colFazendo),
            text(to_string(q.feito)) | size(WIDTH, EQUAL, 7) | color(tema.colFeito),
            renderBarraWip(q.fazendo, lim, tema) | flex
        }) | reflect(boxesQuadros[i]);

        if (sel) {
            row = row | bold | color(tema.selecionadoTexto) | bgcolor(tema.selecionadoFundo) | focus;
        } else {
            row = row | color(tema.texto);
        }
        linhas.push_back(row);
    }

    return bordaPadrao(
        vbox(std::move(linhas)) | yframe | flex | bgcolor(tema.superficieColuna),
        tema) | color(tema.foco) | flex;
}

ftxui::Element TuiApp::renderKanban() {
    using namespace ftxui;
    bool compacto = screen.dimx() < 100;

    int totalCartoes = static_cast<int>(colunas[0].size() + colunas[1].size() + colunas[2].size());
    int concluidos = static_cast<int>(colunas[2].size());

    // Barra superior de resumo do quadro (Progresso, WIP, KPIs de fluxo)
    auto barraMetricas = bordaPadrao(
        hbox({
            text(" "),
            renderBarraProgresso(concluidos, totalCartoes, tema),
            text("   ") | color(tema.borda),
            separator() | color(tema.bordaSuave),
            text("   "),
            renderBarraWip(wipAtual, quadroAtualLimite, tema),
            filler(),
            text("Ciclo ") | color(tema.textoSuave),
            text(formatarMinutos(temCicloMedio, cicloMedio, tema)) | bold | color(tema.texto),
            text("  " + tema.symSep + "  ") | color(tema.borda),
            text("Lead ") | color(tema.textoSuave),
            text(formatarMinutos(temLeadMedio, leadMedio, tema)) | bold | color(tema.texto),
            text(" ")
        }) | bgcolor(tema.superficieHeader),
        tema) | color(tema.bordaSuave);

    const char* titulos[3] = {"A FAZER", "FAZENDO", "FEITO"};
    string iconesCol[3] = {tema.symColAFazer, tema.symColFazendo, tema.symColFeito};
    Color coresCol[3] = {tema.colAFazer, tema.colFazendo, tema.colFeito};
    Elements colsEl;

    for (int c = 0; c < 3; ++c) {
        if (c > 0) {
            colsEl.push_back(text(" "));
        }
        bool focada = (colAtiva == c);
        bool wipCheio = (c == 1 && wipAtual >= quadroAtualLimite);
        Color corAcento = wipCheio ? tema.aviso : coresCol[c];

        string contagem = (c == 1)
            ? (to_string(colunas[c].size()) + "/" + to_string(quadroAtualLimite))
            : to_string(colunas[c].size());

        // Cabecalho estilo raia Kanban (icone + titulo + badge de contagem)
        auto headerCol = hbox({
            text(" " + iconesCol[c] + " ") | color(corAcento) | bold,
            text(titulos[c]) | bold | color(focada ? tema.selecionadoTexto : corAcento),
            filler(),
            text(" " + contagem + " ") | bold |
                color(wipCheio ? tema.aviso : corAcento) |
                bgcolor(tema.teclaFundo),
            text(" ")
        }) | bgcolor(focada ? tema.selecionadoFundo : tema.superficieHeader);

        // Faixa fina colorida abaixo do cabecalho da coluna (largura fluida)
        auto faixaCor = (tema.utf8 ? separatorHeavy() : separator()) | color(corAcento);

        boxesCartoes[c].resize(colunas[c].size());
        Elements cards;
        if (colunas[c].empty()) {
            string dicaVazio = (c == 0 && ehGestor())
                ? "Pressione n para criar"
                : "Mova um cartao com m";
            cards.push_back(text(""));
            cards.push_back(text(iconesCol[c]) | color(tema.borda) | center);
            cards.push_back(text("Nenhum cartao") | color(tema.textoSuave) | center);
            cards.push_back(text(dicaVazio) | color(tema.desabilitado) | center);
            cards.push_back(text(""));
        } else {
            for (size_t i = 0; i < colunas[c].size(); ++i) {
                bool sel = (selCol[c] == static_cast<int>(i));
                bool sendoArrastado = (arrastando && arrasteCol == c && arrasteIdx == static_cast<int>(i));
                auto cardEl = renderCartao(
                    colunas[c][i].cartao,
                    colunas[c][i].emailDev,
                    sel,
                    focada,
                    colunas[c][i].cicloMin,
                    colunas[c][i].temCiclo,
                    compacto,
                    tema);
                if (sendoArrastado) {
                    cardEl = cardEl | color(tema.aviso);
                }
                if (sel && focada) cardEl = cardEl | focus;
                cards.push_back(cardEl | reflect(boxesCartoes[c][i]));
            }
        }

        auto listaScroll = vbox(std::move(cards)) | yframe | flex;
        auto corpoCol = vbox({
            headerCol,
            faixaCor,
            listaScroll | flex
        }) | bgcolor(tema.superficieColuna);

        Color corBordaCol = focada ? tema.foco : tema.borda;
        if (arrastando && arrasteHoverCol == c) {
            corBordaCol = (c == arrasteCol + 1) ? tema.sucesso : tema.aviso;
        }
        auto colBox = bordaPadrao(corpoCol, tema) |
                      color(corBordaCol) |
                      reflect(boxesColunas[c]) | flex;
        colsEl.push_back(colBox);
    }

    return vbox({barraMetricas, hbox(std::move(colsEl)) | flex}) | flex;
}

ftxui::Element TuiApp::renderUsuarios() {
    using namespace ftxui;
    boxesUsuarios.resize(listaEmails.size());
    Elements listaEl;
    for (size_t i = 0; i < listaEmails.size(); ++i) {
        bool sel = (static_cast<int>(i) == selUsuario);
        string label = listaEmails[i];
        if (label == emailLogado.getEmail()) label += " (voce)";
        string pref = sel ? (tema.symSel + " ") : "  ";
        auto row = text(pref + label) | reflect(boxesUsuarios[i]);
        if (sel) {
            row = row | bold | color(tema.selecionadoTexto) | bgcolor(tema.selecionadoFundo) | focus;
        } else {
            row = row | color(tema.texto);
        }
        listaEl.push_back(row);
    }

    auto headerLista = hbox({
        text(" " + tema.symColFeito + " ") | color(tema.foco),
        text("PESSOAS") | bold | color(usuFocoLista ? tema.selecionadoTexto : tema.foco),
        filler(),
        text(" " + to_string(listaEmails.size()) + " ") | bold | color(tema.foco) | bgcolor(tema.teclaFundo),
        text(" ")
    }) | bgcolor(usuFocoLista ? tema.selecionadoFundo : tema.superficieHeader);

    auto painelEsq = bordaPadrao(
        vbox({
            headerLista,
            separator() | color(tema.bordaSuave),
            vbox(std::move(listaEl)) | yframe | flex
        }) | bgcolor(tema.superficieColuna),
        tema) | color(usuFocoLista ? tema.foco : tema.borda) |
        reflect(boxUsuariosLista) | size(WIDTH, EQUAL, 34);

    bool ehProprio = temPessoaSelecionada &&
                     (pessoaSelecionada.getEmail().getEmail() == emailLogado.getEmail());
    bool perfilFocado = !usuFocoLista;

    string tituloDir = !temPessoaSelecionada ? "PERFIL"
                       : (ehProprio ? "MEU PERFIL" : "DADOS DA PESSOA");
    auto headerDir = hbox({
        text(" " + tema.symLogo + " ") | color(ehProprio ? tema.colFeito : tema.textoSuave),
        text(tituloDir) | bold | color(perfilFocado ? tema.selecionadoTexto : tema.texto),
        filler()
    }) | bgcolor(perfilFocado ? tema.selecionadoFundo : tema.superficieHeader);

    Element conteudoDir;
    if (!temPessoaSelecionada) {
        conteudoDir = text("Selecione uma pessoa.") | color(tema.textoSuave) | center | flex;
    } else if (ehProprio) {
        Element campoPapel = ehGestor()
            ? compUsuarios->ChildAt(2)->Render()
            : text(pessoaSelecionada.getPapel().getPapel()) | color(tema.desabilitado);

        conteudoDir = vbox({
            text(""),
            renderCampoForm("E-mail", text(emailLogado.getEmail() + " (fixo)") | color(tema.textoSuave), "", "", tema),
            text(""),
            renderCampoForm("Nome", compUsuarios->ChildAt(0)->Render(), "1-15 letras sem acento", usuErroNome, tema),
            text(""),
            renderCampoForm("Senha", compUsuarios->ChildAt(1)->Render(), "5 chars (deixe vazio p/ manter)", usuErroSenha, tema),
            text(""),
            renderCampoForm("Papel", campoPapel, "", "", tema),
            text(""),
            compUsuarios->ChildAt(3)->Render(),
            filler()
        }) | yframe | flex;
    } else {
        conteudoDir = vbox({
            text(""),
            renderCampoForm("E-mail", text(pessoaSelecionada.getEmail().getEmail()) | color(tema.texto), "", "", tema),
            text(""),
            renderCampoForm("Nome", text(pessoaSelecionada.getNome().getNome()) | color(tema.texto), "", "", tema),
            text(""),
            renderCampoForm("Papel", text(pessoaSelecionada.getPapel().getPapel()) | color(tema.texto), "", "", tema),
            text(""),
            text(" Edicao e exclusao permitidas apenas na propria conta.") | color(tema.textoSuave),
            filler()
        }) | flex;
    }

    auto painelDir = bordaPadrao(
        vbox({
            headerDir,
            separator() | color(tema.bordaSuave),
            hbox({text(" "), conteudoDir | flex, text(" ")}) | flex
        }) | bgcolor(tema.superficieCartao),
        tema) | color(perfilFocado ? tema.foco : tema.borda) |
        reflect(boxUsuariosPerfil) | flex;

    return hbox({painelEsq, text(" "), painelDir}) | flex;
}

ftxui::Element TuiApp::renderModalAjuda() {
    return renderModalAjudaContextual(static_cast<int>(telaAnteriorAjuda),
                                      ehGestor(),
                                      logado,
                                      abaAjuda,
                                      compAjuda->ChildAt(0),
                                      compAjuda->ChildAt(1),
                                      compAjuda->ChildAt(2),
                                      screen.dimx(),
                                      tema);
}

ftxui::Element TuiApp::renderModalMetricas() {
    using namespace ftxui;
    string vazioInfo = tema.symTraco + " (nenhum cartao concluido)";
    string txtCiclo = temCicloMedio ? formatarMinutos(true, cicloMedio, tema) : vazioInfo;
    string txtLead = temLeadMedio ? formatarMinutos(true, leadMedio, tema) : vazioInfo;
    int nAFazer = static_cast<int>(colunas[0].size());
    int nFazendo = static_cast<int>(colunas[1].size());
    int nFeito = static_cast<int>(colunas[2].size());
    int total = nAFazer + nFazendo + nFeito;

    auto resumoCols = hbox({
        text(" " + tema.symColAFazer + " A Fazer: " + to_string(nAFazer) + " ") | color(tema.colAFazer) | bold,
        filler(),
        text(" " + tema.symColFazendo + " Fazendo: " + to_string(nFazendo) + " ") | color(tema.colFazendo) | bold,
        filler(),
        text(" " + tema.symColFeito + " Feito: " + to_string(nFeito) + " ") | color(tema.colFeito) | bold
    });

    int largMet = min(60, max(44, (screen.dimx() * 90) / 100));
    return bordaModal(vbox({
        text(" " + tema.symLogo + " Metricas do Quadro ") | bold | color(tema.foco) | center,
        separator() | color(tema.bordaSuave),
        renderCampoForm("Quadro", text(quadroAtualId + " " + quadroAtualNome) | bold | color(tema.texto), "", "", tema),
        text(""),
        resumoCols,
        text(""),
        renderBarraProgresso(nFeito, total, tema),
        text(""),
        renderCampoForm("WIP atual", renderBarraWip(wipAtual, quadroAtualLimite, tema), "", "", tema),
        text(""),
        renderCampoForm("Ciclo medio", text(txtCiclo) | color(tema.texto), "", "", tema),
        renderCampoForm("Lead medio", text(txtLead) | color(tema.texto), "", "", tema),
        text(""),
        compBotaoFecharModal->Render() | center
    }) | size(WIDTH, EQUAL, largMet), tema) | color(tema.foco) | bgcolor(tema.fundoModal);
}

ftxui::Element TuiApp::renderModalTesteFumaca() {
    using namespace ftxui;
    Elements linhas;
    istringstream iss(smokeSaida);
    string l;
    while (getline(iss, l)) {
        Color c = tema.texto;
        if (l.find("[OK]") != string::npos) c = tema.sucesso;
        else if (l.find("[FALHA]") != string::npos) c = tema.erro;
        linhas.push_back(text(l) | color(c));
    }
    return bordaModal(vbox({
        text(" " + tema.symLogo + " Teste de Fumaca ") | bold | color(tema.foco) | center,
        separator() | color(tema.bordaSuave),
        vbox(std::move(linhas)) | yframe | size(HEIGHT, LESS_THAN, max(10, screen.dimy() - 8)),
        text(""),
        compBotaoFecharModal->Render() | center
    }) | size(WIDTH, EQUAL, min(74, max(50, screen.dimx() - 4))), tema) |
           color(tema.foco) | bgcolor(tema.fundoModal);
}

ftxui::Element TuiApp::renderModalAtual() {
    using namespace ftxui;
    int larg = min(60, max(44, (screen.dimx() * 90) / 100));

    switch (modal) {
        case Modal::LOGIN:
            return bordaModal(vbox({
                text(" Entrar ") | bold | color(tema.foco) | center,
                separator() | color(tema.bordaSuave),
                renderCampoForm("E-mail", compLogin->ChildAt(0)->Render(), "ex.: ana@unb.br", loginErroEmail, tema),
                text(""),
                renderCampoForm("Senha", compLogin->ChildAt(1)->Render(), "5 alfanumericos", loginErroSenha, tema),
                loginErroGeral.empty() ? text("") : text(" " + tema.symErro + " " + loginErroGeral) | color(tema.erro),
                text(""),
                compLogin->ChildAt(2)->Render() | center
            }) | size(WIDTH, EQUAL, larg), tema) | color(tema.foco) | bgcolor(tema.fundoModal);

        case Modal::CADASTRO:
            return bordaModal(vbox({
                text(" Criar conta ") | bold | color(tema.foco) | center,
                separator() | color(tema.bordaSuave),
                renderCampoForm("E-mail", compCadastro->ChildAt(0)->Render(), "minusculas, ponto, hifen", cadErroEmail, tema),
                renderCampoForm("Nome", compCadastro->ChildAt(1)->Render(), "1-15 letras sem acento", cadErroNome, tema),
                renderCampoForm("Senha", compCadastro->ChildAt(2)->Render(), "5 chars, letra+numero", cadErroSenha, tema),
                renderCampoForm("Papel", compCadastro->ChildAt(3)->Render(), "", "", tema),
                cadErroGeral.empty() ? text("") : text(" " + tema.symErro + " " + cadErroGeral) | color(tema.erro),
                text(""),
                compCadastro->ChildAt(4)->Render() | center
            }) | size(WIDTH, EQUAL, larg), tema) | color(tema.foco) | bgcolor(tema.fundoModal);

        case Modal::FORM_PROJETO:
            return bordaModal(vbox({
                text(projModoEdicao ? " Editar projeto " : " Novo projeto ") | bold | color(tema.foco) | center,
                separator() | color(tema.bordaSuave),
                renderCampoForm("ID",
                    projModoEdicao ? (text(projId + " (fixo)") | color(tema.textoSuave))
                                   : compProjeto->ChildAt(0)->Render(),
                    "3 letras + 3 digitos", projErroId, tema),
                renderCampoForm("Nome", compProjeto->ChildAt(1)->Render(), "1-15 letras", projErroNome, tema),
                renderCampoForm("Descricao", compProjeto->ChildAt(2)->Render(), "1-30, Maiuscula...ponto.", projErroDesc, tema),
                renderCampoForm("Inicio", compProjeto->ChildAt(3)->Render(), "05-MAR-2026-08:00", projErroInicio, tema),
                renderCampoForm("Termino", compProjeto->ChildAt(4)->Render(), "30-JUN-2026-18:00", projErroTermino, tema),
                projErroGeral.empty() ? text("") : text(" " + tema.symErro + " " + projErroGeral) | color(tema.erro),
                text(""),
                compProjeto->ChildAt(5)->Render() | center
            }) | size(WIDTH, EQUAL, larg), tema) | color(tema.foco) | bgcolor(tema.fundoModal);

        case Modal::FORM_QUADRO:
            return bordaModal(vbox({
                text(qdrModoEdicao ? " Editar quadro " : " Novo quadro ") | bold | color(tema.foco) | center,
                separator() | color(tema.bordaSuave),
                renderCampoForm("ID",
                    qdrModoEdicao ? (text(qdrId + " (fixo)") | color(tema.textoSuave))
                                  : compQuadro->ChildAt(0)->Render(),
                    "3 letras + 3 digitos", qdrErroId, tema),
                renderCampoForm("Nome", compQuadro->ChildAt(1)->Render(), "1-15 letras", qdrErroNome, tema),
                renderCampoForm("Limite WIP", compQuadro->ChildAt(2)->Render(), "1 a 25", qdrErroLimite, tema),
                qdrErroGeral.empty() ? text("") : text(" " + tema.symErro + " " + qdrErroGeral) | color(tema.erro),
                text(""),
                compQuadro->ChildAt(3)->Render() | center
            }) | size(WIDTH, EQUAL, larg), tema) | color(tema.foco) | bgcolor(tema.fundoModal);

        case Modal::FORM_CARTAO: {
            Elements corpo;

            if (ehGestor()) {
                corpo.push_back(renderCampoForm("ID",
                    crtModoCriacao ? compCartao->ChildAt(0)->Render()
                                   : (text(crtId + " (fixo)") | color(tema.textoSuave)),
                    "3 letras + 3 digitos", crtErroId, tema));
                corpo.push_back(renderCampoForm("Nome", compCartao->ChildAt(1)->Render(), "1-15 letras", crtErroNome, tema));
                corpo.push_back(renderCampoForm("Descricao", compCartao->ChildAt(2)->Render(), "Maiuscula...ponto.", crtErroDesc, tema));
                corpo.push_back(renderCampoForm("Prioridade", compCartao->ChildAt(3)->Render(), "", "", tema));
                corpo.push_back(renderCampoForm("Tamanho", compCartao->ChildAt(4)->Render(), "", "", tema));
                if (crtModoCriacao) {
                    corpo.push_back(renderCampoForm("Desenvolvedor",
                        compCartao->ChildAt(5)->Render() | yframe | size(HEIGHT, LESS_THAN, 5), "", "", tema));
                } else {
                    corpo.push_back(renderCampoForm("Desenvolvedor", text("@" + crtDevLeitura) | color(tema.textoSuave), "", "", tema));
                }
            } else {
                corpo.push_back(renderCampoForm("ID", text(crtId) | color(tema.desabilitado), "", "", tema));
                corpo.push_back(renderCampoForm("Nome", text(crtNome) | color(tema.desabilitado), "", "", tema));
                corpo.push_back(renderCampoForm("Descricao", text(crtDesc) | color(tema.desabilitado), "", "", tema));
                corpo.push_back(renderCampoForm("Prioridade", text(OPCOES_PRIO[crtPrioIdx]) | color(tema.desabilitado), "", "", tema));
                corpo.push_back(renderCampoForm("Tamanho", text(OPCOES_TAM[crtTamIdx]) | color(tema.desabilitado), "", "", tema));
                corpo.push_back(renderCampoForm("Desenvolvedor", text("@" + crtDevLeitura) | color(tema.desabilitado), "", "", tema));
            }

            if (!crtModoCriacao) {
                corpo.push_back(text(" -- Somente leitura --") | color(tema.textoSuave));
                corpo.push_back(renderCampoForm("Estado", text(crtEstado) | color(tema.textoSuave), "", "", tema));
                corpo.push_back(renderCampoForm("Entrada", text(crtEntrada) | color(tema.textoSuave), "", "", tema));
                corpo.push_back(renderCampoForm("Inicio", text(crtInicio) | color(tema.textoSuave), "", "", tema));
                corpo.push_back(renderCampoForm("Termino", text(crtTermino) | color(tema.textoSuave), "", "", tema));
                corpo.push_back(renderCampoForm("Ciclo / Lead", text(crtCicloLead) | color(tema.textoSuave), "", "", tema));
            }
            if (!crtErroGeral.empty()) {
                corpo.push_back(text(" " + tema.symErro + " " + crtErroGeral) | color(tema.erro));
            }
            int maxAltCorpo = max(10, screen.dimy() - 8);
            return bordaModal(vbox({
                text(crtModoCriacao ? " Novo cartao " : (" Cartao " + crtId + " ")) |
                    bold | color(tema.foco) | center,
                separator() | color(tema.bordaSuave),
                vbox(std::move(corpo)) | yframe | size(HEIGHT, LESS_THAN, maxAltCorpo),
                text(""),
                compCartao->ChildAt(6)->Render() | center
            }) | size(WIDTH, EQUAL, larg), tema) |
                   color(tema.foco) | bgcolor(tema.fundoModal);
        }

        case Modal::METRICAS:
            return renderModalMetricas();
        case Modal::AJUDA:
            return renderModalAjuda();
        case Modal::TUTORIAL:
            return renderModalTutorial(tutorial, ehGestor(), compTutorial, screen.dimx(), tema);
        case Modal::TESTE_FUMACA:
            return renderModalTesteFumaca();
        case Modal::CONFIRMAR:
            return bordaModal(vbox({
                text(" " + confTitulo + " ") | bold | color(tema.aviso) | center,
                separator() | color(tema.bordaSuave),
                text(confSubtitulo) | color(tema.texto) | center,
                text("Esta acao nao pode ser desfeita.") | color(tema.textoSuave) | center,
                text(""),
                compConfirmar->Render() | center
            }) | size(WIDTH, EQUAL, 44), tema) | color(tema.foco) | bgcolor(tema.fundoModal);
        case Modal::NENHUM:
            return ftxui::text("");
    }
    return ftxui::text("");
}

ftxui::Element TuiApp::renderTelaAtual() {
    using namespace ftxui;
    atualizarExpiracaoMensagem();
    activeTab = indiceTabAtivo();

    if (screen.dimx() < 80 || screen.dimy() < 24) {
        return text("Aumente o terminal (min. 80x24)") | bold | color(tema.aviso) | center;
    }

    bool estreito = screen.dimx() < 96;
    string breadcrumb = "Kanban";
    vector<pair<string, string>> atalhos;
    Element corpo;

    switch (tela) {
        case Tela::BOAS_VINDAS:
            corpo = renderBoasVindas();
            atalhos = {{"Setas", "escolher"}, {"Enter", "confirmar"}, {"d", "demo"}, {"F1", "ajuda"}, {"Ctrl+Q", "sair"}};
            break;
        case Tela::PROJETOS:
            breadcrumb += " " + tema.symSetaDir + " Projetos";
            corpo = renderProjetos();
            if (ehGestor()) {
                atalhos = estreito
                    ? vector<pair<string, string>>{{"Enter", "abrir"}, {"n/e/x", "CRUD"}, {"F1", "ajuda"}, {"Esc", "sair"}}
                    : vector<pair<string, string>>{{"Enter", "abrir"}, {"n", "novo"}, {"e", "editar"}, {"x", "excluir"}, {"F3", "tutorial"}, {"F1", "ajuda"}, {"Esc", "sair"}};
            } else {
                atalhos = {{"Enter", "abrir"}, {"F2", "usuarios"}, {"F3", "tutorial"}, {"F1", "ajuda"}, {"Ctrl+L", "deslogar"}};
            }
            break;
        case Tela::QUADROS:
            breadcrumb += " " + tema.symSetaDir + " " + projetoAtualId + " " + projetoAtualNome;
            corpo = renderQuadros();
            if (ehGestor()) {
                atalhos = estreito
                    ? vector<pair<string, string>>{{"Enter", "abrir"}, {"n/e/x", "CRUD"}, {"F2", "usuarios"}, {"Esc", "voltar"}}
                    : vector<pair<string, string>>{{"Enter", "abrir"}, {"n", "novo"}, {"e", "editar"}, {"x", "excluir"}, {"F2", "usuarios"}, {"Esc", "voltar"}};
            } else {
                atalhos = {{"Enter", "abrir"}, {"F2", "usuarios"}, {"F1", "ajuda"}, {"Esc", "voltar"}};
            }
            break;
        case Tela::KANBAN:
            breadcrumb += " " + tema.symSetaDir + " " + projetoAtualId + " " +
                          tema.symSetaDir + " " + quadroAtualId + " " + quadroAtualNome;
            corpo = renderKanban();
            if (arrastando) {
                atalhos = {{"Soltar", "mover para proxima coluna"}, {"Esc", "cancelar"}};
            } else if (ehGestor()) {
                atalhos = estreito
                    ? vector<pair<string, string>>{{"Setas", "nav"}, {"m", "mover"}, {"Enter", "abrir"}, {"n/e/x", "CRUD"}, {"i", "metricas"}, {"Esc", "voltar"}}
                    : vector<pair<string, string>>{{"Setas", "nav"}, {"m", "mover"}, {"Enter", "abrir"}, {"n", "novo"}, {"e", "editar"}, {"x", "excluir"}, {"i", "metricas"}, {"Esc", "voltar"}};
            } else {
                atalhos = {{"Setas", "nav"}, {"m", "mover"}, {"Enter", "abrir"}, {"i", "metricas"}, {"F1", "ajuda"}, {"Esc", "voltar"}};
            }
            break;
        case Tela::USUARIOS:
            breadcrumb += " " + tema.symSetaDir + " Usuarios";
            corpo = renderUsuarios();
            atalhos = usuFocoLista
                ? vector<pair<string, string>>{{"Tab", "editar perfil"}, {"Setas", "escolher"}, {"Esc", "voltar"}}
                : vector<pair<string, string>>{{"Tab", "lista"}, {"Ctrl+S", "salvar perfil"}, {"Esc", "voltar"}};
            break;
    }

    if (modal != Modal::NENHUM) {
        if (modal == Modal::LOGIN) {
            atalhos = {{"Tab", "campo"}, {"Enter", "entrar"}, {"Esc", "voltar"}};
        } else if (modal == Modal::FORM_CARTAO && !ehGestor()) {
            atalhos = {{"Tab", "botao"}, {"Enter", "executar"}, {"Esc", "fechar"}};
        } else if (modal == Modal::CADASTRO || modal == Modal::FORM_PROJETO ||
                   modal == Modal::FORM_QUADRO || modal == Modal::FORM_CARTAO) {
            atalhos = {{"Tab", "campo"}, {"Ctrl+S", "salvar"}, {"Esc", "cancelar"}};
        } else if (modal == Modal::CONFIRMAR) {
            atalhos = {{"Setas", "escolher"}, {"Enter", "confirmar"}, {"Esc", "cancelar"}};
        } else if (modal == Modal::AJUDA) {
            atalhos = {{"Tab", "aba"}, {"Enter", "selecionar"}, {"Esc", "fechar"}};
        } else if (modal == Modal::TUTORIAL) {
            atalhos = {{"Setas", "escolher"}, {"Enter", "confirmar"}, {"Esc", "pular"}};
        } else {
            atalhos = {{"Esc", "fechar"}};
        }
    }

    Elements estrutura;
    estrutura.push_back(renderCabecalho(breadcrumb, logado ? emailLogado.getEmail() : "",
                                        logado ? papelLogado.getPapel() : "", tema));
    if (logado && tutorial.ativo) {
        estrutura.push_back(renderBannerTutorial(tutorial, ehGestor(), tema));
    }
    estrutura.push_back(corpo | flex);
    estrutura.push_back(renderBarraMensagem(msgTipo, msgTexto, tema));
    estrutura.push_back(separator() | color(tema.bordaSuave));
    estrutura.push_back(renderRodapeAtalhos(atalhos, tema));

    auto base = vbox(std::move(estrutura)) | bgcolor(tema.fundo);

    if (modal != Modal::NENHUM) {
        return dbox({
            base | dim,
            renderModalAtual() | clear_under | center
        });
    }
    return base;
}

// ---------------------------------------------------------------------------
// Tratamento de eventos
// ---------------------------------------------------------------------------

bool TuiApp::tratarEventoBoasVindas(ftxui::Event ev) {
    if (ev == ftxui::Event::ArrowUp || ev == ftxui::Event::Character('k')) {
        selBoasVindas = (selBoasVindas + 3) % 4;
        return true;
    }
    if (ev == ftxui::Event::ArrowDown || ev == ftxui::Event::Character('j')) {
        selBoasVindas = (selBoasVindas + 1) % 4;
        return true;
    }
    if (ev == ftxui::Event::Return) {
        if (selBoasVindas == 0) abrirLogin();
        else if (selBoasVindas == 1) abrirCadastro();
        else if (selBoasVindas == 2) acaoCarregarDemo();
        else {
            abrirConfirmacao(AcaoConfirmar::SAIR_PROGRAMA, "Sair do Kanban?",
                             "Encerrar a aplicacao.", " Sair ");
        }
        return true;
    }
    if (ev == ftxui::Event::Character('d') || ev == ftxui::Event::Character('D')) {
        acaoCarregarDemo();
        return true;
    }
    if (ev == ftxui::Event::Character('T') || ev == ftxui::Event::Character('t')) {
        rodarTesteFumaca();
        return true;
    }
    return false;
}

bool TuiApp::tratarEventoProjetos(ftxui::Event ev) {
    if (ev == ftxui::Event::ArrowUp || ev == ftxui::Event::Character('k')) {
        if (!projetos.empty()) selProjeto = (selProjeto > 0) ? selProjeto - 1 : 0;
        return true;
    }
    if (ev == ftxui::Event::ArrowDown || ev == ftxui::Event::Character('j')) {
        if (!projetos.empty() && selProjeto + 1 < static_cast<int>(projetos.size())) selProjeto++;
        return true;
    }
    if (ev == ftxui::Event::Return && !projetos.empty()) {
        projetoAtualId = projetos[selProjeto].projeto.getIdentificador().getValor();
        projetoAtualNome = projetos[selProjeto].projeto.getNome().getNome();
        selQuadro = 0;
        carregarQuadros();
        tela = Tela::QUADROS;
        return true;
    }
    if (ehMouseClique(ev)) {
        for (size_t i = 0; i < boxesProjetos.size() && i < projetos.size(); ++i) {
            if (contemPonto(boxesProjetos[i], ev.mouse().x, ev.mouse().y)) {
                auto agora = chrono::steady_clock::now();
                bool duplo = (ultimoCliqueTela == Tela::PROJETOS &&
                              ultimoCliqueIdx == static_cast<int>(i)) &&
                             (agora - ultimoCliqueTempo < chrono::milliseconds(400));
                selProjeto = static_cast<int>(i);
                ultimoCliqueTela = Tela::PROJETOS;
                ultimoCliqueIdx = selProjeto;
                ultimoCliqueTempo = agora;
                if (duplo) {
                    projetoAtualId = projetos[selProjeto].projeto.getIdentificador().getValor();
                    projetoAtualNome = projetos[selProjeto].projeto.getNome().getNome();
                    selQuadro = 0;
                    carregarQuadros();
                    tela = Tela::QUADROS;
                }
                return true;
            }
        }
    }
    if (ev == ftxui::Event::Character('r')) {
        carregarProjetos();
        definirMensagem(TipoMensagem::SUCESSO, "Projetos atualizados.");
        return true;
    }
    if (ehGestor()) {
        if (ev == ftxui::Event::Character('n')) { abrirFormProjeto(false); return true; }
        if (ev == ftxui::Event::Character('e')) { abrirFormProjeto(true); return true; }
        if ((ev == ftxui::Event::Character('x') || ev == ftxui::Event::Delete) && !projetos.empty()) {
            abrirConfirmacao(AcaoConfirmar::EXCLUIR_PROJETO, "Excluir projeto?",
                             projetos[selProjeto].projeto.getIdentificador().getValor() + " " +
                             projetos[selProjeto].projeto.getNome().getNome(),
                             " Excluir ");
            return true;
        }
    }
    if (ev == ftxui::Event::Escape) {
        abrirConfirmacao(AcaoConfirmar::DESLOGAR, "Sair da conta?",
                         emailLogado.getEmail(), " Deslogar ");
        return true;
    }
    return false;
}

bool TuiApp::tratarEventoQuadros(ftxui::Event ev) {
    if (ev == ftxui::Event::ArrowUp || ev == ftxui::Event::Character('k')) {
        if (!quadros.empty()) selQuadro = (selQuadro > 0) ? selQuadro - 1 : 0;
        return true;
    }
    if (ev == ftxui::Event::ArrowDown || ev == ftxui::Event::Character('j')) {
        if (!quadros.empty() && selQuadro + 1 < static_cast<int>(quadros.size())) selQuadro++;
        return true;
    }
    if (ev == ftxui::Event::Return && !quadros.empty()) {
        quadroAtualId = quadros[selQuadro].quadro.getIdentificador().getValor();
        colAtiva = 0;
        selCol[0] = selCol[1] = selCol[2] = 0;
        carregarKanban();
        tela = Tela::KANBAN;
        return true;
    }
    if (ehMouseClique(ev)) {
        for (size_t i = 0; i < boxesQuadros.size() && i < quadros.size(); ++i) {
            if (contemPonto(boxesQuadros[i], ev.mouse().x, ev.mouse().y)) {
                auto agora = chrono::steady_clock::now();
                bool duplo = (ultimoCliqueTela == Tela::QUADROS &&
                              ultimoCliqueIdx == static_cast<int>(i)) &&
                             (agora - ultimoCliqueTempo < chrono::milliseconds(400));
                selQuadro = static_cast<int>(i);
                ultimoCliqueTela = Tela::QUADROS;
                ultimoCliqueIdx = selQuadro;
                ultimoCliqueTempo = agora;
                if (duplo) {
                    quadroAtualId = quadros[selQuadro].quadro.getIdentificador().getValor();
                    colAtiva = 0;
                    selCol[0] = selCol[1] = selCol[2] = 0;
                    carregarKanban();
                    tela = Tela::KANBAN;
                }
                return true;
            }
        }
    }
    if (ev == ftxui::Event::Character('r')) {
        carregarQuadros();
        definirMensagem(TipoMensagem::SUCESSO, "Quadros atualizados.");
        return true;
    }
    if (ehGestor()) {
        if (ev == ftxui::Event::Character('n')) { abrirFormQuadro(false); return true; }
        if (ev == ftxui::Event::Character('e')) { abrirFormQuadro(true); return true; }
        if ((ev == ftxui::Event::Character('x') || ev == ftxui::Event::Delete) && !quadros.empty()) {
            abrirConfirmacao(AcaoConfirmar::EXCLUIR_QUADRO, "Excluir quadro?",
                             quadros[selQuadro].quadro.getIdentificador().getValor() + " " +
                             quadros[selQuadro].quadro.getNome().getNome(),
                             " Excluir ");
            return true;
        }
    }
    if (ev == ftxui::Event::Escape) {
        tela = Tela::PROJETOS;
        carregarProjetos();
        return true;
    }
    return false;
}

bool TuiApp::tratarEventoKanban(ftxui::Event ev) {
    if (ev == ftxui::Event::ArrowLeft || ev == ftxui::Event::Character('h')) {
        colAtiva = (colAtiva + 2) % 3;
        return true;
    }
    if (ev == ftxui::Event::ArrowRight || ev == ftxui::Event::Character('l')) {
        colAtiva = (colAtiva + 1) % 3;
        return true;
    }
    if (ev == ftxui::Event::ArrowUp || ev == ftxui::Event::Character('k')) {
        if (!colunas[colAtiva].empty() && selCol[colAtiva] > 0) selCol[colAtiva]--;
        return true;
    }
    if (ev == ftxui::Event::ArrowDown || ev == ftxui::Event::Character('j')) {
        if (!colunas[colAtiva].empty() &&
            selCol[colAtiva] + 1 < static_cast<int>(colunas[colAtiva].size())) {
            selCol[colAtiva]++;
        }
        return true;
    }
    if (ev.is_mouse()) {
        int mx = ev.mouse().x;
        int my = ev.mouse().y;
        if (ev.mouse().button == ftxui::Mouse::WheelUp) {
            if (!colunas[colAtiva].empty() && selCol[colAtiva] > 0) selCol[colAtiva]--;
            return true;
        }
        if (ev.mouse().button == ftxui::Mouse::WheelDown) {
            if (!colunas[colAtiva].empty() &&
                selCol[colAtiva] + 1 < static_cast<int>(colunas[colAtiva].size())) {
                selCol[colAtiva]++;
            }
            return true;
        }
        if (ehMouseClique(ev)) {
            for (int c = 0; c < 3; ++c) {
                for (size_t i = 0; i < boxesCartoes[c].size() && i < colunas[c].size(); ++i) {
                    if (contemPonto(boxesCartoes[c][i], mx, my)) {
                        auto agora = chrono::steady_clock::now();
                        bool duplo = (ultimoCliqueTela == Tela::KANBAN &&
                                      ultimoCliqueCol == c &&
                                      ultimoCliqueIdx == static_cast<int>(i)) &&
                                     (agora - ultimoCliqueTempo < chrono::milliseconds(400));
                        colAtiva = c;
                        selCol[c] = static_cast<int>(i);
                        arrastando = true;
                        arrasteCol = c;
                        arrasteIdx = static_cast<int>(i);
                        arrasteHoverCol = c;
                        ultimoCliqueTela = Tela::KANBAN;
                        ultimoCliqueCol = c;
                        ultimoCliqueIdx = static_cast<int>(i);
                        ultimoCliqueTempo = agora;
                        if (duplo) {
                            resetarArraste();
                            abrirFormCartao(false);
                        }
                        return true;
                    }
                }
                if (contemPonto(boxesColunas[c], mx, my)) {
                    colAtiva = c;
                    return true;
                }
            }
        }
        if (arrastando && ev.mouse().motion == ftxui::Mouse::Pressed) {
            arrasteHoverCol = -1;
            for (int c = 0; c < 3; ++c) {
                if (contemPonto(boxesColunas[c], mx, my)) { arrasteHoverCol = c; break; }
            }
            return true;
        }
        if (ehMouseSolto(ev) && arrastando) {
            int dest = -1;
            for (int c = 0; c < 3; ++c) {
                if (contemPonto(boxesColunas[c], mx, my)) { dest = c; break; }
            }
            int orig = arrasteCol;
            int idx = arrasteIdx;
            resetarArraste();
            if (dest != -1 && dest != orig) {
                if (dest == orig + 1) {
                    moverCartaoSelecionado(orig, idx);
                } else {
                    definirMensagem(TipoMensagem::AVISO,
                                    "Cartoes so avancam: A FAZER -> FAZENDO -> FEITO.");
                }
            }
            return true;
        }
    }

    if (ev == ftxui::Event::Return && !colunas[colAtiva].empty()) {
        resetarArraste();
        abrirFormCartao(false);
        return true;
    }
    if (ev == ftxui::Event::Character('m') || ev == ftxui::Event::Character(' ')) {
        resetarArraste();
        moverCartaoSelecionado(colAtiva, selCol[colAtiva]);
        return true;
    }
    if (ev == ftxui::Event::Character('i')) {
        resetarArraste();
        modal = Modal::METRICAS;
        compBotaoFecharModal->TakeFocus();
        return true;
    }
    if (ev == ftxui::Event::Character('r')) {
        resetarArraste();
        carregarKanban();
        definirMensagem(TipoMensagem::SUCESSO, "Quadro atualizado.");
        return true;
    }
    if (ehGestor()) {
        if (ev == ftxui::Event::Character('n')) { resetarArraste(); abrirFormCartao(true); return true; }
        if (ev == ftxui::Event::Character('e') && !colunas[colAtiva].empty()) {
            resetarArraste();
            abrirFormCartao(false);
            return true;
        }
        if ((ev == ftxui::Event::Character('x') || ev == ftxui::Event::Delete) &&
            !colunas[colAtiva].empty()) {
            const auto& c = colunas[colAtiva][selCol[colAtiva]].cartao;
            abrirConfirmacao(AcaoConfirmar::EXCLUIR_CARTAO, "Excluir cartao?",
                             c.getIdentificador().getValor() + " " + c.getNome().getNome(),
                             " Excluir ");
            return true;
        }
    }
    if (ev == ftxui::Event::Escape) {
        if (arrastando) {
            resetarArraste();
            return true;
        }
        tela = Tela::QUADROS;
        carregarQuadros();
        return true;
    }
    return false;
}

bool TuiApp::tratarEventoUsuarios(ftxui::Event ev) {
    bool ehProprio = temPessoaSelecionada &&
                     (pessoaSelecionada.getEmail().getEmail() == emailLogado.getEmail());

    if (ehCtrl(ev, '\x13') && ehProprio) {
        salvarMeuPerfil();
        return true;
    }
    if (ev == ftxui::Event::Escape) {
        if (!usuFocoLista) {
            usuFocoLista = true;
            return true;
        }
        tela = telaAnteriorUsuarios;
        if (tela == Tela::PROJETOS) carregarProjetos();
        else if (tela == Tela::QUADROS) carregarQuadros();
        else if (tela == Tela::KANBAN) carregarKanban();
        return true;
    }
    if (ev == ftxui::Event::Tab && ehProprio) {
        usuFocoLista = !usuFocoLista;
        if (!usuFocoLista) {
            compUsuarios->ChildAt(0)->TakeFocus();
        }
        return true;
    }
    if (ehMouseClique(ev)) {
        int mx = ev.mouse().x;
        int my = ev.mouse().y;
        for (size_t i = 0; i < boxesUsuarios.size() && i < listaEmails.size(); ++i) {
            if (contemPonto(boxesUsuarios[i], mx, my)) {
                selUsuario = static_cast<int>(i);
                usuFocoLista = true;
                selecionarPessoaAtual();
                return true;
            }
        }
        if (ehProprio && contemPonto(boxUsuariosPerfil, mx, my)) {
            usuFocoLista = false;
            return compUsuarios->OnEvent(ev);
        }
    }
    if (!usuFocoLista && ehProprio) {
        if (compUsuarios->OnEvent(ev)) {
            validarCamposUsuario(false);
            return true;
        }
    }
    if (usuFocoLista) {
        if (ev == ftxui::Event::ArrowUp || ev == ftxui::Event::Character('k')) {
            if (!listaEmails.empty() && selUsuario > 0) {
                selUsuario--;
                selecionarPessoaAtual();
            }
            return true;
        }
        if (ev == ftxui::Event::ArrowDown || ev == ftxui::Event::Character('j')) {
            if (!listaEmails.empty() && selUsuario + 1 < static_cast<int>(listaEmails.size())) {
                selUsuario++;
                selecionarPessoaAtual();
            }
            return true;
        }
        if (ev == ftxui::Event::Return && ehProprio) {
            usuFocoLista = false;
            compUsuarios->ChildAt(0)->TakeFocus();
            return true;
        }
    }
    return false;
}

bool TuiApp::tratarEvento(ftxui::Event ev) {
    // Limpa erro anterior ao pressionar tecla nao-mouse
    if (!ev.is_mouse() && msgTipo == TipoMensagem::ERRO && !msgRecemDefinida) {
        msgTipo = TipoMensagem::NENHUMA;
        msgTexto.clear();
    }
    msgRecemDefinida = false;

    // Ctrl+Q: confirmar saida do programa em qualquer tela
    if (ehCtrl(ev, '\x11')) {
        if (modal == Modal::CONFIRMAR && acaoConfirmar == AcaoConfirmar::SAIR_PROGRAMA) {
            screen.Exit();
            return true;
        }
        abrirConfirmacao(AcaoConfirmar::SAIR_PROGRAMA, "Sair do Kanban?",
                         "Encerrar a aplicacao.", " Sair ");
        return true;
    }

    // Ctrl+L: deslogar quando autenticado
    if (ehCtrl(ev, '\x0c') && logado && modal == Modal::NENHUM) {
        abrirConfirmacao(AcaoConfirmar::DESLOGAR, "Sair da conta?",
                         emailLogado.getEmail(), " Deslogar ");
        return true;
    }

    // F1 ou '?' abre Ajuda (preserva modal anterior para nao perder formulario)
    if ((ev == ftxui::Event::F1 && modal != Modal::AJUDA) ||
        (ev == ftxui::Event::Character('?') && modal == Modal::NENHUM && tela != Tela::USUARIOS)) {
        resetarArraste();
        telaAnteriorAjuda = tela;
        modalAnteriorAjuda = modal;
        abaAjuda = AbaAjuda::ATALHOS;
        modal = Modal::AJUDA;
        compAjuda->ChildAt(0)->TakeFocus();
        return true;
    }

    // F3 abre ou controla o Tutorial
    if (ev == ftxui::Event::F3 && modal == Modal::NENHUM) {
        resetarArraste();
        abrirTutorial();
        return true;
    }

    // F2 abre Usuarios pos-login
    if (ev == ftxui::Event::F2 && logado && modal == Modal::NENHUM) {
        resetarArraste();
        telaAnteriorUsuarios = tela;
        usuFocoLista = true;
        selUsuario = 0;
        carregarUsuarios();
        tela = Tela::USUARIOS;
        return true;
    }

    // Roteamento para modal ativo
    if (modal != Modal::NENHUM) {
        if (ev == ftxui::Event::Escape) {
            if (modal == Modal::AJUDA && modalAnteriorAjuda != Modal::NENHUM) {
                modal = modalAnteriorAjuda;
                modalAnteriorAjuda = Modal::NENHUM;
            } else {
                modal = Modal::NENHUM;
            }
            return true;
        }
        if (ehCtrl(ev, '\x13')) {
            if (modal == Modal::CADASTRO) submeterCadastro();
            else if (modal == Modal::FORM_PROJETO) submeterProjeto();
            else if (modal == Modal::FORM_QUADRO) submeterQuadro();
            else if (modal == Modal::FORM_CARTAO) submeterCartao();
            return true;
        }
        if (modal == Modal::LOGIN) {
            if (ev == ftxui::Event::Return &&
                (compLogin->ChildAt(0)->Focused() || compLogin->ChildAt(1)->Focused())) {
                submeterLogin();
                return true;
            }
            bool res = compLogin->OnEvent(ev);
            validarCamposLogin(false);
            return res;
        }
        if (modal == Modal::CADASTRO) {
            bool res = compCadastro->OnEvent(ev);
            validarCamposCadastro(false);
            return res;
        }
        if (modal == Modal::FORM_PROJETO) {
            bool res = compProjeto->OnEvent(ev);
            validarCamposProjeto(false);
            return res;
        }
        if (modal == Modal::FORM_QUADRO) {
            bool res = compQuadro->OnEvent(ev);
            validarCamposQuadro(false);
            return res;
        }
        if (modal == Modal::FORM_CARTAO) {
            bool res = compCartao->OnEvent(ev);
            validarCamposCartao(false);
            return res;
        }
        if (modal == Modal::CONFIRMAR) {
            return compConfirmar->OnEvent(ev);
        }
        if (modal == Modal::AJUDA) {
            return compAjuda->OnEvent(ev);
        }
        if (modal == Modal::TUTORIAL) {
            return compTutorial->OnEvent(ev);
        }
        return compBotaoFecharModal->OnEvent(ev);
    }

    // Roteamento para tela ativa
    switch (tela) {
        case Tela::BOAS_VINDAS: return tratarEventoBoasVindas(ev);
        case Tela::PROJETOS:    return tratarEventoProjetos(ev);
        case Tela::QUADROS:     return tratarEventoQuadros(ev);
        case Tela::KANBAN:      return tratarEventoKanban(ev);
        case Tela::USUARIOS:    return tratarEventoUsuarios(ev);
    }
    return false;
}

int TuiApp::executar() {
    using namespace ftxui;

    // Container oculto que mantem os subcomponentes montados na arvore FTXUI
    auto subcomponentes = Container::Tab({
        compLogin,
        compCadastro,
        compProjeto,
        compQuadro,
        compCartao,
        compUsuarios,
        compConfirmar,
        compAjuda,
        compTutorial,
        compBotaoFecharModal
    }, &activeTab);

    auto raiz = Renderer(subcomponentes, [this] {
        return renderTelaAtual();
    }) | CatchEvent([this](Event ev) {
        return tratarEvento(ev);
    });

    screen.Loop(raiz);
    return 0;
}

/**
 * @file tui_app.h
 * @brief Aplicacao TUI principal do sistema Kanban usando FTXUI
 *
 * Orquestra todas as telas (boas-vindas, projetos, quadros, quadro Kanban,
 * usuarios) e modais (login, cadastro, formularios, metricas, ajuda,
 * confirmacoes), comunicando-se exclusivamente com as interfaces IServicos*.
 */

#ifndef KANBAN_APRESENTACAO_TUI_APP_H
#define KANBAN_APRESENTACAO_TUI_APP_H

#include <chrono>
#include <string>
#include <vector>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/screen/box.hpp>
#include "apresentacao/componentes.h"
#include "apresentacao/onboarding.h"
#include "apresentacao/tema.h"
#include "interfaces/interfaces.h"

using namespace std;

/**
 * @brief Controladora principal da interface TUI (FTXUI)
 */
class TuiApp {
  public:
    /**
     * @brief Constroi a aplicacao TUI conectada aos servicos do sistema
     * @param auth     Servico de autenticacao
     * @param pessoas  Servico de pessoas
     * @param projetos Servico de projetos
     * @param quadros  Servico de quadros
     * @param cartoes  Servico de cartoes de atividade
     */
    TuiApp(IServicosAutenticacao* auth,
           IServicosPessoas* pessoas,
           IServicosProjetos* projetos,
           IServicosQuadros* quadros,
           IServicosCartaoDeAtividade* cartoes);

    /**
     * @brief Define uma mensagem inicial a ser exibida ao abrir a TUI
     * @param tipo  Tipo da mensagem (ex.: AVISO ou ERRO de persistencia)
     * @param texto Texto da mensagem
     */
    void definirMensagemInicial(TipoMensagem tipo, const string& texto);

    /**
     * @brief Inicia o loop interativo da interface TUI em tela cheia
     * @return 0 ao encerrar normalmente
     */
    int executar();

  private:
    enum class Tela {
        BOAS_VINDAS,
        PROJETOS,
        QUADROS,
        KANBAN,
        USUARIOS
    };

    enum class Modal {
        NENHUM,
        LOGIN,
        CADASTRO,
        FORM_PROJETO,
        FORM_QUADRO,
        FORM_CARTAO,
        METRICAS,
        AJUDA,
        TUTORIAL,
        CONFIRMAR,
        TESTE_FUMACA
    };

    enum class AcaoConfirmar {
        NENHUMA,
        SAIR_PROGRAMA,
        DESLOGAR,
        EXCLUIR_PROJETO,
        EXCLUIR_QUADRO,
        EXCLUIR_CARTAO,
        EXCLUIR_CONTA
    };

    struct ItemProjeto {
        Projeto projeto;
        string gestor;
    };

    struct ItemQuadro {
        Quadro quadro;
        int aFazer = 0;
        int fazendo = 0;
        int feito = 0;
    };

    struct ItemCartao {
        CartaoDeAtividade cartao;
        string emailDev;
        double cicloMin = 0.0;
        bool temCiclo = false;
        double leadMin = 0.0;
        bool temLead = false;
    };

    // Servicos (apenas interfaces)
    IServicosAutenticacao* svcAuth = nullptr;
    IServicosPessoas* svcPessoas = nullptr;
    IServicosProjetos* svcProjetos = nullptr;
    IServicosQuadros* svcQuadros = nullptr;
    IServicosCartaoDeAtividade* svcCartoes = nullptr;

    Tema tema;
    ftxui::ScreenInteractive screen;

    // Estado de navegacao e sessao
    Tela tela = Tela::BOAS_VINDAS;
    Tela telaAnteriorAjuda = Tela::BOAS_VINDAS;
    Tela telaAnteriorUsuarios = Tela::PROJETOS;
    Modal modal = Modal::NENHUM;
    Modal modalAnteriorAjuda = Modal::NENHUM;
    int activeTab = 0;
    bool logado = false;
    Email emailLogado;
    Papel papelLogado;
    string projetoAtualId;
    string projetoAtualNome;
    string quadroAtualId;
    string quadroAtualNome;
    int quadroAtualLimite = 1;

    // Barra de mensagem
    TipoMensagem msgTipo = TipoMensagem::NENHUMA;
    string msgTexto;
    chrono::steady_clock::time_point msgExpiraEm;
    bool msgRecemDefinida = false;

    // Boas-vindas
    int selBoasVindas = 0;

    // Projetos
    vector<ItemProjeto> projetos;
    int selProjeto = 0;
    vector<ftxui::Box> boxesProjetos;

    // Quadros
    vector<ItemQuadro> quadros;
    int selQuadro = 0;
    vector<ftxui::Box> boxesQuadros;

    // Kanban (0 = A FAZER, 1 = FAZENDO, 2 = FEITO)
    vector<ItemCartao> colunas[3];
    int colAtiva = 0;
    int selCol[3] = {0, 0, 0};
    int wipAtual = 0;
    double cicloMedio = 0.0;
    bool temCicloMedio = false;
    double leadMedio = 0.0;
    bool temLeadMedio = false;
    ftxui::Box boxesColunas[3];
    vector<ftxui::Box> boxesCartoes[3];

    // Drag & drop e duplo clique no Kanban
    bool arrastando = false;
    int arrasteCol = -1;
    int arrasteIdx = -1;
    int arrasteHoverCol = -1;
    chrono::steady_clock::time_point ultimoCliqueTempo;
    Tela ultimoCliqueTela = Tela::BOAS_VINDAS;
    int ultimoCliqueCol = -1;
    int ultimoCliqueIdx = -1;

    // Usuarios
    vector<string> listaEmails;
    int selUsuario = 0;
    bool usuFocoLista = true;
    ftxui::Box boxUsuariosLista;
    ftxui::Box boxUsuariosPerfil;
    Pessoa pessoaSelecionada;
    bool temPessoaSelecionada = false;
    vector<ftxui::Box> boxesUsuarios;
    string usuNome;
    string usuSenha;
    int usuPapelIdx = 0;
    string usuErroNome;
    string usuErroSenha;
    int usuFocoAnt = -1;

    // Modal Login
    string loginEmail;
    string loginSenha;
    string loginErroEmail;
    string loginErroSenha;
    string loginErroGeral;
    int loginFocoAnt = -1;

    // Modal Cadastro
    string cadEmail;
    string cadNome;
    string cadSenha;
    int cadPapelIdx = 0;
    string cadErroEmail;
    string cadErroNome;
    string cadErroSenha;
    string cadErroGeral;
    int cadFocoAnt = -1;

    // Modal Projeto
    bool projModoEdicao = false;
    string projId;
    string projNome;
    string projDesc;
    string projInicio;
    string projTermino;
    string projErroId;
    string projErroNome;
    string projErroDesc;
    string projErroInicio;
    string projErroTermino;
    string projErroGeral;
    int projFocoAnt = -1;

    // Modal Quadro
    bool qdrModoEdicao = false;
    string qdrId;
    string qdrNome;
    string qdrLimite;
    string qdrErroId;
    string qdrErroNome;
    string qdrErroLimite;
    string qdrErroGeral;
    int qdrFocoAnt = -1;

    // Modal Cartao
    bool crtModoCriacao = false;
    string crtId;
    string crtNome;
    string crtDesc;
    int crtPrioIdx = 1; // 0=BAIXA, 1=MEDIA, 2=ALTA
    int crtTamIdx = 1;  // 0=PEQUENO, 1=MEDIO, 2=GRANDE
    vector<string> crtDevs;
    int crtDevIdx = 0;
    string crtDevLeitura;
    string crtEstado;
    string crtEntrada;
    string crtInicio;
    string crtTermino;
    string crtCicloLead;
    string crtErroId;
    string crtErroNome;
    string crtErroDesc;
    string crtErroGeral;
    int crtFocoAnt = -1;

    // Modal Confirmacao
    AcaoConfirmar acaoConfirmar = AcaoConfirmar::NENHUMA;
    string confTitulo;
    string confSubtitulo;
    string confBotaoAcao;

    // Modal Teste de Fumaca
    string smokeSaida;

    // Onboarding, Tutorial e Ajuda contextual
    EstadoTutorial tutorial;
    AbaAjuda abaAjuda = AbaAjuda::ATALHOS;

    // Componentes FTXUI
    ftxui::Component compLogin;
    ftxui::Component compCadastro;
    ftxui::Component compProjeto;
    ftxui::Component compQuadro;
    ftxui::Component compCartao;
    ftxui::Component compUsuarios;
    ftxui::Component compConfirmar;
    ftxui::Component compAjuda;
    ftxui::Component compTutorial;
    ftxui::Component compBotaoFecharModal;

    // Inicializacao de componentes
    void construirComponentes();

    // Helpers de sessao e dados
    bool ehGestor() const;
    void definirMensagem(TipoMensagem tipo, const string& texto);
    void atualizarExpiracaoMensagem();
    void carregarProjetos();
    void carregarQuadros();
    void carregarKanban();
    void carregarUsuarios();
    void selecionarPessoaAtual();
    void deslogar();

    // Acoes de negocio via IServicos*
    void abrirLogin();
    void submeterLogin();
    void abrirCadastro();
    void submeterCadastro();
    void abrirConfirmacao(AcaoConfirmar acao, const string& titulo,
                          const string& subtitulo, const string& botao);
    void resetarArraste();
    int indiceTabAtivo() const;
    void abrirFormProjeto(bool editar);
    void submeterProjeto();
    void abrirFormQuadro(bool editar);
    void submeterQuadro();
    void abrirFormCartao(bool criar);
    void submeterCartao();
    void moverCartaoSelecionado(int colOrigem, int idxOrigem);
    void salvarMeuPerfil();
    void executarConfirmacao();
    void rodarTesteFumaca();
    void abrirTutorial();
    void acaoCarregarDemo();
    void avancarTutorialSeNoPasso(PassoTutorial passoEsperado);

    // Validacao ao sair do campo
    void validarCamposLogin(bool validarTodos);
    void validarCamposCadastro(bool validarTodos);
    void validarCamposProjeto(bool validarTodos);
    void validarCamposQuadro(bool validarTodos);
    void validarCamposCartao(bool validarTodos);
    void validarCamposUsuario(bool validarTodos);

    // Renderizacao
    ftxui::Element renderTelaAtual();
    ftxui::Element renderBoasVindas();
    ftxui::Element renderProjetos();
    ftxui::Element renderQuadros();
    ftxui::Element renderKanban();
    ftxui::Element renderUsuarios();
    ftxui::Element renderModalAtual();
    ftxui::Element renderModalAjuda();
    ftxui::Element renderModalMetricas();
    ftxui::Element renderModalTesteFumaca();

    // Tratamento de eventos globais e por tela
    bool tratarEvento(ftxui::Event evento);
    bool tratarEventoBoasVindas(ftxui::Event evento);
    bool tratarEventoProjetos(ftxui::Event evento);
    bool tratarEventoQuadros(ftxui::Event evento);
    bool tratarEventoKanban(ftxui::Event evento);
    bool tratarEventoUsuarios(ftxui::Event evento);
};

#endif // KANBAN_APRESENTACAO_TUI_APP_H

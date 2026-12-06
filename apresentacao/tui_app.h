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
    Modal modal = Modal::NENHUM;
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
    chrono::steady_clock::time_point ultimoCliqueTempo;

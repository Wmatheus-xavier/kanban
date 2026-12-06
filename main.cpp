/**
 * @file main.cpp
 * @brief Ponto de entrada do sistema Kanban
 *
 * Instancia containers, persistencia local, controladoras de servico e a
 * interface TUI (FTXUI), conectando as camadas por meio das interfaces.
 *
 * Modos de execucao:
 *   ./kanban          Inicia a interface TUI em tela cheia
 *   ./kanban --teste  Executa o teste de fumaca nao-interativo (ou --smoke)
 */

#include <string>
#include "servicos/servicos_usuarios.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_quadros.h"
#include "servicos/servicos_cartoes.h"
#include "servicos/persistencia.h"
#include "apresentacao/apresentacao_usuarios.h"
#include "apresentacao/apresentacao_projetos.h"
#include "apresentacao/apresentacao_quadros.h"
#include "apresentacao/apresentacao_cartoes.h"
#include "apresentacao/tui_app.h"
#include "teste/teste_fumaca.h"

using namespace std;

/**
 * @brief Funcao principal do sistema Kanban
 * @param argc Quantidade de argumentos de linha de comando
 * @param argv Vetor de argumentos de linha de comando
 * @return 0 em caso de execucao normal
 */
int main(int argc, char* argv[]) {
    if (argc > 1) {
        string arg = argv[1];
        if (arg == "--teste" || arg == "--smoke") {
            executarTesteFumaca();
            return 0;
        }
    }

    // -----------------------------------------------------------------------
    // 1. Instanciar containers (objetos na pilha; sem new/delete)
    // -----------------------------------------------------------------------
    ContainerPessoas   cntrPessoas;
    ContainerProjetos  cntrProjetos;
    ContainerQuadros   cntrQuadros;
    ContainerCartoes   cntrCartoes;

    // -----------------------------------------------------------------------
    // 2. Carregar persistencia local e ativar auto-salvamento
    // -----------------------------------------------------------------------
    Persistencia persistencia("kanban_dados.txt", &cntrPessoas, &cntrProjetos,
                              &cntrQuadros, &cntrCartoes);
    Persistencia::Resultado resCarga = persistencia.carregar();
    persistencia.ativarAutoSalvar();

    // -----------------------------------------------------------------------
    // 3. Instanciar controladoras de servico (injecao de containers)
    // -----------------------------------------------------------------------
    CntrServicosAutenticacao      svcAutenticacao(&cntrPessoas);
    CntrServicosPessoas           svcPessoas(&cntrPessoas, &cntrProjetos, &cntrCartoes);
    CntrServicosProjetos          svcProjetos(&cntrProjetos, &cntrPessoas, &cntrQuadros);
    CntrServicosQuadros           svcQuadros(&cntrQuadros, &cntrProjetos, &cntrCartoes);
    CntrServicosCartaoDeAtividade svcCartoes(&cntrCartoes, &cntrQuadros, &cntrPessoas);

    // -----------------------------------------------------------------------
    // 4. Instanciar controladoras de apresentacao e injetar interfaces
    // -----------------------------------------------------------------------
    CntrIUAutenticacao      iuAutenticacao;
    CntrIUPessoas           iuPessoas;
    CntrIUProjetos          iuProjetos;
    CntrIUQuadros           iuQuadros;
    CntrIUCartaoDeAtividade iuCartoes;

    iuAutenticacao.setCntrServicosAutenticacao(&svcAutenticacao);
    iuPessoas.setCntrServicosPessoas(&svcPessoas);
    iuProjetos.setCntrServicosProjetos(&svcProjetos);
    iuQuadros.setCntrServicosQuadros(&svcQuadros);
    iuCartoes.setCntrServicosCartaoDeAtividade(&svcCartoes);

    // -----------------------------------------------------------------------
    // 5. Iniciar interface TUI (FTXUI)
    // -----------------------------------------------------------------------
    TuiApp app(&svcAutenticacao, &svcPessoas, &svcProjetos, &svcQuadros, &svcCartoes);

    if (resCarga == Persistencia::Resultado::RECUPERADO_BACKUP) {
        app.definirMensagemInicial(
            TipoMensagem::AVISO,
            "Arquivo principal corrompido; dados recuperados do backup.");
    } else if (resCarga == Persistencia::Resultado::CORROMPIDO) {
        app.definirMensagemInicial(
            TipoMensagem::ERRO,
            "Dados corrompidos (preservados em .corrompido). Iniciando vazio.");
    }

    return app.executar();
}

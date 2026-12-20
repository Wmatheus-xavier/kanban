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

#include <filesystem>
#include <string>
#include "servicos/audit_log.h"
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
            return executarTesteFumaca() ? 0 : 1;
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
    // 2. Auditoria + Persistencia JSON v2 (SHA-256 + PBKDF2 + escrita atomica)
    //    Migra automaticamente de kanban_dados.txt caso kanban_dados.json ainda
    //    nao exista.
    // -----------------------------------------------------------------------
    AuditLog auditLog("kanban_audit.log");
    const string arquivoJson = "kanban_dados.json";
    const string arquivoLegado = "kanban_dados.txt";

    Persistencia persistencia(arquivoJson, &cntrPessoas, &cntrProjetos,
                              &cntrQuadros, &cntrCartoes);
    persistencia.setAuditLog(&auditLog);

    std::error_code ec;
    Persistencia::Resultado resCarga;
    bool migrouLegado = false;
    if (!std::filesystem::exists(arquivoJson, ec) &&
        std::filesystem::exists(arquivoLegado, ec)) {
        Persistencia legado(arquivoLegado, &cntrPessoas, &cntrProjetos,
                            &cntrQuadros, &cntrCartoes);
        resCarga = legado.carregar();
        if (resCarga == Persistencia::Resultado::CARREGADO ||
            resCarga == Persistencia::Resultado::RECUPERADO_BACKUP) {
            migrouLegado = persistencia.salvar();
            if (migrouLegado) {
                auditLog.registrar("MIGRACAO_TSV_JSON", arquivoJson, "origem=" + arquivoLegado);
            }
        }
    } else {
        resCarga = persistencia.carregar();
    }
    persistencia.ativarAutoSalvar();

    // -----------------------------------------------------------------------
    // 3. Instanciar controladoras de servico (injecao de containers)
    // -----------------------------------------------------------------------
    CntrServicosAutenticacao      svcAutenticacao(&cntrPessoas);
    svcAutenticacao.setAuditLog(&auditLog);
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

    persistencia.setCallbackErro([&app](const string& err) {
        app.definirMensagemInicial(TipoMensagem::ERRO, "Falha ao salvar dados: " + err);
    });

    if (resCarga == Persistencia::Resultado::RECUPERADO_BACKUP) {
        app.definirMensagemInicial(
            TipoMensagem::AVISO,
            "Arquivo principal corrompido; dados recuperados do backup.");
    } else if (resCarga == Persistencia::Resultado::CORROMPIDO) {
        app.definirMensagemInicial(
            TipoMensagem::ERRO,
            "Dados corrompidos (preservados em .corrompido). Iniciando vazio.");
    } else if (migrouLegado) {
        app.definirMensagemInicial(
            TipoMensagem::SUCESSO,
            "Dados migrados para JSON v2 (SHA-256 + PBKDF2) em kanban_dados.json.");
    }

    return app.executar();
}

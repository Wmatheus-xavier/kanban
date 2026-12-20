/**
 * @file onboarding.h
 * @brief Tutorial interativo, ajuda contextual, glossario e projeto demo
 *
 * Centraliza os recursos de onboarding e ajuda da interface TUI em
 * portugues do Brasil, comunicando-se apenas com as interfaces IServicos*.
 */

#ifndef KANBAN_APRESENTACAO_ONBOARDING_H
#define KANBAN_APRESENTACAO_ONBOARDING_H

#include <string>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include "apresentacao/tema.h"
#include "interfaces/interfaces.h"

using namespace std;

/**
 * @brief Etapas do tutorial interativo guiado
 */
enum class PassoTutorial {
    INATIVO,       ///< Tutorial desligado
    CRIAR_PROJETO, ///< Passo 1: criar primeiro projeto
    CRIAR_QUADRO,  ///< Passo 2: abrir projeto e criar primeiro quadro
    CRIAR_CARTAO,  ///< Passo 3: abrir quadro e criar primeiro cartao
    MOVER_CARTAO,  ///< Passo 4: mover cartao para FAZENDO ou FEITO
    CONCLUIDO      ///< Tutorial finalizado
};

/**
 * @brief Abas disponiveis no modal de ajuda
 */
enum class AbaAjuda {
    ATALHOS,   ///< Cola de atalhos contextual e formatos
    GLOSSARIO  ///< Definicoes de termos do Kanban
};

/**
 * @brief Estado atual do tutorial interativo na sessao
 */
struct EstadoTutorial {
    PassoTutorial passo = PassoTutorial::INATIVO; ///< Passo atual
    bool ativo = false;                           ///< Se o banner guiado esta visivel
    bool primeiraVezOferecido = false;            ///< Se o convite inicial ja foi exibido
};

/**
 * @brief Retorna o titulo curto do passo atual do tutorial
 * @param passo Etapa do tutorial
 * @return Titulo legivel em pt-BR
 */
string tituloPassoTutorial(PassoTutorial passo);

/**
 * @brief Retorna a instrucao pratica do passo atual do tutorial
 * @param passo    Etapa do tutorial
 * @param ehGestor Verdadeiro se o usuario logado for gestor
 * @return Mensagem orientando a proxima acao do usuario
 */
string instrucaoPassoTutorial(PassoTutorial passo, bool ehGestor);

/**
 * @brief Renderiza o banner compacto do tutorial abaixo do cabecalho
 * @param estado   Estado atual do tutorial
 * @param ehGestor Verdadeiro se o usuario logado for gestor
 * @param tema     Paleta visual ativa
 * @return Elemento FTXUI do banner (ou texto vazio se inativo)
 */
ftxui::Element renderBannerTutorial(const EstadoTutorial& estado,
                                    bool ehGestor,
                                    const Tema& tema);

/**
 * @brief Renderiza o modal de boas-vindas e controle do tutorial
 * @param estado     Estado atual do tutorial
 * @param ehGestor   Verdadeiro se o usuario logado for gestor
 * @param botoes     Container FTXUI com os botoes de acao
 * @param larguraMax Largura maxima disponivel no terminal
 * @param tema       Paleta visual ativa
 * @return Elemento FTXUI do modal do tutorial
 */
ftxui::Element renderModalTutorial(const EstadoTutorial& estado,
                                   bool ehGestor,
                                   ftxui::Component botoes,
                                   int larguraMax,
                                   const Tema& tema);

/**
 * @brief Renderiza o modal de ajuda contextual com cola de atalhos e glossario
 * @param telaIdx    Indice da tela de origem (0=Boas-vindas, 1=Projetos, 2=Quadros, 3=Kanban, 4=Usuarios)
 * @param ehGestor   Verdadeiro se o usuario logado for gestor
 * @param logado     Verdadeiro se ha usuario autenticado
 * @param aba        Aba ativa (ATALHOS ou GLOSSARIO)
 * @param btnAtalhos Botao da aba Atalhos
 * @param btnGloss   Botao da aba Glossario
 * @param btnFechar  Botao Fechar
 * @param larguraMax Largura maxima disponivel no terminal
 * @param tema       Paleta visual ativa
 * @return Elemento FTXUI do modal de ajuda
 */
ftxui::Element renderModalAjudaContextual(int telaIdx,
                                          bool ehGestor,
                                          bool logado,
                                          AbaAjuda aba,
                                          ftxui::Component btnAtalhos,
                                          ftxui::Component btnGloss,
                                          ftxui::Component btnFechar,
                                          int larguraMax,
                                          const Tema& tema);

/**
 * @brief Cria um projeto de exemplo completo (gestor, dev, projeto, quadro e 3 cartoes)
 * @param svcPessoas         Servico de pessoas
 * @param svcProjetos        Servico de projetos
 * @param svcQuadros         Servico de quadros
 * @param svcCartoes         Servico de cartoes
 * @param gestorPreferencial Email do gestor logado (nullptr para criar gestor@demo.com)
 * @param outMensagem        Mensagem amigavel com o resultado ou credenciais demo
 * @return true se o projeto demo foi criado agora; false se ja existia ou falhou
 */
bool carregarProjetoDemo(IServicosPessoas* svcPessoas,
                         IServicosProjetos* svcProjetos,
                         IServicosQuadros* svcQuadros,
                         IServicosCartaoDeAtividade* svcCartoes,
                         const Email* gestorPreferencial,
                         string& outMensagem);

#endif // KANBAN_APRESENTACAO_ONBOARDING_H

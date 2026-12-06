/**
 * @file persistencia.h
 * @brief Persistencia em arquivo local dos containers de servico
 *
 * A persistencia fica atras das interfaces de servico: a interface com o usuario
 * continua falando apenas com IServicos*; quem monta o sistema (main) cria um
 * Persistencia, chama carregar() e ativarAutoSalvar(). Dai em diante cada
 * alteracao feita pelos servicos e gravada automaticamente.
 *
 * Formato (texto, UTF-8, campos separados por TAB, uma linha por registro):
 * @code
 * KANBAN-DADOS<TAB>1
 * P<TAB>email<TAB>nome<TAB>senha<TAB>papel
 * J<TAB>id<TAB>nome<TAB>descricao<TAB>inicio<TAB>termino<TAB>emailGestor
 * Q<TAB>id<TAB>nome<TAB>limite<TAB>idProjeto
 * C<TAB>id<TAB>nome<TAB>descricao<TAB>prioridade<TAB>estado<TAB>tamanho<TAB>entrada<TAB>inicio<TAB>termino<TAB>idQuadro<TAB>emailDev
 * FIM<TAB>totalDeRegistros
 * @endcode
 * Os formatos dos campos sao garantidos pelos dominios (nenhum aceita TAB nem
 * quebra de linha), portanto nao ha escape.
 *
 * Seguranca de escrita: grava em "<arquivo>.tmp", confere o resultado e so entao
 * troca o arquivo por rename atomico, guardando a versao anterior em "<arquivo>.bak".
 * Seguranca de leitura: o arquivo e lido e validado por inteiro (formato, dominios,
 * chaves duplicadas, referencias entre registros, linha FIM) antes de tocar nos
 * containers; qualquer erro rejeita o arquivo todo.
 *
 * Observacao: as senhas sao gravadas em texto puro (o dominio Senha tem 5 caracteres);
 * o arquivo e criado com permissao 0600 (somente o dono).
 */

#ifndef KANBAN_PERSISTENCIA_H
#define KANBAN_PERSISTENCIA_H

#include <string>
#include "servicos/servicos_usuarios.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_quadros.h"
#include "servicos/servicos_cartoes.h"

using namespace std;

/**
 * @brief Carrega e salva o estado dos quatro containers em um arquivo local
 *
 * Os containers (e este objeto) devem viver mais que as controladoras de servico.
 * Nao copiavel por conter ponteiros para containers e observadores que capturam this.
 */
class Persistencia {
  public:
    /// Resultado de carregar()
    enum class Resultado {
        CARREGADO,           ///< Arquivo lido e aplicado
        ARQUIVO_NOVO,        ///< Nao havia arquivo; containers ficam vazios (situacao normal na 1a execucao)
        RECUPERADO_BACKUP,   ///< Arquivo principal corrompido; dados vieram de "<arquivo>.bak"
        CORROMPIDO           ///< Arquivo e backup invalidos; containers vazios; original preservado em "<arquivo>.corrompido"
    };

  private:
    string             caminho;
    ContainerPessoas*  cntrPessoas;
    ContainerProjetos* cntrProjetos;
    ContainerQuadros*  cntrQuadros;
    ContainerCartoes*  cntrCartoes;
    bool               carregando;  ///< Evita salvar enquanto os containers sao preenchidos
    string             erro;        ///< Descricao da ultima falha de leitura/escrita

  public:
    /**
     * @brief Constroi o gerenciador de persistencia
     * @param caminho      Caminho do arquivo de dados (ex.: "kanban_dados.txt")
     * @param cntrPessoas  Container de pessoas (nao nulo)
     * @param cntrProjetos Container de projetos (nao nulo)
     * @param cntrQuadros  Container de quadros (nao nulo)
     * @param cntrCartoes  Container de cartoes (nao nulo)
     */
    Persistencia(const string& caminho, ContainerPessoas* cntrPessoas,
                 ContainerProjetos* cntrProjetos, ContainerQuadros* cntrQuadros,
                 ContainerCartoes* cntrCartoes);

    Persistencia(const Persistencia&) = delete;
    Persistencia& operator=(const Persistencia&) = delete;

    /**
     * @brief Carrega o arquivo para os containers (que devem estar vazios)
     *
     * Se o arquivo estiver corrompido ele e renomeado para "<arquivo>.corrompido"
     * (para nao ser sobrescrito) e tenta-se o backup "<arquivo>.bak".
     * Em caso de falha total os containers permanecem vazios; o sistema segue normalmente.
     *
     * @return Resultado da carga
     */
    Resultado carregar();

    /**
     * @brief Grava o estado atual dos containers no arquivo (escrita atomica)
     * @retval true  Gravado
     * @retval false Falha de escrita ou dados inconsistentes (ver ultimoErro())
     */
    bool salvar();

    /**
     * @brief Passa a gravar automaticamente apos cada alteracao nos containers
     *
     * Registra um observador em cada container. Chame depois de carregar().
     */
    void ativarAutoSalvar();

    /**
     * @brief Informa o caminho do arquivo principal
     * @return Caminho do arquivo de dados
     */
    string getCaminho() const;

    /**
     * @brief Descricao da ultima falha (vazia se a ultima operacao deu certo)
     * @return Texto da ultima falha
     */
    string ultimoErro() const;
};

#endif // KANBAN_PERSISTENCIA_H

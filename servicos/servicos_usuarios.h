/**
 * @file servicos_usuarios.h
 * @brief Declaracao do ContainerPessoas, CntrServicosAutenticacao e CntrServicosPessoas
 */

#ifndef KANBAN_SERVICOS_USUARIOS_H
#define KANBAN_SERVICOS_USUARIOS_H

#include <functional>
#include <map>
#include <list>
#include <mutex>
#include "interfaces/interfaces.h"
#include "servicos/audit_log.h"

using namespace std;

// ===========================================================================
// ContainerPessoas
// ===========================================================================

/**
 * @brief Repositorio de pessoas em memoria
 *
 * Armazena objetos Pessoa indexados pelo email (string).
 * Nao aplica regras de negocio; e responsabilidade de CntrServicosPessoas.
 */
class ContainerPessoas {
  private:
    mutable recursive_mutex mtx;
    map<string, Pessoa> dados;        ///< email.getEmail() -> Pessoa
    map<string, string> hashesSenha;  ///< email.getEmail() -> $pbkdf2-sha256$...
    function<void()>    aoAlterar;    ///< Observador chamado apos cada alteracao (persistencia)
    void notificar() const { if (aoAlterar) aoAlterar(); }
  public:
    /**
     * @brief Define o observador chamado apos cada incluir/atualizar/remover bem-sucedido
     * @param observador Funcao sem argumentos (vazia desativa a notificacao)
     */
    void setObservador(function<void()> observador) {
        lock_guard<recursive_mutex> lock(mtx);
        aoAlterar = std::move(observador);
    }

    /**
     * @brief Inclui uma pessoa usando um hash PBKDF2 ja existente (ex.: carga JSON v2)
     */
    bool incluirComHash(const Pessoa& pessoa, const string& hashSenha);

    /**
     * @brief Retorna o hash PBKDF2-HMAC-SHA256 armazenado para o email (ou vazio)
     */
    string obterHash(const Email& email) const;

    /**
     * @brief Inclui uma nova pessoa no repositorio
     * @param pessoa Objeto Pessoa completamente preenchido
     * @retval true  Incluida com sucesso
     * @retval false Email ja existe (chave duplicada)
     */
    bool incluir(const Pessoa& pessoa);

    /**
     * @brief Pesquisa uma pessoa pelo email
     *
     * Pre-condicao: pessoa->getEmail() esta preenchido com o email buscado.
     * Pos-condicao (retval true): todos os campos de *pessoa sao preenchidos.
     *
     * @param pessoa Ponteiro que entra com o email e sai com todos os dados
     * @retval true  Encontrada; *pessoa preenchida
     * @retval false Nao encontrada; *pessoa inalterado
     */
    bool pesquisar(Pessoa* pessoa) const;

    /**
     * @brief Substitui os dados de uma pessoa existente pelo email
     *
     * O email (chave) permanece inalterado.
     *
     * @param pessoa Objeto com email existente e novos dados
     * @retval true  Atualizada com sucesso
     * @retval false Email nao encontrado
     */
    bool atualizar(const Pessoa& pessoa);

    /**
     * @brief Remove uma pessoa pelo email
     * @param email Email da pessoa a remover
     * @retval true  Removida com sucesso
     * @retval false Email nao encontrado
     */
    bool remover(const Email& email);

    /**
     * @brief Verifica se existe uma pessoa com o email informado
     * @param email Email a verificar
     * @retval true  Existe
     * @retval false Nao existe
     */
    bool existe(const Email& email) const;

    /**
     * @brief Retorna a lista de emails de todas as pessoas cadastradas
     * @return list<Email> em ordem de insercao do map (alfanumerica por email)
     */
    list<Email> listar() const;
};

// ===========================================================================
// CntrServicosAutenticacao
// ===========================================================================

/**
 * @brief Controladora de servico de autenticacao
 *
 * Implementa IServicosAutenticacao consultando o ContainerPessoas.
 * Retorna true apenas se o email existe e a senha confere (comparacao direta
 * de string entre getSenha() do objeto armazenado e o parametro fornecido).
 */
class CntrServicosAutenticacao : public IServicosAutenticacao {
  private:
    ContainerPessoas* cntrPessoas; ///< Container consultado na autenticacao
    AuditLog*         auditLog = nullptr;
  public:
    /**
     * @brief Constroi a controladora injetando o container de pessoas
     * @param cntrPessoas Ponteiro valido para ContainerPessoas (nao nulo)
     */
    explicit CntrServicosAutenticacao(ContainerPessoas* cntrPessoas);

    void setAuditLog(AuditLog* log) { auditLog = log; }

    /**
     * @brief Autentica email e senha; em caso de sucesso preenche *papel
     * @param email Email do usuario
     * @param senha Senha fornecida
     * @param papel Saida: papel do usuario autenticado
     * @retval true  Email existe e senha confere; *papel preenchido
     * @retval false Email nao cadastrado ou senha incorreta; *papel indefinido
     */
    bool autenticar(const Email& email, const Senha& senha, Papel* papel) override;
};

// ===========================================================================
// CntrServicosPessoas
// ===========================================================================

/**
 * @brief Controladora de servico de pessoas
 *
 * Implementa IServicosPessoas aplicando as seguintes regras de negocio:
 * - criar: falha se o email ja estiver cadastrado ou se faltar nome/senha/papel.
 * - atualizar: nao altera email nem papel; falha se pessoa nao existe.
 * - atualizarPapel: so por solicitante GESTOR e sem vinculos (projetos/cartoes).
 * - excluir: falha se a pessoa for gestor de ao menos um projeto, ou
 *            desenvolvedor de ao menos um cartao de atividade.
 */
class CntrServicosPessoas : public IServicosPessoas {
  private:
    ContainerPessoas*        cntrPessoas;
    class ContainerProjetos* cntrProjetos; ///< Usado para verificar se e gestor
    class ContainerCartoes*  cntrCartoes;  ///< Usado para verificar se e desenvolvedor
  public:
    /**
     * @brief Constroi a controladora injetando os tres containers necessarios
     * @param cntrPessoas  Container de pessoas
     * @param cntrProjetos Container de projetos (verificacao de exclusao)
     * @param cntrCartoes  Container de cartoes  (verificacao de exclusao)
     */
    CntrServicosPessoas(ContainerPessoas*  cntrPessoas,
                        ContainerProjetos* cntrProjetos,
                        ContainerCartoes*  cntrCartoes);

    /**
     * @brief Cadastra uma nova pessoa
     * @param pessoa Objeto completamente preenchido
     * @retval true  Criada com sucesso
     * @retval false Email ja existe
     */
    bool criar(const Pessoa& pessoa) override;

    /**
     * @brief Le os dados de uma pessoa pelo email
     * @param pessoa Ponteiro com email preenchido; sai com todos os dados
     * @retval true  Encontrada
     * @retval false Nao encontrada
     */
    bool ler(Pessoa* pessoa) override;

    /**
     * @brief Atualiza nome e senha de uma pessoa; email e papel nao sao alterados
     * @param pessoa Objeto com email existente e novos dados
     * @retval true  Atualizado com sucesso
     * @retval false Pessoa nao encontrada, dados incompletos ou papel diferente do cadastrado
     */
    bool atualizar(const Pessoa& pessoa) override;

    /**
     * @brief Troca o papel de uma pessoa (apenas gestor; bloqueado se houver vinculos)
     * @param solicitante Email de quem pede (deve ser GESTOR)
     * @param alvo        Email da pessoa alvo
     * @param papel       Novo papel
     * @retval true  Papel alterado ou ja igual
     * @retval false Solicitante nao gestor, alvo inexistente ou com vinculos
     */
    bool atualizarPapel(const Email& solicitante, const Email& alvo,
                        const Papel& papel) override;

    /**
     * @brief Exclui uma pessoa; falha se ela tiver vinculos ativos
     *
     * Condicoes de falha (alem de nao existir):
     * - e gestor de ao menos um projeto (ContainerProjetos::gestorTemProjetos)
     * - e desenvolvedor de ao menos um cartao (ContainerCartoes::desenvolvedorTemCartoes)
     *
     * @param email Email da pessoa a excluir
     * @retval true  Excluida
     * @retval false Nao encontrada ou tem vinculos ativos
     */
    bool excluir(const Email& email) override;

    /**
     * @brief Lista os emails de todas as pessoas cadastradas
     * @param lista Saida: list<Email> sobrescrita com todos os emails
     * @retval true  Sempre (mesmo que a lista fique vazia)
     * @retval false Nao ocorre nesta implementacao
     */
    bool listar(list<Email>* lista) override;
};

#endif // KANBAN_SERVICOS_USUARIOS_H

/**
 * @file persistencia.h
 * @brief Persistencia v2 em JSON com checksum SHA-256, PBKDF2 e escrita atomica
 *
 * Mantem compatibilidade total de leitura com o formato legado TSV
 * (KANBAN-DADOS v1), migrando automaticamente para o formato canonico JSON v2:
 *  - schemaVersion: 2
 *  - updatedAt: timestamp da ultima gravacao
 *  - checksum: SHA-256 hexadecimal do objeto "dados" canonico (detecta adulteracao)
 *  - dados: { pessoas (com senhaHash PBKDF2-HMAC-SHA256), projetos, quadros, cartoes }
 *
 * Seguranca:
 *  - Nenhuma senha em texto puro e gravada no formato JSON v2.
 *  - Criacao atomica com permissao 0600 (POSIX), fsync e rename atomico.
 *  - Backup rotativo "<arquivo>.bak" tambem com permissao 0600.
 *  - Callback opcional de erro para falhas de auto-salvamento e integracao com AuditLog.
 */

#ifndef KANBAN_PERSISTENCIA_H
#define KANBAN_PERSISTENCIA_H

#include <functional>
#include <map>
#include <string>
#include "servicos/audit_log.h"
#include "servicos/servicos_cartoes.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_quadros.h"
#include "servicos/servicos_usuarios.h"

using namespace std;

/**
 * @brief Gerenciador de persistencia JSON v2 com integridade SHA-256 e PBKDF2
 */
class Persistencia {
  public:
    /// Resultado de carregar()
    enum class Resultado {
        CARREGADO,           ///< Arquivo lido e aplicado
        ARQUIVO_NOVO,        ///< Nao havia arquivo; containers ficam vazios
        RECUPERADO_BACKUP,   ///< Principal corrompido/adulterado; recuperado de "<arquivo>.bak"
        CORROMPIDO           ///< Principal e backup invalidos; original preservado em ".corrompido"
    };

  private:
    string                          caminho;
    ContainerPessoas*               cntrPessoas;
    ContainerProjetos*              cntrProjetos;
    ContainerQuadros*               cntrQuadros;
    ContainerCartoes*               cntrCartoes;
    AuditLog*                       auditLog = nullptr;
    function<void(const string&)>   callbackErro;
    bool                            carregando;
    string                          erro;

    /// Cache de hashes PBKDF2 por email (evita re-hashear se a senha nao mudou)
    map<string, pair<string, string>> cacheHashes_;

    string obterOuGerarHash(const Pessoa& p);

  public:
    Persistencia(const string& caminho, ContainerPessoas* cntrPessoas,
                 ContainerProjetos* cntrProjetos, ContainerQuadros* cntrQuadros,
                 ContainerCartoes* cntrCartoes);

    Persistencia(const Persistencia&) = delete;
    Persistencia& operator=(const Persistencia&) = delete;

    /**
     * @brief Conecta um AuditLog opcional para registrar eventos de persistencia
     */
    void setAuditLog(AuditLog* log) { auditLog = log; }

    /**
     * @brief Define callback chamado quando o auto-salvamento falhar
     */
    void setCallbackErro(function<void(const string&)> cb) { callbackErro = std::move(cb); }

    /**
     * @brief Carrega o arquivo (JSON v2 ou legado TSV v1) para os containers
     */
    Resultado carregar();

    /**
     * @brief Grava o estado atual em JSON v2 com checksum SHA-256 e escrita atomica
     */
    bool salvar();

    /**
     * @brief Ativa auto-salvamento apos qualquer mutacao nos containers
     */
    void ativarAutoSalvar();

    string getCaminho() const;
    string ultimoErro() const;
};

#endif // KANBAN_PERSISTENCIA_H

/**
 * @file audit_log.h
 * @brief Registro de auditoria thread-safe com buffer circular e saida JSONL
 */

#ifndef KANBAN_SERVICOS_AUDIT_LOG_H
#define KANBAN_SERVICOS_AUDIT_LOG_H

#include <deque>
#include <mutex>
#include <string>
#include <vector>

struct EventoAuditoria {
    std::string timestamp;
    std::string acao;
    std::string alvo;
    std::string detalhe;
};

class AuditLog {
  private:
    static constexpr size_t MAX_MEMORIA = 500;
    mutable std::mutex mutex_;
    std::deque<EventoAuditoria> eventos_;
    std::string caminhoArquivo_;

  public:
    AuditLog() = default;
    explicit AuditLog(std::string caminhoArquivo);

    void registrar(const std::string& acao,
                   const std::string& alvo,
                   const std::string& detalhe = "");

    std::vector<EventoAuditoria> recentes(size_t limite = 50) const;
    size_t totalEmMemoria() const;
    void limparMemoria();
};

#endif // KANBAN_SERVICOS_AUDIT_LOG_H

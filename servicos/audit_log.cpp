/**
 * @file audit_log.cpp
 * @brief Implementacao do log de auditoria estruturado (JSONL) com permissao 0600
 */

#include "servicos/audit_log.h"

#include <fstream>
#include "servicos/json.h"
#include "utilitarios/utilitarios.h"

#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#endif

AuditLog::AuditLog(std::string caminhoArquivo)
    : caminhoArquivo_(std::move(caminhoArquivo)) {}

void AuditLog::registrar(const std::string& acao,
                         const std::string& alvo,
                         const std::string& detalhe) {
    EventoAuditoria ev;
    try {
        ev.timestamp = timestampAgora();
    } catch (const std::exception&) {
        ev.timestamp = "01-JAN-2000-00:00";
    }
    ev.acao = acao;
    ev.alvo = alvo;
    ev.detalhe = detalhe;

    std::lock_guard<std::mutex> lock(mutex_);
    if (eventos_.size() >= MAX_MEMORIA) {
        eventos_.pop_front();
    }
    eventos_.push_back(ev);

    if (!caminhoArquivo_.empty()) {
#if defined(__unix__) || defined(__APPLE__)
        int fd = open(caminhoArquivo_.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0600);
        if (fd >= 0) {
            close(fd);
        }
#endif
        std::ofstream out(caminhoArquivo_, std::ios::app | std::ios::binary);
        if (out) {
            json::Value obj = json::Value::objeto();
            obj.set("ts", json::Value(ev.timestamp));
            obj.set("acao", json::Value(ev.acao));
            obj.set("alvo", json::Value(ev.alvo));
            if (!ev.detalhe.empty()) {
                obj.set("detalhe", json::Value(ev.detalhe));
            }
            out << obj.dump(0) << '\n';
        }
    }
}

std::vector<EventoAuditoria> AuditLog::recentes(size_t limite) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<EventoAuditoria> out;
    if (eventos_.empty() || limite == 0) return out;
    size_t inicio = (eventos_.size() > limite) ? (eventos_.size() - limite) : 0;
    for (size_t i = inicio; i < eventos_.size(); ++i) {
        out.push_back(eventos_[i]);
    }
    return out;
}

size_t AuditLog::totalEmMemoria() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return eventos_.size();
}

void AuditLog::limparMemoria() {
    std::lock_guard<std::mutex> lock(mutex_);
    eventos_.clear();
}

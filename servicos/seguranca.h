/**
 * @file seguranca.h
 * @brief Primitivas criptograficas em C++17 puro (SHA-256, HMAC-SHA256, PBKDF2)
 *
 * Sem dependencias externas. Utilizado pela persistencia JSON v2 (checksum de
 * integridade e hash de senhas com salt aleatorio) e pela autenticacao em
 * tempo constante.
 */

#ifndef KANBAN_SERVICOS_SEGURANCA_H
#define KANBAN_SERVICOS_SEGURANCA_H

#include <cstdint>
#include <string>
#include <vector>

namespace seguranca {

/// Quantidade padrao de iteracoes do PBKDF2-HMAC-SHA256
constexpr uint32_t PBKDF2_ITERACOES_PADRAO = 10000;

/// Tamanho padrao do salt aleatorio (bytes)
constexpr size_t SALT_BYTES_PADRAO = 16;

/**
 * @brief Calcula o digest SHA-256 bruto (32 bytes)
 */
std::vector<uint8_t> sha256(const std::string& dados);

/**
 * @brief Calcula o digest SHA-256 em hexadecimal minusculo (64 chars)
 */
std::string sha256Hex(const std::string& dados);

/**
 * @brief Calcula HMAC-SHA256 bruto (32 bytes) segundo a RFC 2104
 */
std::vector<uint8_t> hmacSha256(const std::string& chave, const std::string& dados);

/**
 * @brief Deriva uma chave usando PBKDF2-HMAC-SHA256 (RFC 2898)
 */
std::vector<uint8_t> pbkdf2HmacSha256(const std::string& senha,
                                      const std::vector<uint8_t>& salt,
                                      uint32_t iteracoes,
                                      size_t dkLen);

/**
 * @brief Compara duas strings em tempo constante (previne timing attacks)
 */
bool compararTempoConstante(const std::string& a, const std::string& b);

/**
 * @brief Gera bytes aleatorios criptograficamente adequados (OS CSPRNG / fallback)
 */
std::vector<uint8_t> gerarBytesAleatorios(size_t quantidade);

/**
 * @brief Converte bytes para hexadecimal minusculo
 */
std::string bytesParaHex(const std::vector<uint8_t>& bytes);

/**
 * @brief Converte hexadecimal para bytes; retorna false se invalido
 */
bool hexParaBytes(const std::string& hex, std::vector<uint8_t>& out);

/**
 * @brief Verifica se uma string esta no formato $pbkdf2-sha256$<iter>$<salt>$<hash>
 */
bool ehHashSenha(const std::string& valor);

/**
 * @brief Gera um hash de senha autodescritivo com salt aleatorio
 */
std::string gerarHashSenha(const std::string& senha,
                           uint32_t iteracoes = PBKDF2_ITERACOES_PADRAO);

/**
 * @brief Verifica se uma senha em texto puro corresponde ao hash armazenado
 */
bool verificarHashSenha(const std::string& senha, const std::string& hashArmazenado);

} // namespace seguranca

#endif // KANBAN_SERVICOS_SEGURANCA_H

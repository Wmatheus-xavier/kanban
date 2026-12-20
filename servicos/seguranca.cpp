/**
 * @file seguranca.cpp
 * @brief Implementacao de SHA-256, HMAC-SHA256 e PBKDF2-HMAC-SHA256 em C++17 puro
 */

#include "servicos/seguranca.h"

#include <array>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>

namespace seguranca {

namespace {

inline uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32u - n));
}

constexpr std::array<uint32_t, 64> K256 = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

int valorHex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

} // namespace

std::vector<uint8_t> sha256(const std::string& dados) {
    uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    std::vector<uint8_t> msg(dados.begin(), dados.end());
    uint64_t bitLen = static_cast<uint64_t>(msg.size()) * 8ULL;

    msg.push_back(0x80u);
    while ((msg.size() % 64u) != 56u) {
        msg.push_back(0x00u);
    }
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFFu));
    }

    uint32_t w[64];
    for (size_t offset = 0; offset < msg.size(); offset += 64u) {
        for (size_t i = 0; i < 16u; ++i) {
            size_t p = offset + i * 4u;
            w[i] = (static_cast<uint32_t>(msg[p]) << 24u) |
                   (static_cast<uint32_t>(msg[p + 1]) << 16u) |
                   (static_cast<uint32_t>(msg[p + 2]) << 8u) |
                   (static_cast<uint32_t>(msg[p + 3]));
        }
        for (size_t i = 16u; i < 64u; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

        for (size_t i = 0; i < 64u; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + K256[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::vector<uint8_t> out(32u);
    for (size_t i = 0; i < 8u; ++i) {
        out[i * 4 + 0] = static_cast<uint8_t>((h[i] >> 24u) & 0xFFu);
        out[i * 4 + 1] = static_cast<uint8_t>((h[i] >> 16u) & 0xFFu);
        out[i * 4 + 2] = static_cast<uint8_t>((h[i] >> 8u) & 0xFFu);
        out[i * 4 + 3] = static_cast<uint8_t>(h[i] & 0xFFu);
    }
    return out;
}

std::string bytesParaHex(const std::vector<uint8_t>& bytes) {
    static const char* DIGITOS = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2u);
    for (uint8_t b : bytes) {
        out.push_back(DIGITOS[(b >> 4u) & 0x0Fu]);
        out.push_back(DIGITOS[b & 0x0Fu]);
    }
    return out;
}

bool hexParaBytes(const std::string& hex, std::vector<uint8_t>& out) {
    if ((hex.size() % 2u) != 0u) return false;
    out.clear();
    out.reserve(hex.size() / 2u);
    for (size_t i = 0; i < hex.size(); i += 2u) {
        int hi = valorHex(hex[i]);
        int lo = valorHex(hex[i + 1]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return true;
}

std::string sha256Hex(const std::string& dados) {
    return bytesParaHex(sha256(dados));
}

std::vector<uint8_t> hmacSha256(const std::string& chave, const std::string& dados) {
    constexpr size_t BLOCO = 64u;
    std::vector<uint8_t> k(BLOCO, 0x00u);
    if (chave.size() > BLOCO) {
        auto kh = sha256(chave);
        std::copy(kh.begin(), kh.end(), k.begin());
    } else {
        std::copy(chave.begin(), chave.end(), k.begin());
    }

    std::string inner;
    inner.reserve(BLOCO + dados.size());
    for (size_t i = 0; i < BLOCO; ++i) {
        inner.push_back(static_cast<char>(k[i] ^ 0x36u));
    }
    inner.append(dados);
    auto innerHash = sha256(inner);

    std::string outer;
    outer.reserve(BLOCO + innerHash.size());
    for (size_t i = 0; i < BLOCO; ++i) {
        outer.push_back(static_cast<char>(k[i] ^ 0x5Cu));
    }
    outer.append(reinterpret_cast<const char*>(innerHash.data()), innerHash.size());
    return sha256(outer);
}

std::vector<uint8_t> pbkdf2HmacSha256(const std::string& senha,
                                      const std::vector<uint8_t>& salt,
                                      uint32_t iteracoes,
                                      size_t dkLen) {
    if (iteracoes == 0 || dkLen == 0) {
        throw std::invalid_argument("Parametros PBKDF2 invalidos.");
    }
    constexpr size_t HLEN = 32u;
    uint32_t blocos = static_cast<uint32_t>((dkLen + HLEN - 1u) / HLEN);
    std::vector<uint8_t> dk;
    dk.reserve(blocos * HLEN);

    for (uint32_t b = 1; b <= blocos; ++b) {
        std::string saltBloqueio;
        saltBloqueio.reserve(salt.size() + 4u);
        saltBloqueio.append(reinterpret_cast<const char*>(salt.data()), salt.size());
        saltBloqueio.push_back(static_cast<char>((b >> 24u) & 0xFFu));
        saltBloqueio.push_back(static_cast<char>((b >> 16u) & 0xFFu));
        saltBloqueio.push_back(static_cast<char>((b >> 8u) & 0xFFu));
        saltBloqueio.push_back(static_cast<char>(b & 0xFFu));

        std::vector<uint8_t> u = hmacSha256(senha, saltBloqueio);
        std::vector<uint8_t> t = u;

        for (uint32_t i = 1; i < iteracoes; ++i) {
            std::string uStr(reinterpret_cast<const char*>(u.data()), u.size());
            u = hmacSha256(senha, uStr);
            for (size_t j = 0; j < HLEN; ++j) {
                t[j] ^= u[j];
            }
        }
        dk.insert(dk.end(), t.begin(), t.end());
    }
    dk.resize(dkLen);
    return dk;
}

bool compararTempoConstante(const std::string& a, const std::string& b) {
    size_t maxLen = (a.size() > b.size()) ? a.size() : b.size();
    volatile uint8_t diff = static_cast<uint8_t>(a.size() ^ b.size());
    for (size_t i = 0; i < maxLen; ++i) {
        uint8_t ca = (i < a.size()) ? static_cast<uint8_t>(a[i]) : 0u;
        uint8_t cb = (i < b.size()) ? static_cast<uint8_t>(b[i]) : 0u;
        diff = static_cast<uint8_t>(diff | (ca ^ cb));
    }
    return diff == 0u;
}

std::vector<uint8_t> gerarBytesAleatorios(size_t quantidade) {
    std::vector<uint8_t> out(quantidade, 0u);
    if (quantidade == 0) return out;

#if defined(__unix__) || defined(__APPLE__)
    std::ifstream urandom("/dev/urandom", std::ios::binary);
    if (urandom) {
        urandom.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(quantidade));
        if (static_cast<size_t>(urandom.gcount()) == quantidade) {
            return out;
        }
    }
#endif

    std::random_device rd;
    for (size_t i = 0; i < quantidade; ++i) {
        out[i] = static_cast<uint8_t>(rd() & 0xFFu);
    }
    return out;
}

bool ehHashSenha(const std::string& valor) {
    return valor.rfind("$pbkdf2-sha256$", 0) == 0;
}

std::string gerarHashSenha(const std::string& senha, uint32_t iteracoes) {
    auto salt = gerarBytesAleatorios(SALT_BYTES_PADRAO);
    auto derived = pbkdf2HmacSha256(senha, salt, iteracoes, 32u);
    std::ostringstream oss;
    oss << "$pbkdf2-sha256$" << iteracoes << "$"
        << bytesParaHex(salt) << "$" << bytesParaHex(derived);
    return oss.str();
}

bool verificarHashSenha(const std::string& senha, const std::string& hashArmazenado) {
    if (!ehHashSenha(hashArmazenado)) {
        return false;
    }
    // Formato: $pbkdf2-sha256$<iter>$<salt_hex>$<hash_hex>
    const std::string prefixo = "$pbkdf2-sha256$";
    size_t p1 = prefixo.size();
    size_t p2 = hashArmazenado.find('$', p1);
    if (p2 == std::string::npos) return false;
    size_t p3 = hashArmazenado.find('$', p2 + 1);
    if (p3 == std::string::npos) return false;

    std::string iterStr = hashArmazenado.substr(p1, p2 - p1);
    std::string saltHex = hashArmazenado.substr(p2 + 1, p3 - p2 - 1);
    std::string hashHex = hashArmazenado.substr(p3 + 1);
    if (iterStr.empty() || saltHex.empty() || hashHex.empty()) return false;

    uint32_t iteracoes = 0;
    try {
        unsigned long val = std::stoul(iterStr);
        if (val == 0 || val > 5000000UL) return false;
        iteracoes = static_cast<uint32_t>(val);
    } catch (const std::exception&) {
        return false;
    }

    std::vector<uint8_t> salt;
    std::vector<uint8_t> esperado;
    if (!hexParaBytes(saltHex, salt) || !hexParaBytes(hashHex, esperado)) return false;
    if (salt.empty() || esperado.empty()) return false;

    auto calculado = pbkdf2HmacSha256(senha, salt, iteracoes, esperado.size());
    std::string esperadoHex = bytesParaHex(esperado);
    std::string calculadoHex = bytesParaHex(calculado);
    return compararTempoConstante(esperadoHex, calculadoHex);
}

} // namespace seguranca

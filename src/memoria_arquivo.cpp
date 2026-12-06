/**
 * @file memoria_arquivo.cpp
 * @brief Implementação de ArquivoMemoria (região de memória da JVM em arquivo).
 */
#include "memoria_arquivo.hpp"

#include <cstring>
#include <string>

namespace jvm {

ArquivoMemoria::ArquivoMemoria()
    : arquivo_(nullptr), usado_(0u), pico_(0u), limite_(0u), tamanhoFisico_(0u), cache_(true),
      leituras_(0u), escritas_(0u), paginas_() {
    caminho_[0] = '\0';
    for (u4 i = 0; i < NUM_PAGINAS; ++i) {
        numeroPagina_[i] = -1;
        suja_[i] = false;
    }
}

ArquivoMemoria::~ArquivoMemoria() {
    try {
        fechar(false);
    } catch (...) {
        // destrutor não propaga exceções
    }
}

void ArquivoMemoria::abrir(const char* caminho, u4 limite, bool usarCache, u4 reservado) {
    fechar(false);
    std::size_t n = std::strlen(caminho);
    if (n >= TAM_MAX_CAMINHO) {
        throw ErroExecucao("caminho de arquivo de memoria muito longo");
    }
    std::memcpy(caminho_, caminho, n + 1u);
    arquivo_ = std::fopen(caminho_, "w+b");
    if (arquivo_ == nullptr) {
        throw ErroExecucao(std::string("nao foi possivel criar o arquivo de memoria '") + caminho_ +
                           "'");
    }
    limite_ = limite;
    cache_ = usarCache;
    tamanhoFisico_ = 0u;
    leituras_ = 0u;
    escritas_ = 0u;
    for (u4 i = 0; i < NUM_PAGINAS; ++i) {
        numeroPagina_[i] = -1;
        suja_[i] = false;
    }
    usado_ = 0u;
    pico_ = 0u;
    u4 off = 0u;
    if (reservado > 0u && !alocar(reservado, off)) {
        throw ErroExecucao("limite do arquivo de memoria menor que a area reservada");
    }
}

void ArquivoMemoria::fechar(bool apagar) {
    if (arquivo_ == nullptr) {
        return;
    }
    sincronizar();
    std::fclose(arquivo_);
    arquivo_ = nullptr;
    if (apagar) {
        std::remove(caminho_);
    }
}

bool ArquivoMemoria::aberto() const {
    return arquivo_ != nullptr;
}

bool ArquivoMemoria::alocar(u4 bytes, u4& offset) {
    if (bytes > limite_ || usado_ > limite_ - bytes) {
        return false;
    }
    offset = usado_;
    usado_ += bytes;
    if (usado_ > pico_) {
        pico_ = usado_;
    }
    // zera o bloco em pedaços de até uma página
    static const u1 zeros[TAM_PAGINA] = {0};
    u4 pos = offset;
    u4 resta = bytes;
    while (resta > 0u) {
        const u4 parte = resta < TAM_PAGINA ? resta : TAM_PAGINA;
        escrever(pos, zeros, parte);
        pos += parte;
        resta -= parte;
    }
    return true;
}

void ArquivoMemoria::liberarAte(u4 novoUsado) {
    if (novoUsado <= usado_) {
        usado_ = novoUsado;
    }
}

u4 ArquivoMemoria::usado() const {
    return usado_;
}

u4 ArquivoMemoria::pico() const {
    return pico_;
}

void ArquivoMemoria::conferirIntervalo(u4 offset, u4 n) const {
    if (arquivo_ == nullptr) {
        throw ErroExecucao("acesso a arquivo de memoria fechado");
    }
    if (offset > usado_ || n > usado_ - offset) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), " (offset %lu, %lu bytes, em uso %lu)",
                      static_cast<unsigned long>(offset), static_cast<unsigned long>(n),
                      static_cast<unsigned long>(usado_));
        throw ErroExecucao(std::string("acesso fora da regiao em uso de '") + caminho_ + "'" + msg);
    }
}

void ArquivoMemoria::gravarMoldura(u4 moldura) {
    const u4 pagina = static_cast<u4>(numeroPagina_[moldura]);
    escreverDireto(pagina * TAM_PAGINA, paginas_[moldura], TAM_PAGINA);
    suja_[moldura] = false;
}

u4 ArquivoMemoria::carregarPagina(u4 pagina) {
    const u4 moldura = pagina % NUM_PAGINAS;
    if (numeroPagina_[moldura] == static_cast<std::int64_t>(pagina)) {
        return moldura;
    }
    if (numeroPagina_[moldura] >= 0 && suja_[moldura]) {
        gravarMoldura(moldura);
    }
    lerDireto(pagina * TAM_PAGINA, paginas_[moldura], TAM_PAGINA);
    numeroPagina_[moldura] = static_cast<std::int64_t>(pagina);
    suja_[moldura] = false;
    return moldura;
}

void ArquivoMemoria::lerDireto(u4 offset, void* destino, u4 n) {
    u1* d = static_cast<u1*>(destino);
    u4 disponivel = 0u;
    if (offset < tamanhoFisico_) {
        disponivel = tamanhoFisico_ - offset;
        if (disponivel > n) {
            disponivel = n;
        }
    }
    if (disponivel > 0u) {
        if (std::fseek(arquivo_, static_cast<long>(offset), SEEK_SET) != 0 ||
            std::fread(d, 1u, disponivel, arquivo_) != disponivel) {
            throw ErroExecucao(std::string("falha ao ler o arquivo de memoria '") + caminho_ + "'");
        }
        ++leituras_;
    }
    if (disponivel < n) {
        std::memset(d + disponivel, 0, n - disponivel);
    }
}

void ArquivoMemoria::escreverDireto(u4 offset, const void* origem, u4 n) {
    if (offset > tamanhoFisico_) {
        // preenche o buraco com zeros para não depender do comportamento do fseek além do fim
        static const u1 zeros[TAM_PAGINA] = {0};
        if (std::fseek(arquivo_, static_cast<long>(tamanhoFisico_), SEEK_SET) != 0) {
            throw ErroExecucao(std::string("falha ao posicionar no arquivo de memoria '") +
                               caminho_ + "'");
        }
        u4 falta = offset - tamanhoFisico_;
        while (falta > 0u) {
            const u4 parte = falta < TAM_PAGINA ? falta : TAM_PAGINA;
            if (std::fwrite(zeros, 1u, parte, arquivo_) != parte) {
                throw ErroExecucao(std::string("falha ao escrever no arquivo de memoria '") +
                                   caminho_ + "'");
            }
            falta -= parte;
        }
        tamanhoFisico_ = offset;
    }
    if (std::fseek(arquivo_, static_cast<long>(offset), SEEK_SET) != 0 ||
        std::fwrite(origem, 1u, n, arquivo_) != n) {
        throw ErroExecucao(std::string("falha ao escrever no arquivo de memoria '") + caminho_ +
                           "'");
    }
    ++escritas_;
    if (offset + n > tamanhoFisico_) {
        tamanhoFisico_ = offset + n;
    }
}

void ArquivoMemoria::ler(u4 offset, void* destino, u4 n) {
    conferirIntervalo(offset, n);
    if (!cache_) {
        lerDireto(offset, destino, n);
        return;
    }
    u1* d = static_cast<u1*>(destino);
    while (n > 0u) {
        const u4 pagina = offset / TAM_PAGINA;
        const u4 dentro = offset % TAM_PAGINA;
        u4 parte = TAM_PAGINA - dentro;
        if (parte > n) {
            parte = n;
        }
        const u4 moldura = carregarPagina(pagina);
        std::memcpy(d, &paginas_[moldura][dentro], parte);
        d += parte;
        offset += parte;
        n -= parte;
    }
}

void ArquivoMemoria::escrever(u4 offset, const void* origem, u4 n) {
    conferirIntervalo(offset, n);
    if (!cache_) {
        escreverDireto(offset, origem, n);
        return;
    }
    const u1* o = static_cast<const u1*>(origem);
    while (n > 0u) {
        const u4 pagina = offset / TAM_PAGINA;
        const u4 dentro = offset % TAM_PAGINA;
        u4 parte = TAM_PAGINA - dentro;
        if (parte > n) {
            parte = n;
        }
        const u4 moldura = carregarPagina(pagina);
        std::memcpy(&paginas_[moldura][dentro], o, parte);
        suja_[moldura] = true;
        o += parte;
        offset += parte;
        n -= parte;
    }
}

u1 ArquivoMemoria::lerU1(u4 offset) {
    u1 b = 0u;
    ler(offset, &b, 1u);
    return b;
}

u2 ArquivoMemoria::lerU2(u4 offset) {
    u1 b[2];
    ler(offset, b, 2u);
    return static_cast<u2>((static_cast<u2>(b[0]) << 8) | static_cast<u2>(b[1]));
}

u4 ArquivoMemoria::lerU4(u4 offset) {
    u1 b[4];
    ler(offset, b, 4u);
    return (static_cast<u4>(b[0]) << 24) | (static_cast<u4>(b[1]) << 16) |
           (static_cast<u4>(b[2]) << 8) | static_cast<u4>(b[3]);
}

std::uint64_t ArquivoMemoria::lerU8(u4 offset) {
    u1 b[8];
    ler(offset, b, 8u);
    std::uint64_t v = 0u;
    for (int i = 0; i < 8; ++i) {
        v = (v << 8) | static_cast<std::uint64_t>(b[i]);
    }
    return v;
}

void ArquivoMemoria::escreverU1(u4 offset, u1 v) {
    escrever(offset, &v, 1u);
}

void ArquivoMemoria::escreverU2(u4 offset, u2 v) {
    u1 b[2];
    b[0] = static_cast<u1>(v >> 8);
    b[1] = static_cast<u1>(v & 0xFFu);
    escrever(offset, b, 2u);
}

void ArquivoMemoria::escreverU4(u4 offset, u4 v) {
    u1 b[4];
    b[0] = static_cast<u1>(v >> 24);
    b[1] = static_cast<u1>((v >> 16) & 0xFFu);
    b[2] = static_cast<u1>((v >> 8) & 0xFFu);
    b[3] = static_cast<u1>(v & 0xFFu);
    escrever(offset, b, 4u);
}

void ArquivoMemoria::escreverU8(u4 offset, std::uint64_t v) {
    u1 b[8];
    for (int i = 7; i >= 0; --i) {
        b[i] = static_cast<u1>(v & 0xFFu);
        v >>= 8;
    }
    escrever(offset, b, 8u);
}

void ArquivoMemoria::sincronizar() {
    if (arquivo_ == nullptr) {
        return;
    }
    if (cache_) {
        for (u4 i = 0; i < NUM_PAGINAS; ++i) {
            if (numeroPagina_[i] >= 0 && suja_[i]) {
                gravarMoldura(i);
            }
        }
    }
    std::fflush(arquivo_);
}

const char* ArquivoMemoria::caminho() const {
    return caminho_;
}

unsigned long ArquivoMemoria::leiturasDisco() const {
    return leituras_;
}

unsigned long ArquivoMemoria::escritasDisco() const {
    return escritas_;
}

} // namespace jvm

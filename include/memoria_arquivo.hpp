/**
 * @file memoria_arquivo.hpp
 * @brief Memória da JVM guardada em arquivo binário do sistema operacional.
 *
 * O interpretador não mantém uma "heap" em RAM: a pilha de frames, os objetos, os
 * arrays e os campos estáticos ficam em arquivos binários (um por região), endereçados
 * por offset. ArquivoMemoria é o "disco" de uma região: oferece leitura e escrita de
 * bytes em qualquer offset e um alocador sequencial (bump allocator).
 *
 * Para não fazer uma chamada ao sistema a cada byte, há um cache de páginas com
 * tamanho fixo (NUM_PAGINAS x TAM_PAGINA bytes) dentro do próprio objeto, sem alocação
 * dinâmica: mapeamento direto (página p vai para a moldura p % NUM_PAGINAS) e escrita
 * adiada (write-back) das páginas sujas. Com o cache desligado (--sem-cache), toda
 * leitura e escrita vai direto ao arquivo (fseek + fread/fwrite).
 */
#ifndef JVM_MEMORIA_ARQUIVO_HPP
#define JVM_MEMORIA_ARQUIVO_HPP

#include <cstddef>
#include <cstdio>
#include <cstdint>

#include "tipos.hpp"

namespace jvm {

/** @brief Tamanho máximo do caminho de um arquivo de memória (inclui o '\\0'). */
const std::size_t TAM_MAX_CAMINHO = 1024u;

/**
 * @brief Uma região de memória da JVM guardada num arquivo binário.
 *
 * @details Uso típico: abrir(), alocar() para reservar blocos, lerU4()/escreverU4() etc.
 * para acessar os bytes e fechar() no fim (apagando o arquivo, salvo --manter-arquivos).
 * Os valores multibyte são gravados em big-endian, como no .class, de modo que o
 * arquivo tem o mesmo conteúdo em qualquer máquina (Linux ou Windows).
 * O objeto é grande (contém o cache de páginas) e deve ter duração estática.
 */
class ArquivoMemoria {
public:
    /** @brief Tamanho de uma página do cache, em bytes. */
    static const u4 TAM_PAGINA = 4096u;
    /** @brief Quantidade de molduras de página do cache. */
    static const u4 NUM_PAGINAS = 64u;

    /**
     * @brief Cria uma região fechada.
     * @details Nenhum arquivo é criado até abrir().
     */
    ArquivoMemoria();
    /**
     * @brief Fecha o arquivo, se aberto (sem apagar).
     * @details Grava as páginas sujas antes de fechar.
     */
    ~ArquivoMemoria();

    /**
     * @brief Cria o arquivo e prepara a região.
     * @param[in] caminho caminho do arquivo a criar (sobrescrito se existir).
     * @param[in] limite tamanho máximo da região, em bytes.
     * @param[in] usarCache false para ir sempre direto ao arquivo.
     * @param[in] reservado bytes iniciais reservados (o offset 0 nunca é devolvido por alocar()).
     * @details Abre com fopen(..., "w+b") (binário: sem conversão de fim de linha no Windows),
     * zera o cache e marca @p reservado bytes como usados.
     * @exception ErroExecucao se o arquivo não puder ser criado.
     */
    void abrir(const char* caminho, u4 limite, bool usarCache, u4 reservado);
    /**
     * @brief Grava o cache, fecha e opcionalmente apaga o arquivo.
     * @param[in] apagar true para remover o arquivo do disco.
     * @details Seguro de chamar com a região fechada.
     */
    void fechar(bool apagar);
    /**
     * @brief Diz se a região está aberta.
     * @return true entre abrir() e fechar().
     * @details Apenas consulta o ponteiro do arquivo.
     */
    bool aberto() const;

    /**
     * @brief Reserva um bloco no fim da região e o zera.
     * @param[in] bytes tamanho do bloco.
     * @param[out] offset início do bloco.
     * @return false se o limite da região seria ultrapassado (nada é reservado).
     * @details Alocador sequencial: o bloco começa em usado() e usado() avança.
     * O bloco é zerado explicitamente, pois pode reaproveitar bytes antigos (pilha).
     */
    bool alocar(u4 bytes, u4& offset);
    /**
     * @brief Devolve à região tudo o que está depois de @p novoUsado.
     * @param[in] novoUsado novo valor de usado() (deve ser <= usado()).
     * @details Usada pela pilha de frames ao desempilhar. O arquivo não é truncado.
     */
    void liberarAte(u4 novoUsado);
    /**
     * @brief Bytes em uso (topo do alocador).
     * @return o offset do próximo bloco a ser alocado.
     * @details Inclui os bytes reservados no início.
     */
    u4 usado() const;
    /**
     * @brief Maior valor que usado() já atingiu.
     * @return o pico de uso, em bytes.
     * @details Estatística mostrada com --estatisticas.
     */
    u4 pico() const;

    /**
     * @brief Copia bytes da região para a memória.
     * @param[in] offset início na região.
     * @param[out] destino buffer de destino.
     * @param[in] n quantidade de bytes.
     * @details Atravessa páginas quando necessário. Bytes nunca escritos valem 0.
     * @exception ErroExecucao se [offset, offset+n) sair da região em uso.
     */
    void ler(u4 offset, void* destino, u4 n);
    /**
     * @brief Copia bytes da memória para a região.
     * @param[in] offset início na região.
     * @param[in] origem buffer de origem.
     * @param[in] n quantidade de bytes.
     * @details Com cache, marca as páginas como sujas; sem cache, escreve no arquivo.
     * @exception ErroExecucao se [offset, offset+n) sair da região em uso.
     */
    void escrever(u4 offset, const void* origem, u4 n);

    /** @brief Lê 1 byte. @param[in] offset posição. @return o byte. @details Usa ler(). */
    u1 lerU1(u4 offset);
    /** @brief Lê 2 bytes big-endian. @param[in] offset posição. @return o valor. @details Usa ler(). */
    u2 lerU2(u4 offset);
    /** @brief Lê 4 bytes big-endian. @param[in] offset posição. @return o valor. @details Usa ler(). */
    u4 lerU4(u4 offset);
    /** @brief Lê 8 bytes big-endian. @param[in] offset posição. @return o valor. @details Usa ler(). */
    std::uint64_t lerU8(u4 offset);
    /** @brief Grava 1 byte. @param[in] offset posição. @param[in] v valor. @details Usa escrever(). */
    void escreverU1(u4 offset, u1 v);
    /** @brief Grava 2 bytes big-endian. @param[in] offset posição. @param[in] v valor. @details Usa escrever(). */
    void escreverU2(u4 offset, u2 v);
    /** @brief Grava 4 bytes big-endian. @param[in] offset posição. @param[in] v valor. @details Usa escrever(). */
    void escreverU4(u4 offset, u4 v);
    /** @brief Grava 8 bytes big-endian. @param[in] offset posição. @param[in] v valor. @details Usa escrever(). */
    void escreverU8(u4 offset, std::uint64_t v);

    /**
     * @brief Grava no arquivo todas as páginas sujas do cache.
     * @details Chamada em fechar() e pode ser chamada a qualquer momento (por exemplo,
     * para inspecionar o arquivo com --manter-arquivos).
     */
    void sincronizar();

    /**
     * @brief Caminho do arquivo.
     * @return o caminho passado a abrir() ("" se fechada).
     * @details Texto guardado num buffer fixo.
     */
    const char* caminho() const;
    /**
     * @brief Quantas vezes o arquivo foi lido (fread).
     * @return o contador.
     * @details Estatística mostrada com --estatisticas.
     */
    unsigned long leiturasDisco() const;
    /**
     * @brief Quantas vezes o arquivo foi escrito (fwrite).
     * @return o contador.
     * @details Estatística mostrada com --estatisticas.
     */
    unsigned long escritasDisco() const;

private:
    /**
     * @brief Confere que [offset, offset+n) está dentro da região em uso.
     * @param[in] offset início.
     * @param[in] n tamanho.
     * @details Evita ler/escrever fora dos blocos alocados (referência inválida).
     * @exception ErroExecucao se o intervalo for inválido.
     */
    void conferirIntervalo(u4 offset, u4 n) const;
    /**
     * @brief Garante que a página @p pagina está numa moldura e devolve a moldura.
     * @param[in] pagina número da página (offset / TAM_PAGINA).
     * @return índice da moldura.
     * @details Se a moldura tem outra página, grava-a (se suja) e lê a nova do arquivo
     * (completando com zeros o que estiver além do fim físico do arquivo).
     */
    u4 carregarPagina(u4 pagina);
    /**
     * @brief Grava uma moldura suja no arquivo.
     * @param[in] moldura índice da moldura.
     * @details fseek para pagina * TAM_PAGINA e fwrite da página inteira.
     * @exception ErroExecucao se a escrita falhar.
     */
    void gravarMoldura(u4 moldura);
    /**
     * @brief Leitura direta do arquivo (sem cache).
     * @param[in] offset posição.
     * @param[out] destino buffer.
     * @param[in] n quantidade de bytes.
     * @details Bytes além do fim físico do arquivo valem 0.
     */
    void lerDireto(u4 offset, void* destino, u4 n);
    /**
     * @brief Escrita direta no arquivo (sem cache).
     * @param[in] offset posição.
     * @param[in] origem buffer.
     * @param[in] n quantidade de bytes.
     * @details fseek + fwrite; atualiza o tamanho físico.
     * @exception ErroExecucao se a escrita falhar.
     */
    void escreverDireto(u4 offset, const void* origem, u4 n);

    std::FILE* arquivo_;                    /**< Arquivo aberto (nullptr se fechada). */
    char caminho_[TAM_MAX_CAMINHO];         /**< Caminho do arquivo. */
    u4 usado_;                              /**< Topo do alocador. */
    u4 pico_;                               /**< Maior usado_ já visto. */
    u4 limite_;                             /**< Tamanho máximo da região. */
    u4 tamanhoFisico_;                      /**< Bytes já existentes no arquivo. */
    bool cache_;                            /**< true se o cache de páginas está ativo. */
    unsigned long leituras_;                /**< Contador de fread. */
    unsigned long escritas_;                /**< Contador de fwrite. */
    u1 paginas_[NUM_PAGINAS][TAM_PAGINA];   /**< Molduras do cache. */
    std::int64_t numeroPagina_[NUM_PAGINAS]; /**< Página em cada moldura (-1 = vazia). */
    bool suja_[NUM_PAGINAS];                /**< Moldura modificada desde a carga. */
};

} // namespace jvm

#endif // JVM_MEMORIA_ARQUIVO_HPP

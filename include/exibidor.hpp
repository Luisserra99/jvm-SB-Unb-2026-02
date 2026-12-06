/**
 * @file exibidor.hpp
 * @brief Exibição de um ClassFile no estilo do jclasslib.
 *
 * O exibidor escreve num std::ostream qualquer (std::cout, arquivo ou
 * std::ostringstream), nunca diretamente na saída padrão. Os rótulos são
 * ASCII sem acento, para funcionar em qualquer console do Windows; as strings
 * do constant pool saem em UTF-8 (com caracteres de controle escapados).
 */
#ifndef JVM_EXIBIDOR_HPP
#define JVM_EXIBIDOR_HPP

#include <ostream>

#include "class_file.hpp"

namespace jvm {

/**
 * @brief Exibe todas as estruturas de um arquivo .class.
 * @param[in] cf arquivo já lido por parseClassFile()/loadClassFile().
 * @param[out] out fluxo de saída que recebe o texto.
 * @details Escreve, nesta ordem, as seções:
 *  1. "INFORMACOES GERAIS": magic, versões (com o nome do Java), constant_pool_count,
 *     access_flags (hex + nomes), this_class/super_class (índice + nome),
 *     contagens e avisos de leitura;
 *  2. "CONSTANT POOL": cada entrada `[N] CONSTANT_Xxx_info` com todos os campos;
 *     os índices aparecem como `#N <valor resolvido>` e o slot seguinte a
 *     Long/Double como "(large numeric continued)";
 *  3. "INTERFACES";
 *  4. "FIELDS" e 5. "METHODS": nome, descritor, flags, declaração em Java e
 *     atributos (o Code com o bytecode desmontado, a exception_table e os
 *     atributos aninhados);
 *  6. "ATTRIBUTES" da classe.
 *
 * Nada é lido fora das estruturas do ClassFile; índices inválidos aparecem
 * como marcadores e não interrompem a exibição.
 */
void displayClassFile(const ClassFile& cf, std::ostream& out);

} // namespace jvm

#endif // JVM_EXIBIDOR_HPP

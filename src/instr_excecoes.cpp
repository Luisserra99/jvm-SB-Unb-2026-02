/** @file instr_excecoes.cpp
 * @brief Instrução de lançamento explícito de exceção.
 */
#include "instrucao.hpp"
#include "interpretador.hpp"

namespace jvm {
namespace {

/** @brief athrow (0xBF): lança a referência no topo da pilha. */
class Athrow : public Instrucao {
public:
    Athrow() : Instrucao(0xBFu, "athrow") {}
    void executar(Interpretador& vm, Frame& frame) const override {
        vm.lancarReferencia(frame.popReference());
    }
};

} // namespace

void registrarExcecoes(TabelaInstrucoes& t) {
    static const Athrow athrow;
    t.registrar(athrow);
}

} // namespace jvm

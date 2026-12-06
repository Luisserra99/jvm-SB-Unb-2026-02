/** @file instr_tipos.cpp
 * @brief Verificação de tipos de referência para checkcast, instanceof e aastore.
 */
#include "instr_tipos.hpp"

#include "area_metodos.hpp"
#include "area_objetos.hpp"
#include "instrucao.hpp"
#include "interpretador.hpp"

namespace jvm {

std::string descritorReferencia(Interpretador& vm, u4 ref) {
    AreaObjetos& objetos = vm.objetos();
    if (!objetos.ehArray(ref)) {
        return std::string("L") + vm.metodos().classe(objetos.classeDe(ref)).nome + ";";
    }
    std::string descritor(static_cast<std::size_t>(objetos.dimensoesElemento(ref)) + 1u, '[');
    const u1 base = objetos.tipoBase(ref);
    if (base == T_REFERENCIA) {
        descritor += 'L';
        descritor += vm.metodos().classe(objetos.classeDe(ref)).nome;
        descritor += ';';
    } else {
        descritor += AreaObjetos::descritorDeTipo(base);
    }
    return descritor;
}

namespace {
bool descritorClasse(const std::string& tipo) {
    return tipo.size() >= 3u && tipo[0] == 'L' && tipo[tipo.size() - 1u] == ';';
}

bool compativeis(Interpretador& vm, const std::string& origem, const std::string& destino) {
    if (origem.empty() || destino.empty()) {
        throw ErroExecucao("descritor de referencia vazio");
    }
    if (origem[0] == '[') {
        if (destino[0] == '[') {
            const std::string o = origem.substr(1u), d = destino.substr(1u);
            if (o.empty() || d.empty()) throw ErroExecucao("descritor de array invalido");
            const bool oRef = o[0] == '[' || o[0] == 'L';
            const bool dRef = d[0] == '[' || d[0] == 'L';
            return oRef && dRef ? compativeis(vm, o, d) : (!oRef && !dRef && o == d);
        }
        return destino == "Ljava/lang/Object;" || destino == "Ljava/lang/Cloneable;" ||
               destino == "Ljava/io/Serializable;";
    }
    if (!descritorClasse(origem)) throw ErroExecucao("descritor de origem invalido");
    if (destino[0] == '[') return false;
    if (!descritorClasse(destino)) throw ErroExecucao("descritor de destino invalido");
    const std::string o = origem.substr(1u, origem.size() - 2u);
    const std::string d = destino.substr(1u, destino.size() - 2u);
    const u2 destinoId = vm.carregarClasse(d.c_str());
    if (destinoId == CLASSE_NENHUMA) return false;
    const u2 origemId = vm.carregarClasse(o.c_str());
    if (origemId == CLASSE_NENHUMA) return false;
    return vm.metodos().ehSubclasse(origemId, destinoId);
}

class InstrucaoTipo : public Instrucao {
public:
    InstrucaoTipo(u1 opcode, const char* nome, bool cast) : Instrucao(opcode, nome), cast_(cast) {}
    void executar(Interpretador& vm, Frame& frame) const override {
        const u2 indice = frame.readU2();
        const char* nome = vm.nomeClasseCp(frame, indice);
        const std::string destino = nome[0] == '[' ? std::string(nome) : std::string("L") + nome + ";";
        // A resolução de classe pode falhar mesmo quando o tipo não coincide.
        const std::size_t base = destino.find_first_not_of('[');
        if (base == std::string::npos) throw ErroExecucao("descritor de array invalido");
        if (destino[base] == 'L') {
            const std::string classe = destino.substr(base);
            if (!descritorClasse(classe)) throw ErroExecucao("descritor de classe invalido");
            const std::string nomeClasse = classe.substr(1u, classe.size() - 2u);
            if (vm.carregarClasse(nomeClasse.c_str()) == CLASSE_NENHUMA) return;
        }
        const u4 ref = frame.popReference();
        if (ref == REFERENCIA_NULA) {
            if (cast_) frame.pushReference(ref); else frame.pushInt(0);
            return;
        }
        const bool compativel = compativeis(vm, descritorReferencia(vm, ref), destino);
        if (vm.excecaoPendente()) return;
        if (!cast_) {
            frame.pushInt(compativel ? 1 : 0);
        } else if (compativel) {
            frame.pushReference(ref);
        } else {
            vm.lancarExcecao(EXC_CAST, nullptr);
        }
    }
private:
    bool cast_;
};
}

bool tiposReferenciaCompativeis(Interpretador& vm, const std::string& origem, const std::string& destino) {
    return compativeis(vm, origem, destino);
}

void registrarTipos(TabelaInstrucoes& tabela) {
    static const InstrucaoTipo checkcast(0xC0u, "checkcast", true);
    static const InstrucaoTipo instancia(0xC1u, "instanceof", false);
    tabela.registrar(checkcast);
    tabela.registrar(instancia);
}
}

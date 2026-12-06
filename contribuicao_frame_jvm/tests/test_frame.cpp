#include "frame.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace jvm;

template <typename Exception, typename Function>
void deveLancar(Function function) {
    bool lancou = false;
    try { function(); }
    catch (const Exception&) { lancou = true; }
    assert(lancou);
}

int main() {
    // Locais: int ocupa um slot; long/double ocupam dois.
    Frame frame(4u, 4u, std::vector<std::uint8_t>{0x12u, 0x34u, 0x7Fu});
    frame.storeLocal(0u, Value::fromInt(42));
    assert(frame.loadLocal(0u).asInt() == 42);

    frame.storeLocal(1u, Value::fromLong(9000000000LL));
    assert(frame.loadLocal(1u).asLong() == 9000000000LL);
    deveLancar<std::logic_error>([&frame]() { frame.loadLocal(2u); }); // segundo slot

    // Escrever no segundo slot invalida o long que ocupava [1, 2].
    frame.storeLocal(2u, Value::fromInt(7));
    deveLancar<std::logic_error>([&frame]() { frame.loadLocal(1u); });
    assert(frame.loadLocal(2u).asInt() == 7);

    // Pilha de operandos respeita max_stack em slots, nao em quantidade de valores.
    frame.push(Value::fromLong(10LL));
    assert(frame.operandSlotsUsed() == 2u);
    frame.push(Value::fromInt(3));
    assert(frame.operandSlotsUsed() == 3u);
    assert(frame.pop().asInt() == 3);
    assert(frame.pop().asLong() == 10LL);
    assert(frame.operandSlotsUsed() == 0u);
    deveLancar<std::underflow_error>([&frame]() { frame.pop(); });

    // O leitor de operandos trabalha em big-endian.
    assert(frame.readU2() == 0x1234u);
    assert(frame.pc() == 2u);
    assert(frame.readU1() == 0x7Fu);
    deveLancar<std::out_of_range>([&frame]() { frame.readU1(); });

    // Pilha de frames: push/current/pop e erro quando vazia.
    FrameStack stack;
    std::unique_ptr<Frame> first(new Frame(2u, 1u, std::vector<std::uint8_t>()));
    stack.push(std::move(first));
    assert(stack.size() == 1u);
    stack.current().storeLocal(0u, Value::fromInt(99));
    assert(stack.current().loadLocal(0u).asInt() == 99);
    std::unique_ptr<Frame> returned = stack.pop();
    assert(returned->loadLocal(0u).asInt() == 99);
    assert(stack.empty());
    deveLancar<std::underflow_error>([&stack]() { stack.current(); });

    std::cout << "OK: testes de Frame e FrameStack passaram\n";
    return 0;
}

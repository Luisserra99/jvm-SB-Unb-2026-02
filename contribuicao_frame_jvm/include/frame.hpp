/**
 * @file frame.hpp
 * @brief Frame de execucao e pilha de frames (prototipo inicial).
 */
#ifndef JVM_FRAME_HPP
#define JVM_FRAME_HPP

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "value.hpp"

namespace jvm {

/** @brief Contexto de execucao de uma chamada de metodo. */
class Frame {
public:
    Frame(std::size_t maxStackSlots, std::size_t maxLocals,
          const std::vector<std::uint8_t>& bytecode);

    std::size_t pc() const;
    void setPc(std::size_t newPc);
    std::size_t codeSize() const;
    std::uint8_t readU1();
    std::uint16_t readU2();

    void push(const Value& value);
    Value pop();
    const Value& peek() const;
    std::size_t operandSlotsUsed() const;
    std::size_t operandCount() const;

    void storeLocal(std::size_t index, const Value& value);
    Value loadLocal(std::size_t index) const;
    std::size_t localCount() const;

private:
    void clearWideValueAt(std::size_t index);
    void checkLocalIndex(std::size_t index) const;

    std::size_t pc_;
    std::size_t maxStackSlots_;
    std::size_t operandSlotsUsed_;
    std::vector<std::uint8_t> bytecode_;
    std::vector<Value> locals_;
    std::vector<Value> operandStack_;
};

/** @brief Pilha LIFO dos frames ativos da maquina virtual. */
class FrameStack {
public:
    void push(std::unique_ptr<Frame> frame);
    std::unique_ptr<Frame> pop();
    Frame& current();
    const Frame& current() const;
    bool empty() const;
    std::size_t size() const;

private:
    std::vector<std::unique_ptr<Frame> > frames_;
};

} // namespace jvm

#endif // JVM_FRAME_HPP

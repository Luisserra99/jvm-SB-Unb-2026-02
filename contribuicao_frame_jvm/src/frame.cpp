/** @file frame.cpp @brief Implementacao inicial de Value, Frame e FrameStack. */
#include "frame.hpp"

#include <stdexcept>
#include <utility>

namespace jvm {

Value::Value()
    : type_(TOP), intValue_(0), longValue_(0), floatValue_(0.0f),
      doubleValue_(0.0), referenceValue_(0) {}

Value::Value(Type type)
    : type_(type), intValue_(0), longValue_(0), floatValue_(0.0f),
      doubleValue_(0.0), referenceValue_(0) {}

Value Value::fromInt(std::int32_t value) {
    Value result(INT); result.intValue_ = value; return result;
}
Value Value::fromLong(std::int64_t value) {
    Value result(LONG); result.longValue_ = value; return result;
}
Value Value::fromFloat(float value) {
    Value result(FLOAT); result.floatValue_ = value; return result;
}
Value Value::fromDouble(double value) {
    Value result(DOUBLE); result.doubleValue_ = value; return result;
}
Value Value::fromReference(std::uint32_t id) {
    Value result(REFERENCE); result.referenceValue_ = id; return result;
}

Value::Type Value::type() const { return type_; }

std::size_t Value::slots() const {
    return (type_ == LONG || type_ == DOUBLE) ? 2u : (type_ == TOP ? 0u : 1u);
}

std::int32_t Value::asInt() const {
    if (type_ != INT) throw std::logic_error("Value nao e int");
    return intValue_;
}
std::int64_t Value::asLong() const {
    if (type_ != LONG) throw std::logic_error("Value nao e long");
    return longValue_;
}
float Value::asFloat() const {
    if (type_ != FLOAT) throw std::logic_error("Value nao e float");
    return floatValue_;
}
double Value::asDouble() const {
    if (type_ != DOUBLE) throw std::logic_error("Value nao e double");
    return doubleValue_;
}
std::uint32_t Value::asReference() const {
    if (type_ != REFERENCE) throw std::logic_error("Value nao e referencia");
    return referenceValue_;
}

Frame::Frame(std::size_t maxStackSlots, std::size_t maxLocals,
             const std::vector<std::uint8_t>& bytecode)
    : pc_(0), maxStackSlots_(maxStackSlots), operandSlotsUsed_(0),
      bytecode_(bytecode), locals_(maxLocals), operandStack_() {
    operandStack_.reserve(maxStackSlots);
}

std::size_t Frame::pc() const { return pc_; }
void Frame::setPc(std::size_t newPc) {
    if (newPc > bytecode_.size()) throw std::out_of_range("pc fora do bytecode");
    pc_ = newPc;
}
std::size_t Frame::codeSize() const { return bytecode_.size(); }

std::uint8_t Frame::readU1() {
    if (pc_ >= bytecode_.size()) throw std::out_of_range("fim inesperado do bytecode");
    return bytecode_[pc_++];
}

std::uint16_t Frame::readU2() {
    if (bytecode_.size() - pc_ < 2u) throw std::out_of_range("operando u2 truncado");
    const std::uint16_t value = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytecode_[pc_]) << 8) |
        static_cast<std::uint16_t>(bytecode_[pc_ + 1u]));
    pc_ += 2u;
    return value;
}

void Frame::push(const Value& value) {
    if (value.type() == Value::TOP) throw std::invalid_argument("nao e permitido empilhar TOP");
    const std::size_t slots = value.slots();
    if (slots > maxStackSlots_ - operandSlotsUsed_) {
        throw std::overflow_error("max_stack excedido");
    }
    operandStack_.push_back(value);
    operandSlotsUsed_ += slots;
}

Value Frame::pop() {
    if (operandStack_.empty()) throw std::underflow_error("pilha de operandos vazia");
    const Value value = operandStack_.back();
    operandStack_.pop_back();
    operandSlotsUsed_ -= value.slots();
    return value;
}

const Value& Frame::peek() const {
    if (operandStack_.empty()) throw std::underflow_error("pilha de operandos vazia");
    return operandStack_.back();
}
std::size_t Frame::operandSlotsUsed() const { return operandSlotsUsed_; }
std::size_t Frame::operandCount() const { return operandStack_.size(); }

void Frame::checkLocalIndex(std::size_t index) const {
    if (index >= locals_.size()) throw std::out_of_range("indice de variavel local invalido");
}

void Frame::clearWideValueAt(std::size_t index) {
    if (index >= locals_.size()) return;
    const Value::Type type = locals_[index].type();
    if (type == Value::LONG || type == Value::DOUBLE) {
        locals_[index] = Value();
        if (index + 1u < locals_.size()) locals_[index + 1u] = Value();
    } else if (index > 0u) {
        const Value::Type previous = locals_[index - 1u].type();
        if (previous == Value::LONG || previous == Value::DOUBLE) {
            locals_[index - 1u] = Value();
            locals_[index] = Value();
        }
    }
}

void Frame::storeLocal(std::size_t index, const Value& value) {
    checkLocalIndex(index);
    if (value.type() == Value::TOP) throw std::invalid_argument("nao e permitido armazenar TOP");
    const std::size_t slots = value.slots();
    if (slots == 2u && index + 1u >= locals_.size()) {
        throw std::out_of_range("valor long/double ultrapassa max_locals");
    }

    clearWideValueAt(index);
    if (slots == 2u) clearWideValueAt(index + 1u);
    locals_[index] = value;
    if (slots == 2u) locals_[index + 1u] = Value(); // segundo slot (TOP)
}

Value Frame::loadLocal(std::size_t index) const {
    checkLocalIndex(index);
    if (locals_[index].type() == Value::TOP) {
        throw std::logic_error("variavel local nao inicializada ou segundo slot de long/double");
    }
    if (locals_[index].slots() == 2u && index + 1u >= locals_.size()) {
        throw std::logic_error("valor categoria 2 inconsistente em locals");
    }
    return locals_[index];
}
std::size_t Frame::localCount() const { return locals_.size(); }

void FrameStack::push(std::unique_ptr<Frame> frame) {
    if (!frame) throw std::invalid_argument("nao e permitido empilhar frame nulo");
    frames_.push_back(std::move(frame));
}

std::unique_ptr<Frame> FrameStack::pop() {
    if (frames_.empty()) throw std::underflow_error("pilha de frames vazia");
    std::unique_ptr<Frame> frame = std::move(frames_.back());
    frames_.pop_back();
    return frame;
}

Frame& FrameStack::current() {
    if (frames_.empty()) throw std::underflow_error("nao existe frame atual");
    return *frames_.back();
}
const Frame& FrameStack::current() const {
    if (frames_.empty()) throw std::underflow_error("nao existe frame atual");
    return *frames_.back();
}
bool FrameStack::empty() const { return frames_.empty(); }
std::size_t FrameStack::size() const { return frames_.size(); }

} // namespace jvm

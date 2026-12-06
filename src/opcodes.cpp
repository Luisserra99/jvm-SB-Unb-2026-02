/**
 * @file opcodes.cpp
 * @brief Tabela dos 256 opcodes (copiada de INSTRUCOES_JVM.md, seção 4.3) e consultas.
 */
#include "opcodes.hpp"

#include "constant_pool.hpp"

namespace jvm {

/**
 * @brief Tabela indexada pelo opcode: mnemônico, formato e bytes de operando.
 * @details Gerada automaticamente a partir de INSTRUCOES_JVM.md (seção 4.3),
 * que foi conferida contra a JVMS SE 8 e contra o javap em todos os exemplos.
 */
static const OpcodeInfo TABELA_OPCODES[256] = {
    /* 0x00 */ {"nop", OperandFormat::NONE, 0},
    /* 0x01 */ {"aconst_null", OperandFormat::NONE, 0},
    /* 0x02 */ {"iconst_m1", OperandFormat::NONE, 0},
    /* 0x03 */ {"iconst_0", OperandFormat::NONE, 0},
    /* 0x04 */ {"iconst_1", OperandFormat::NONE, 0},
    /* 0x05 */ {"iconst_2", OperandFormat::NONE, 0},
    /* 0x06 */ {"iconst_3", OperandFormat::NONE, 0},
    /* 0x07 */ {"iconst_4", OperandFormat::NONE, 0},
    /* 0x08 */ {"iconst_5", OperandFormat::NONE, 0},
    /* 0x09 */ {"lconst_0", OperandFormat::NONE, 0},
    /* 0x0A */ {"lconst_1", OperandFormat::NONE, 0},
    /* 0x0B */ {"fconst_0", OperandFormat::NONE, 0},
    /* 0x0C */ {"fconst_1", OperandFormat::NONE, 0},
    /* 0x0D */ {"fconst_2", OperandFormat::NONE, 0},
    /* 0x0E */ {"dconst_0", OperandFormat::NONE, 0},
    /* 0x0F */ {"dconst_1", OperandFormat::NONE, 0},
    /* 0x10 */ {"bipush", OperandFormat::S1, 1},
    /* 0x11 */ {"sipush", OperandFormat::S2, 2},
    /* 0x12 */ {"ldc", OperandFormat::U1_CP, 1},
    /* 0x13 */ {"ldc_w", OperandFormat::U2_CP, 2},
    /* 0x14 */ {"ldc2_w", OperandFormat::U2_CP, 2},
    /* 0x15 */ {"iload", OperandFormat::U1_LOCAL, 1},
    /* 0x16 */ {"lload", OperandFormat::U1_LOCAL, 1},
    /* 0x17 */ {"fload", OperandFormat::U1_LOCAL, 1},
    /* 0x18 */ {"dload", OperandFormat::U1_LOCAL, 1},
    /* 0x19 */ {"aload", OperandFormat::U1_LOCAL, 1},
    /* 0x1A */ {"iload_0", OperandFormat::NONE, 0},
    /* 0x1B */ {"iload_1", OperandFormat::NONE, 0},
    /* 0x1C */ {"iload_2", OperandFormat::NONE, 0},
    /* 0x1D */ {"iload_3", OperandFormat::NONE, 0},
    /* 0x1E */ {"lload_0", OperandFormat::NONE, 0},
    /* 0x1F */ {"lload_1", OperandFormat::NONE, 0},
    /* 0x20 */ {"lload_2", OperandFormat::NONE, 0},
    /* 0x21 */ {"lload_3", OperandFormat::NONE, 0},
    /* 0x22 */ {"fload_0", OperandFormat::NONE, 0},
    /* 0x23 */ {"fload_1", OperandFormat::NONE, 0},
    /* 0x24 */ {"fload_2", OperandFormat::NONE, 0},
    /* 0x25 */ {"fload_3", OperandFormat::NONE, 0},
    /* 0x26 */ {"dload_0", OperandFormat::NONE, 0},
    /* 0x27 */ {"dload_1", OperandFormat::NONE, 0},
    /* 0x28 */ {"dload_2", OperandFormat::NONE, 0},
    /* 0x29 */ {"dload_3", OperandFormat::NONE, 0},
    /* 0x2A */ {"aload_0", OperandFormat::NONE, 0},
    /* 0x2B */ {"aload_1", OperandFormat::NONE, 0},
    /* 0x2C */ {"aload_2", OperandFormat::NONE, 0},
    /* 0x2D */ {"aload_3", OperandFormat::NONE, 0},
    /* 0x2E */ {"iaload", OperandFormat::NONE, 0},
    /* 0x2F */ {"laload", OperandFormat::NONE, 0},
    /* 0x30 */ {"faload", OperandFormat::NONE, 0},
    /* 0x31 */ {"daload", OperandFormat::NONE, 0},
    /* 0x32 */ {"aaload", OperandFormat::NONE, 0},
    /* 0x33 */ {"baload", OperandFormat::NONE, 0},
    /* 0x34 */ {"caload", OperandFormat::NONE, 0},
    /* 0x35 */ {"saload", OperandFormat::NONE, 0},
    /* 0x36 */ {"istore", OperandFormat::U1_LOCAL, 1},
    /* 0x37 */ {"lstore", OperandFormat::U1_LOCAL, 1},
    /* 0x38 */ {"fstore", OperandFormat::U1_LOCAL, 1},
    /* 0x39 */ {"dstore", OperandFormat::U1_LOCAL, 1},
    /* 0x3A */ {"astore", OperandFormat::U1_LOCAL, 1},
    /* 0x3B */ {"istore_0", OperandFormat::NONE, 0},
    /* 0x3C */ {"istore_1", OperandFormat::NONE, 0},
    /* 0x3D */ {"istore_2", OperandFormat::NONE, 0},
    /* 0x3E */ {"istore_3", OperandFormat::NONE, 0},
    /* 0x3F */ {"lstore_0", OperandFormat::NONE, 0},
    /* 0x40 */ {"lstore_1", OperandFormat::NONE, 0},
    /* 0x41 */ {"lstore_2", OperandFormat::NONE, 0},
    /* 0x42 */ {"lstore_3", OperandFormat::NONE, 0},
    /* 0x43 */ {"fstore_0", OperandFormat::NONE, 0},
    /* 0x44 */ {"fstore_1", OperandFormat::NONE, 0},
    /* 0x45 */ {"fstore_2", OperandFormat::NONE, 0},
    /* 0x46 */ {"fstore_3", OperandFormat::NONE, 0},
    /* 0x47 */ {"dstore_0", OperandFormat::NONE, 0},
    /* 0x48 */ {"dstore_1", OperandFormat::NONE, 0},
    /* 0x49 */ {"dstore_2", OperandFormat::NONE, 0},
    /* 0x4A */ {"dstore_3", OperandFormat::NONE, 0},
    /* 0x4B */ {"astore_0", OperandFormat::NONE, 0},
    /* 0x4C */ {"astore_1", OperandFormat::NONE, 0},
    /* 0x4D */ {"astore_2", OperandFormat::NONE, 0},
    /* 0x4E */ {"astore_3", OperandFormat::NONE, 0},
    /* 0x4F */ {"iastore", OperandFormat::NONE, 0},
    /* 0x50 */ {"lastore", OperandFormat::NONE, 0},
    /* 0x51 */ {"fastore", OperandFormat::NONE, 0},
    /* 0x52 */ {"dastore", OperandFormat::NONE, 0},
    /* 0x53 */ {"aastore", OperandFormat::NONE, 0},
    /* 0x54 */ {"bastore", OperandFormat::NONE, 0},
    /* 0x55 */ {"castore", OperandFormat::NONE, 0},
    /* 0x56 */ {"sastore", OperandFormat::NONE, 0},
    /* 0x57 */ {"pop", OperandFormat::NONE, 0},
    /* 0x58 */ {"pop2", OperandFormat::NONE, 0},
    /* 0x59 */ {"dup", OperandFormat::NONE, 0},
    /* 0x5A */ {"dup_x1", OperandFormat::NONE, 0},
    /* 0x5B */ {"dup_x2", OperandFormat::NONE, 0},
    /* 0x5C */ {"dup2", OperandFormat::NONE, 0},
    /* 0x5D */ {"dup2_x1", OperandFormat::NONE, 0},
    /* 0x5E */ {"dup2_x2", OperandFormat::NONE, 0},
    /* 0x5F */ {"swap", OperandFormat::NONE, 0},
    /* 0x60 */ {"iadd", OperandFormat::NONE, 0},
    /* 0x61 */ {"ladd", OperandFormat::NONE, 0},
    /* 0x62 */ {"fadd", OperandFormat::NONE, 0},
    /* 0x63 */ {"dadd", OperandFormat::NONE, 0},
    /* 0x64 */ {"isub", OperandFormat::NONE, 0},
    /* 0x65 */ {"lsub", OperandFormat::NONE, 0},
    /* 0x66 */ {"fsub", OperandFormat::NONE, 0},
    /* 0x67 */ {"dsub", OperandFormat::NONE, 0},
    /* 0x68 */ {"imul", OperandFormat::NONE, 0},
    /* 0x69 */ {"lmul", OperandFormat::NONE, 0},
    /* 0x6A */ {"fmul", OperandFormat::NONE, 0},
    /* 0x6B */ {"dmul", OperandFormat::NONE, 0},
    /* 0x6C */ {"idiv", OperandFormat::NONE, 0},
    /* 0x6D */ {"ldiv", OperandFormat::NONE, 0},
    /* 0x6E */ {"fdiv", OperandFormat::NONE, 0},
    /* 0x6F */ {"ddiv", OperandFormat::NONE, 0},
    /* 0x70 */ {"irem", OperandFormat::NONE, 0},
    /* 0x71 */ {"lrem", OperandFormat::NONE, 0},
    /* 0x72 */ {"frem", OperandFormat::NONE, 0},
    /* 0x73 */ {"drem", OperandFormat::NONE, 0},
    /* 0x74 */ {"ineg", OperandFormat::NONE, 0},
    /* 0x75 */ {"lneg", OperandFormat::NONE, 0},
    /* 0x76 */ {"fneg", OperandFormat::NONE, 0},
    /* 0x77 */ {"dneg", OperandFormat::NONE, 0},
    /* 0x78 */ {"ishl", OperandFormat::NONE, 0},
    /* 0x79 */ {"lshl", OperandFormat::NONE, 0},
    /* 0x7A */ {"ishr", OperandFormat::NONE, 0},
    /* 0x7B */ {"lshr", OperandFormat::NONE, 0},
    /* 0x7C */ {"iushr", OperandFormat::NONE, 0},
    /* 0x7D */ {"lushr", OperandFormat::NONE, 0},
    /* 0x7E */ {"iand", OperandFormat::NONE, 0},
    /* 0x7F */ {"land", OperandFormat::NONE, 0},
    /* 0x80 */ {"ior", OperandFormat::NONE, 0},
    /* 0x81 */ {"lor", OperandFormat::NONE, 0},
    /* 0x82 */ {"ixor", OperandFormat::NONE, 0},
    /* 0x83 */ {"lxor", OperandFormat::NONE, 0},
    /* 0x84 */ {"iinc", OperandFormat::IINC, 2},
    /* 0x85 */ {"i2l", OperandFormat::NONE, 0},
    /* 0x86 */ {"i2f", OperandFormat::NONE, 0},
    /* 0x87 */ {"i2d", OperandFormat::NONE, 0},
    /* 0x88 */ {"l2i", OperandFormat::NONE, 0},
    /* 0x89 */ {"l2f", OperandFormat::NONE, 0},
    /* 0x8A */ {"l2d", OperandFormat::NONE, 0},
    /* 0x8B */ {"f2i", OperandFormat::NONE, 0},
    /* 0x8C */ {"f2l", OperandFormat::NONE, 0},
    /* 0x8D */ {"f2d", OperandFormat::NONE, 0},
    /* 0x8E */ {"d2i", OperandFormat::NONE, 0},
    /* 0x8F */ {"d2l", OperandFormat::NONE, 0},
    /* 0x90 */ {"d2f", OperandFormat::NONE, 0},
    /* 0x91 */ {"i2b", OperandFormat::NONE, 0},
    /* 0x92 */ {"i2c", OperandFormat::NONE, 0},
    /* 0x93 */ {"i2s", OperandFormat::NONE, 0},
    /* 0x94 */ {"lcmp", OperandFormat::NONE, 0},
    /* 0x95 */ {"fcmpl", OperandFormat::NONE, 0},
    /* 0x96 */ {"fcmpg", OperandFormat::NONE, 0},
    /* 0x97 */ {"dcmpl", OperandFormat::NONE, 0},
    /* 0x98 */ {"dcmpg", OperandFormat::NONE, 0},
    /* 0x99 */ {"ifeq", OperandFormat::BRANCH2, 2},
    /* 0x9A */ {"ifne", OperandFormat::BRANCH2, 2},
    /* 0x9B */ {"iflt", OperandFormat::BRANCH2, 2},
    /* 0x9C */ {"ifge", OperandFormat::BRANCH2, 2},
    /* 0x9D */ {"ifgt", OperandFormat::BRANCH2, 2},
    /* 0x9E */ {"ifle", OperandFormat::BRANCH2, 2},
    /* 0x9F */ {"if_icmpeq", OperandFormat::BRANCH2, 2},
    /* 0xA0 */ {"if_icmpne", OperandFormat::BRANCH2, 2},
    /* 0xA1 */ {"if_icmplt", OperandFormat::BRANCH2, 2},
    /* 0xA2 */ {"if_icmpge", OperandFormat::BRANCH2, 2},
    /* 0xA3 */ {"if_icmpgt", OperandFormat::BRANCH2, 2},
    /* 0xA4 */ {"if_icmple", OperandFormat::BRANCH2, 2},
    /* 0xA5 */ {"if_acmpeq", OperandFormat::BRANCH2, 2},
    /* 0xA6 */ {"if_acmpne", OperandFormat::BRANCH2, 2},
    /* 0xA7 */ {"goto", OperandFormat::BRANCH2, 2},
    /* 0xA8 */ {"jsr", OperandFormat::BRANCH2, 2},
    /* 0xA9 */ {"ret", OperandFormat::U1_LOCAL, 1},
    /* 0xAA */ {"tableswitch", OperandFormat::TABLESWITCH, -1},
    /* 0xAB */ {"lookupswitch", OperandFormat::LOOKUPSWITCH, -1},
    /* 0xAC */ {"ireturn", OperandFormat::NONE, 0},
    /* 0xAD */ {"lreturn", OperandFormat::NONE, 0},
    /* 0xAE */ {"freturn", OperandFormat::NONE, 0},
    /* 0xAF */ {"dreturn", OperandFormat::NONE, 0},
    /* 0xB0 */ {"areturn", OperandFormat::NONE, 0},
    /* 0xB1 */ {"return", OperandFormat::NONE, 0},
    /* 0xB2 */ {"getstatic", OperandFormat::U2_CP, 2},
    /* 0xB3 */ {"putstatic", OperandFormat::U2_CP, 2},
    /* 0xB4 */ {"getfield", OperandFormat::U2_CP, 2},
    /* 0xB5 */ {"putfield", OperandFormat::U2_CP, 2},
    /* 0xB6 */ {"invokevirtual", OperandFormat::U2_CP, 2},
    /* 0xB7 */ {"invokespecial", OperandFormat::U2_CP, 2},
    /* 0xB8 */ {"invokestatic", OperandFormat::U2_CP, 2},
    /* 0xB9 */ {"invokeinterface", OperandFormat::INVOKEINTERFACE, 4},
    /* 0xBA */ {"invokedynamic", OperandFormat::INVOKEDYNAMIC, 4},
    /* 0xBB */ {"new", OperandFormat::U2_CP, 2},
    /* 0xBC */ {"newarray", OperandFormat::NEWARRAY, 1},
    /* 0xBD */ {"anewarray", OperandFormat::U2_CP, 2},
    /* 0xBE */ {"arraylength", OperandFormat::NONE, 0},
    /* 0xBF */ {"athrow", OperandFormat::NONE, 0},
    /* 0xC0 */ {"checkcast", OperandFormat::U2_CP, 2},
    /* 0xC1 */ {"instanceof", OperandFormat::U2_CP, 2},
    /* 0xC2 */ {"monitorenter", OperandFormat::NONE, 0},
    /* 0xC3 */ {"monitorexit", OperandFormat::NONE, 0},
    /* 0xC4 */ {"wide", OperandFormat::WIDE, -1},
    /* 0xC5 */ {"multianewarray", OperandFormat::MULTIANEWARRAY, 3},
    /* 0xC6 */ {"ifnull", OperandFormat::BRANCH2, 2},
    /* 0xC7 */ {"ifnonnull", OperandFormat::BRANCH2, 2},
    /* 0xC8 */ {"goto_w", OperandFormat::BRANCH4, 4},
    /* 0xC9 */ {"jsr_w", OperandFormat::BRANCH4, 4},
    /* 0xCA */ {"breakpoint", OperandFormat::RESERVED, 0},
    /* 0xCB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xCF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xD9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xDF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xE9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xED */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEE */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xEF */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF0 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF1 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF2 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF3 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF4 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF5 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF6 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF7 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF8 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xF9 */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFA */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFB */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFC */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFD */ {"<invalido>", OperandFormat::INVALID, 0},
    /* 0xFE */ {"impdep1", OperandFormat::RESERVED, 0},
    /* 0xFF */ {"impdep2", OperandFormat::RESERVED, 0},
};

const OpcodeInfo& infoOpcode(u1 opcode) {
    return TABELA_OPCODES[opcode];
}

u4 tagsCpEsperadas(u1 opcode) {
    switch (opcode) {
    case 0x12: // ldc
    case 0x13: // ldc_w
        return bitTag(CONSTANT_Integer) | bitTag(CONSTANT_Float) | bitTag(CONSTANT_String) |
               bitTag(CONSTANT_Class) | bitTag(CONSTANT_MethodType) |
               bitTag(CONSTANT_MethodHandle);
    case 0x14: // ldc2_w
        return bitTag(CONSTANT_Long) | bitTag(CONSTANT_Double);
    case 0xB2: // getstatic
    case 0xB3: // putstatic
    case 0xB4: // getfield
    case 0xB5: // putfield
        return bitTag(CONSTANT_Fieldref);
    case 0xB6: // invokevirtual
        return bitTag(CONSTANT_Methodref);
    case 0xB7: // invokespecial
    case 0xB8: // invokestatic
        return bitTag(CONSTANT_Methodref) | bitTag(CONSTANT_InterfaceMethodref);
    case 0xB9: // invokeinterface
        return bitTag(CONSTANT_InterfaceMethodref);
    case 0xBA: // invokedynamic
        return bitTag(CONSTANT_InvokeDynamic);
    case 0xBB: // new
    case 0xBD: // anewarray
    case 0xC0: // checkcast
    case 0xC1: // instanceof
    case 0xC5: // multianewarray
        return bitTag(CONSTANT_Class);
    default:
        return 0;
    }
}

const char* nomeTipoArray(u1 atype) {
    switch (atype) {
    case 4: return "boolean";
    case 5: return "char";
    case 6: return "float";
    case 7: return "double";
    case 8: return "byte";
    case 9: return "short";
    case 10: return "int";
    case 11: return "long";
    default: return nullptr;
    }
}

bool permitidoComWide(u1 opcode) {
    switch (opcode) {
    case 0x15: // iload
    case 0x16: // lload
    case 0x17: // fload
    case 0x18: // dload
    case 0x19: // aload
    case 0x36: // istore
    case 0x37: // lstore
    case 0x38: // fstore
    case 0x39: // dstore
    case 0x3A: // astore
    case 0xA9: // ret
    case 0x84: // iinc
        return true;
    default:
        return false;
    }
}

} // namespace jvm

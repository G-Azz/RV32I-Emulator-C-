#include "CPU.hpp"
#include <iostream>   // optional for debug prints

CPU::CPU(std::size_t mem_size)
: x(), pc(0), mem(mem_size, 0)
{
    for (int i = 0; i < 32; ++i) x[i] = 0;
}

// ----- memory -----
uint8_t  CPU::load8 (uint32_t addr) const {
    if (addr >= mem.size()) throw std::out_of_range("load8 OOB");
    return mem[addr];
}
uint16_t CPU::load16(uint32_t addr) const {
    if (addr + 1 >= mem.size()) throw std::out_of_range("load16 OOB");
    return uint16_t(mem[addr]) | (uint16_t(mem[addr+1]) << 8);
}
uint32_t CPU::load32(uint32_t addr) const {
    if (addr + 3 >= mem.size()) throw std::out_of_range("load32 OOB");
    return  uint32_t(mem[addr+0])
          | (uint32_t(mem[addr+1]) << 8)
          | (uint32_t(mem[addr+2]) << 16)
          | (uint32_t(mem[addr+3]) << 24);
}
void CPU::store8 (uint32_t addr, uint8_t v) {
    if (addr >= mem.size()) throw std::out_of_range("store8 OOB");
    mem[addr] = v;
}
void CPU::store16(uint32_t addr, uint16_t v) {
    if (addr + 1 >= mem.size()) throw std::out_of_range("store16 OOB");
    mem[addr+0] = static_cast<uint8_t>(v);
    mem[addr+1] = static_cast<uint8_t>(v >> 8);
}
void CPU::store32(uint32_t addr, uint32_t v) {
    if (addr + 3 >= mem.size()) throw std::out_of_range("store32 OOB");
    mem[addr+0] = static_cast<uint8_t>(v);
    mem[addr+1] = static_cast<uint8_t>(v >> 8);
    mem[addr+2] = static_cast<uint8_t>(v >> 16);
    mem[addr+3] = static_cast<uint8_t>(v >> 24);
}

// ----- execute one instruction -----
void CPU::step() {
    uint32_t insn = load32(pc);
    uint32_t next_pc = pc + 4;

    switch (opcode(insn)) {
        // LOAD (0x03)
        case 0x03: {
            uint32_t d = rd(insn), s1 = rs1(insn), f3 = funct3(insn);
            uint32_t addr = x[s1] + imm_I(insn);
            uint32_t val = 0;
            switch (f3) {
                case 0x0: val = uint32_t(int32_t(int8_t(load8(addr)))); break; // LB
                case 0x1:
                    if (addr & 1) throw std::runtime_error("LH misaligned");
                    val = uint32_t(int32_t(int16_t(load16(addr)))); break;      // LH
                case 0x2:
                    if (addr & 3) throw std::runtime_error("LW misaligned");
                    val = load32(addr); break;                                  // LW
                case 0x4: val = uint32_t(load8(addr)); break;                   // LBU
                case 0x5:
                    if (addr & 1) throw std::runtime_error("LHU misaligned");
                    val = uint32_t(load16(addr)); break;                        // LHU
                default: throw std::runtime_error("LOAD funct3 unimpl");
            }
            if (d) x[d] = val;
        } break;

        // STORE (0x23)
        case 0x23: {
            uint32_t s1 = rs1(insn), s2 = rs2(insn), f3 = funct3(insn);
            uint32_t addr = x[s1] + imm_S(insn);
            switch (f3) {
                case 0x0: store8 (addr, uint8_t(x[s2])); break;                 // SB
                case 0x1:
                    if (addr & 1) throw std::runtime_error("SH misaligned");
                    store16(addr, uint16_t(x[s2])); break;                      // SH
                case 0x2:
                    if (addr & 3) throw std::runtime_error("SW misaligned");
                    store32(addr, x[s2]); break;                                // SW
                default: throw std::runtime_error("STORE funct3 unimpl");
            }
        } break;

        // OP-IMM (0x13)
        case 0x13: {
            uint32_t d = rd(insn), s1 = rs1(insn), f3 = funct3(insn);
            uint32_t I = imm_I(insn);
            uint32_t res = 0;
            switch (f3) {
                case 0x0: res = x[s1] + I; break;                               // ADDI
                case 0x2: res = (int32_t(x[s1]) <  int32_t(I)); break;          // SLTI
                case 0x3: res = (x[s1] < I); break;                              // SLTIU
                case 0x4: res = x[s1] ^ I; break;                                // XORI
                case 0x6: res = x[s1] | I; break;                                // ORI
                case 0x7: res = x[s1] & I; break;                                // ANDI
                case 0x1: {                                                      // SLLI
                    uint32_t shamt = (I & 0x1F);
                    res = x[s1] << shamt;
                } break;
                case 0x5: {                                                      // SRLI/SRAI
                    uint32_t shamt = (I & 0x1F);
                    if ((insn >> 30) & 1) res = uint32_t(int32_t(x[s1]) >> shamt); // SRAI
                    else                  res = x[s1] >> shamt;                    // SRLI
                } break;
                default: throw std::runtime_error("OP-IMM funct3 unimpl");
            }
            if (d) x[d] = res;
        } break;

        // OP (0x33)
        case 0x33: {
            uint32_t d = rd(insn), s1 = rs1(insn), s2 = rs2(insn);
            uint32_t f3 = funct3(insn), f7 = funct7(insn);
            uint32_t res = 0;
            switch (f3) {
                case 0x0: res = (f7==0x20) ? (x[s1]-x[s2]) : (x[s1]+x[s2]); break; // SUB/ADD
                case 0x1: res = x[s1] << (x[s2] & 31); break;                       // SLL
                case 0x2: res = (int32_t(x[s1]) <  int32_t(x[s2])); break;          // SLT
                case 0x3: res = (x[s1] < x[s2]); break;                              // SLTU
                case 0x4: res = x[s1] ^ x[s2]; break;                                // XOR
                case 0x5: res = (f7==0x20) ? uint32_t(int32_t(x[s1]) >> (x[s2]&31)) // SRA
                                             : (x[s1] >> (x[s2]&31)); break;        // SRL
                case 0x6: res = x[s1] | x[s2]; break;                                // OR
                case 0x7: res = x[s1] & x[s2]; break;                                // AND
                default: throw std::runtime_error("OP funct3 unimpl");
            }
            if (d) x[d] = res;
        } break;

        // LUI (0x37)
        case 0x37: {
            uint32_t d = rd(insn);
            if (d) x[d] = imm_U(insn);
        } break;

        // AUIPC (0x17)
        case 0x17: {
            uint32_t d = rd(insn);
            if (d) x[d] = pc + imm_U(insn);
        } break;

        // BRANCH (0x63)
        case 0x63: {
            uint32_t s1 = rs1(insn), s2 = rs2(insn), f3 = funct3(insn);
            uint32_t off = imm_B(insn);
            bool take = false;
            switch (f3) {
                case 0x0: take = (x[s1] == x[s2]); break;                         // BEQ
                case 0x1: take = (x[s1] != x[s2]); break;                         // BNE
                case 0x4: take = (int32_t(x[s1]) <  int32_t(x[s2])); break;       // BLT
                case 0x5: take = (int32_t(x[s1]) >= int32_t(x[s2])); break;       // BGE
                case 0x6: take = (x[s1] <  x[s2]); break;                         // BLTU
                case 0x7: take = (x[s1] >= x[s2]); break;                         // BGEU
                default: throw std::runtime_error("BRANCH funct3 unimpl");
            }
            if (take) next_pc = pc + off;
        } break;

        // JAL (0x6F)
        case 0x6F: {
            uint32_t d = rd(insn);
            uint32_t off = imm_J(insn);
            if (d) x[d] = pc + 4;
            next_pc = pc + off;
        } break;

        // JALR (0x67)
        case 0x67: {
            uint32_t d = rd(insn), s1 = rs1(insn);
            uint32_t t = (x[s1] + imm_I(insn)) & ~1u;
            if (d) x[d] = pc + 4;
            next_pc = t;
        } break;

        // MISC-MEM (0x0F): FENCE/FENCE.I → no visible effect here
        case 0x0F: break;

        // SYSTEM (0x73): ECALL/EBREAK (CSR not implemented)
        case 0x73: {
            uint32_t f3 = funct3(insn);
            if (f3 == 0x0) {
                if ((insn >> 20) == 0)       throw std::runtime_error("ECALL");
                else if ((insn >> 20) == 1)  throw std::runtime_error("EBREAK");
            }
            throw std::runtime_error("SYSTEM unimplemented");
        } break;

        default:
            throw std::runtime_error("Unknown opcode");
    }

    pc = next_pc;
    x[0] = 0; // enforce x0 = 0
}

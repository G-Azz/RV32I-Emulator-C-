#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>

// Minimal RV32I CPU (struct, not class)
struct CPU {
    // ---- machine state ----
    uint32_t x[32];
    uint32_t pc;
    std::vector<uint8_t> mem;

    // ctor
    explicit CPU(std::size_t mem_size = (1u << 20));

    // ---- memory helpers (little-endian) ----
    uint8_t  load8 (uint32_t addr) const;
    uint16_t load16(uint32_t addr) const;
    uint32_t load32(uint32_t addr) const;

    void store8 (uint32_t addr, uint8_t  v);
    void store16(uint32_t addr, uint16_t v);
    void store32(uint32_t addr, uint32_t v);

    // ---- one step of fetch/decode/execute ----
    void step();

private:
    // decode field extractors
    static inline uint32_t opcode(uint32_t insn){ return insn & 0x7F; }
    static inline uint32_t rd    (uint32_t insn){ return (insn >> 7) & 0x1F; }
    static inline uint32_t funct3(uint32_t insn){ return (insn >> 12) & 0x7; }
    static inline uint32_t rs1   (uint32_t insn){ return (insn >> 15) & 0x1F; }
    static inline uint32_t rs2   (uint32_t insn){ return (insn >> 20) & 0x1F; }
    static inline uint32_t funct7(uint32_t insn){ return (insn >> 25) & 0x7F; }

    // immediates (with sign-extension)
    static inline uint32_t sext(uint32_t val, int bits) {
        uint32_t m = 1u << (bits - 1);
        return (val ^ m) - m;
    }
    static inline uint32_t imm_I(uint32_t insn){ return sext(insn >> 20, 12); }
    static inline uint32_t imm_S(uint32_t insn){
        uint32_t lo = (insn >> 7) & 0x1F;
        uint32_t hi = (insn >> 25) & 0x7F;
        return sext((hi << 5) | lo, 12);
    }
    static inline uint32_t imm_B(uint32_t insn){
        uint32_t b12 = (insn >> 31) & 1;
        uint32_t b11 = (insn >> 7) & 1;
        uint32_t b10_5 = (insn >> 25) & 0x3F;
        uint32_t b4_1  = (insn >> 8) & 0xF;
        uint32_t raw = (b12 << 12) | (b11 << 11) | (b10_5 << 5) | (b4_1 << 1);
        return sext(raw, 13);
    }
    static inline uint32_t imm_U(uint32_t insn){ return insn & 0xFFFFF000u; }
    static inline uint32_t imm_J(uint32_t insn){
        uint32_t b20    = (insn >> 31) & 1;
        uint32_t b10_1  = (insn >> 21) & 0x3FF;
        uint32_t b11    = (insn >> 20) & 1;
        uint32_t b19_12 = (insn >> 12) & 0xFF;
        uint32_t raw = (b20 << 20) | (b19_12 << 12) | (b11 << 11) | (b10_1 << 1);
        return sext(raw, 21);
    }

    // ALU helpers
    static inline uint32_t alu_add (uint32_t a, uint32_t b){ return a + b; }
    static inline uint32_t alu_sub (uint32_t a, uint32_t b){ return a - b; }
    static inline uint32_t alu_sll (uint32_t a, uint32_t b){ return a << (b & 31); }
    static inline uint32_t alu_srl (uint32_t a, uint32_t b){ return a >> (b & 31); }
    static inline uint32_t alu_sra (uint32_t a, uint32_t b){ return uint32_t(int32_t(a) >> (b & 31)); }
    static inline uint32_t alu_slt (uint32_t a, uint32_t b){ return int32_t(a) <  int32_t(b); }
    static inline uint32_t alu_sltu(uint32_t a, uint32_t b){ return a < b; }
    static inline uint32_t alu_and (uint32_t a, uint32_t b){ return a & b; }
    static inline uint32_t alu_or  (uint32_t a, uint32_t b){ return a | b; }
    static inline uint32_t alu_xor (uint32_t a, uint32_t b){ return a ^ b; }
};

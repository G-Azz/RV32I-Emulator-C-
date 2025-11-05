#include "CPU.hpp"
#include <iostream>
#include <iomanip>

// tiny encoder helpers (just enough to demo)
static uint32_t enc_LUI (uint32_t rd, uint32_t imm20){ return (imm20<<12) | (rd<<7) | 0x37; }
static uint32_t enc_OPIMM(uint32_t f3, uint32_t rd, uint32_t rs1, int32_t imm12){
    return ((uint32_t(imm12)&0xFFF)<<20) | (rs1<<15) | (f3<<12) | (rd<<7) | 0x13;
}
static uint32_t enc_STORE(uint32_t f3, uint32_t rs1, uint32_t rs2, int32_t imm12){
    uint32_t imm = uint32_t(imm12) & 0xFFF;
    uint32_t lo = imm & 0x1F, hi = (imm >> 5) & 0x7F;
    return (hi<<25) | (rs2<<20) | (rs1<<15) | (f3<<12) | (lo<<7) | 0x23;
}
static uint32_t enc_LOAD(uint32_t f3, uint32_t rd, uint32_t rs1, int32_t imm12){
    return ((uint32_t(imm12)&0xFFF)<<20) | (rs1<<15) | (f3<<12) | (rd<<7) | 0x03;
}

int main() {
    CPU cpu(1u << 16); // 64 KiB RAM

    // Program @ 0:
    // LUI x1, 0x00001; ADDI x1,x1,5; SW x1,0(x0); LW x2,0(x0)
    uint32_t pc = 0;
    cpu.store32(pc,   enc_LUI(1, 0x00001));              pc += 4;
    cpu.store32(pc,   enc_OPIMM(0x0, 1, 1, 5));          pc += 4; // ADDI
    cpu.store32(pc,   enc_STORE(0x2, 0, 1, 0));          pc += 4; // SW
    cpu.store32(pc,   enc_LOAD (0x2, 2, 0, 0));          pc += 4; // LW

    for (int i=0;i<4;++i) cpu.step();

    std::cout << std::hex << std::showbase;
    std::cout << "pc=" << cpu.pc << " x1=" << cpu.x[1] << " x2=" << cpu.x[2] << "\n";
    return 0;
}

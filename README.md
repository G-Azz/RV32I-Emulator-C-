# RV32I Emulator (C++)

A small, educational **RISC-V RV32I** emulator written in modern C++.  
Focuses on clarity and correctness: fixed-width types, explicit endianness, and small helpers for each ISA feature.

---

## ✨ Features

- **Architecture state**
  - 32 general-purpose registers `x0..x31` (32-bit).
  - `pc` (program counter), 32-bit.
  - Byte-addressed **RAM** implemented as `std::vector<uint8_t>`.

- **Memory model**
  - **Little-endian** loads/stores (`load8/16/32`, `store8/16/32`).
  - Bounds checks: OOB accesses throw `std::out_of_range`.
  - Alignment checks:
    - `LH/LHU/SH` require 2-byte alignment; `LW/SW` require 4-byte alignment.
    - Misaligned access throws a `std::runtime_error("<op> misaligned")`.

- **Instruction set coverage (RV32I base)**
  - **U-type**: `LUI`, `AUIPC`
  - **Jumps**: `JAL`, `JALR`
  - **Branches**: `BEQ`, `BNE`, `BLT`, `BGE`, `BLTU`, `BGEU`
  - **Loads**: `LB`, `LH`, `LW`, `LBU`, `LHU`  
    (sign/zero extension implemented per spec)
  - **Stores**: `SB`, `SH`, `SW`
  - **OP-IMM**: `ADDI`, `SLTI`, `SLTIU`, `XORI`, `ORI`, `ANDI`, `SLLI`, `SRLI`, `SRAI`
  - **OP (register-register)**: `ADD`, `SUB`, `SLT`, `SLTU`, `XOR`, `OR`, `AND`, `SLL`, `SRL`, `SRA`
  - **MISC-MEM**: `FENCE`, `FENCE.I` (no-ops)
  - **SYSTEM**: `ECALL`, `EBREAK` (throw a trap for now)

- **Decoder**
  - Field extractors: `opcode`, `rd`, `rs1`, `rs2`, `funct3`, `funct7`.
  - Immediate builders with sign-extension: `imm_I/S/B/U/J`.
  - ALU helpers for arithmetic/logic/shift with correct signed/unsigned behavior.

- **Design choices**
  - Registers and memory use **unsigned** (`uint32_t/uint8_t`) to avoid UB.
  - Signed semantics applied at **use-sites** (e.g., `int32_t(x[rs])` for `SLT/SRA/LB/LH`).
  - `x0` is enforced to **0** after every instruction (`x[0] = 0`).

---

## 🗂 Project structure

```
.
├─ CPU.hpp        # struct CPU (public API + inline helpers)
├─ CPU.cpp        # implementation (memory ops + step())
├─ main.cpp       # demo / smoke test program
└─ README.md
```

---

## 🔧 Build

### Code::Blocks (MinGW/MinGW-w64)
1. Project → **Build options…** → **Compiler settings → Other options**:
   ```
   -std=gnu++11 -O2 -Wall -Wextra
   ```
   (Use `-std=c++17` if your toolchain supports it cleanly.)
2. Add `CPU.hpp`, `CPU.cpp`, and `main.cpp` to the project.
3. Build & run.

### Command line
```bash
g++ -std=gnu++11 -O2 -Wall -Wextra CPU.cpp main.cpp -o rvemu
./rvemu
```

---

## 🧠 CPU API (public)

```cpp
struct CPU {
  uint32_t x[32];              // GPRs x0..x31 (x0 is always 0)
  uint32_t pc;                 // Program counter
  std::vector<uint8_t> mem;    // RAM (byte-addressed)

  explicit CPU(std::size_t mem_size = (1u << 20)); // default 1 MiB

  // Memory (Little-Endian)
  uint8_t  load8 (uint32_t addr) const;
  uint16_t load16(uint32_t addr) const;
  uint32_t load32(uint32_t addr) const;

  void store8 (uint32_t addr, uint8_t  v);
  void store16(uint32_t addr, uint16_t v);
  void store32(uint32_t addr, uint32_t v);

  // Execute one instruction at PC (fetch → decode → execute → advance PC)
  void step();
};
```

**Notes**
- All loads/stores are **checked** for out-of-range; throws `std::out_of_range`.
- Alignment traps: `LH/LHU/SH` (addr & 1), `LW/SW` (addr & 3).
- `step()` throws `std::runtime_error` for:
  - unimplemented/unknown opcodes,
  - misaligned accesses,
  - `ECALL` / `EBREAK` (until trap/CSR is implemented).

---

## 🧩 Decoder details

- **Field extractors**  
  ```
  opcode: insn[6:0]
  rd    : insn[11:7]
  funct3: insn[14:12]
  rs1   : insn[19:15]
  rs2   : insn[24:20]
  funct7: insn[31:25]
  ```
- **Immediate formats**
  - **I-type**: `imm[11:0] = insn[31:20]` → sign-extend to 32
  - **S-type**: `imm = {insn[31:25], insn[11:7]}` → sign-extend
  - **B-type**: `imm = {insn[31], insn[7], insn[30:25], insn[11:8], 0}` → sign-extend, LSB=0
  - **U-type**: `imm = insn[31:12] << 12` (low 12 bits are zero)
  - **J-type**: `imm = {insn[31], insn[19:12], insn[20], insn[30:21], 0}` → sign-extend, LSB=0

---

## 🧮 ALU & semantics cheatsheet

- **Arithmetic**: `ADD/SUB`, `ADDI`
- **Shifts**:
  - `SLL/SLLI` = logical left
  - `SRL/SRLI` = logical right
  - `SRA/SRAI` = arithmetic right (sign-extend)
- **Logic**: `AND/OR/XOR` (+ immediates)
- **Compare**:
  - `SLT/SLTI` = signed comparison (write 0/1)
  - `SLTU/SLTIU` = unsigned comparison (write 0/1)
- **Load sign rules**:
  - `LB/LH` sign-extend; `LBU/LHU` zero-extend; `LW` direct 32-bit.

---

## ▶️ Running the demo

The demo program (in `main.cpp`) assembles a tiny sequence into RAM:

1. `LUI x1, 0x00001` → `x1 = 0x00001000`  
2. `ADDI x1, x1, 5` → `x1 = 0x00001005`  
3. `SW x1, 0(x0)` → `mem[0..3] = x1`  
4. `LW x2, 0(x0)` → `x2 = 0x00001005`  
5. `BEQ x1, x2, +8` → skip a dummy `ADDI`  
6. `JAL x0, +8` → jump over another `ADDI`  
7. `ADDI x3, x0, 2` → `x3 = 2`  
8. `JALR x0, x1, 0` → jump to address in `x1` (bit0 cleared)

Run it and you should see registers and memory printed (hex).

---

## 🧪 Testing tips

- **Smoke tests**
  - Write/read round trip:
    - `store32(addr, 0x12345678)` then `load32(addr)` → `0x12345678`.
  - Sign/zero loads:
    - put `0x80` at `addr`, check `LB` → `0xFFFFFF80`, `LBU` → `0x00000080`.
- **Alignment traps**
  - `LW` at `addr=2` should throw `"LW misaligned"`.
- **Branching**
  - Create mini loops with `BEQ/BNE` and verify `pc` changes.

---

## 🧭 Roadmap (nice next steps)

- **RV32M** extension: `MUL/DIV/REM` (funct7=0x01 in `OP` class).
- **Compressed (C) extension**: 16-bit instructions & halfword fetch.
- **Traps/CSRs**: implement a simple machine‐mode (mstatus, mepc, mcause) for `ECALL/EBREAK`.
- **ELF loader**: load compiled RV32I binaries (`riscv32-unknown-elf-gcc`) and run them.
- **Tracer**: optional `traceStep()` that dumps `pc`, decoded mnemonic, and reg/mem writes.
- **Unaligned emulation**: rather than trapping, emulate split accesses (configurable).

---

## 🐛 Troubleshooting

- **`std::to_string` not found**  
  Use `-std=gnu++11` or newer, or use `std::ostringstream`. This project avoids `to_string` in core code.
- **Link/runtime errors on Windows**  
  Prefer **MinGW-w64** (modern GCC) over ancient MinGW; set Code::Blocks compiler to *GNU GCC Compiler (MinGW-w64)*.
- **Everything prints decimal**  
  Use `std::hex << std::showbase` to switch stream format; reset with `std::dec`.

---

## 📚 Glossary

- **RV32I**: RISC-V 32-bit base integer ISA.  
- **GPR**: General-Purpose Register (`x0..x31`).  
- **PC**: Program Counter.  
- **LE**: Little-endian.  
- **SEXT**: Sign extension (propagate sign bit when widening).  
- **Opcode / funct3 / funct7**: Fields in the 32-bit instruction used for decoding.  
- **I/S/B/U/J**: Instruction formats (immediate layouts).

---

## 📝 License

Educational use encouraged. Choose a license that suits you (MIT/Apache-2.0/GPL-3.0).  
Add `LICENSE` to your repo and mention it here.

---

## 🙌 Credits

Built for learning RISC-V and emulator design. Inspired by the RV32I spec and classic teaching emulators.

#ifndef STRUCTS_HPP
#define STRUCTS_HPP

#include <vector>
#include <unordered_map>
#include <string>
#include <map>
using namespace std;

inline void setDisp(uint32_t& instr, int32_t disp) {instr = (instr & 0xFFFFF000)|(disp & 0x0FFF);}
inline void setRegC(uint32_t& instr, uint8_t reg) {instr = (instr & 0xFFFF0FFF)|((reg & 0x0F) << 12);}
inline void setRegB(uint32_t& instr, uint8_t reg) {instr = (instr & 0xFFF0FFFF)|((reg & 0x0F) << 16);}
inline void setRegA(uint32_t& instr, uint8_t reg) {instr = (instr & 0xFF0FFFFF)|((reg & 0x0F) << 20);}
inline void setMod(uint32_t& instr, uint8_t mod) {instr = (instr & 0xFF0FFFFF)|((mod & 0x0F) << 24);}
inline void setOpcode(uint32_t& instr, uint8_t opcode) {instr = (instr & 0xFF0FFFFF)|((opcode & 0x0F) << 28);}

inline int32_t getDisp(uint32_t instr) {uint16_t disp = instr & 0xFFF; return (disp & 0x800) ? (disp | 0xFFFFF000) : disp;}
inline uint8_t getRegC(uint32_t instr) {return (instr >> 12) & 0x0F;}
inline uint8_t getRegB(uint32_t instr) {return (instr >> 16) & 0x0F;}
inline uint8_t getRegA(uint32_t instr) {return (instr >> 20) & 0x0F;}
inline uint8_t getMod(uint32_t instr) {return (instr >> 24) & 0x0F;}
inline uint8_t getOpcode(uint32_t instr) {return (instr >> 28) & 0x0F;}

inline uint32_t createInstruction(uint8_t opcode, uint8_t mod, uint8_t regA, uint8_t regB, uint8_t regC, int32_t disp) {
  uint32_t instr = 0;
  setOpcode(instr, opcode); setMod(instr, mod); 
  setRegA(instr, regA); setRegB(instr, regB); setRegC(instr, regC);
  setDisp(instr, disp);
  return instr;
}

enum Opcode{
  OC_HALT = 0x00,
  OC_INT  = 0x01,
  OC_CALL = 0x02,
  OC_JMP  = 0x03,
  OC_XCHG = 0x04,
  OC_ARTH = 0x05,
  OC_LGC  = 0x06,
  OC_SH   = 0x07,
  OC_ST   = 0x08,
  OC_LD   = 0x09
};

enum CallMode{
  C_REG = 0x00, 
  C_MEM = 0x01
};

enum JmpMode{
  J_REG    = 0x00,
  J_REG_EQ = 0x01,
  J_REG_NE = 0x02,
  J_REG_GT = 0x03,
  J_MEM    = 0x08, 
  J_MEM_EQ = 0x09,
  J_MEM_NE = 0x0A, 
  J_MEM_GT = 0x0B
};

enum ArthMode{
  A_ADD = 0x00,
  A_SUB = 0x01,
  A_MUL = 0x02,
  A_DIV = 0x03
};

enum LgcMode{
  L_NOT = 0x00,
  L_AND = 0x01,
  L_OR  = 0x02,
  L_XOR = 0x03
};

enum ShMode{
  SH_LEFT  = 0x00,
  SH_RIGHT = 0x01
};

enum StMode{
  ST_DIR  = 0x00,
  ST_PUSH = 0x01,
  ST_IND  = 0x02
};

enum LdMode{
  LD_CSRRD  = 0x00,
  LD_REGDIR = 0x01,
  LD_REGIND = 0x02,
  LD_POP    = 0x03,
  LD_CSRWR  = 0x04,
  LD_CSRWRD = 0x05,
  LD_CSRIND = 0x06,
  LD_CSRPOP = 0x07
};

enum Reg{
  SP = 14,
  PC = 15
};

enum CsrReg{
  STATUS  = 0,
  HANDLER = 1,
  CAUSE   = 2
};


struct Symbol {
  int number;
  string name;
  string section;
  int sectionNdx;
  uint32_t value;
  string type;
  uint32_t size = 0;
  bool defined = false;
  bool global = false;
  bool extrn = false;
};

struct RelocationEntry {
  int offset;
  string symbol;
  string type;
  int addend = 0;
};

struct LiteralReference {
  int value;
  vector<int> patchOffs;
};

struct SymbolUsage {
  string name;
  vector<int> patchOffsets;
};

struct Section {
  string name;
  int num;
  vector<uint8_t> content;
  vector<RelocationEntry> relocations;
  uint32_t startAddress = -1;
  map<int, LiteralReference> literalPool;
  vector<int> literalOrder;
  vector<SymbolUsage> symbolPool;
  unordered_map<string, int> symbolOffsets;
};

struct ForwardReference {
  string symbol;
  string section;
  int patchOffset;
  string type;
};

enum State{
  NONE, 
  HEADER,
  CONTENT,
  SYMBOLS,
  RELOCATIONS
};

struct ObjectFile {
  unordered_map<string, Section> sections;
  vector<string> sectionOrder;
  unordered_map<string, Symbol> symbols;
  vector<string> symbolOrder;
};


#endif

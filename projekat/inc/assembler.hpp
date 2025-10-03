#ifndef ASSEMBLER_HPP
#define ASSEMBLER_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include <map>
using namespace std;

#include "structs.hpp"


class Assembler {
public: 
  Assembler();

private:
  string currentSection;
  int locationCounter = 0;
  unordered_map<string, Symbol> symbolTable;
  vector<string> symbolOrder;
  vector<string> sortedSymbolOrder;
  unordered_map<string, int> sectIndexMap;
  map<string, Section> sectionTable;
  vector<string> sectionOrder;
  unordered_map<string, vector<ForwardReference>> forwardReferenceTable;

  void emitByte(uint8_t byte);
  void emitWord(uint32_t word);

  void sortSymbols();

public:
  void printSymbolTable();
  void printSectionContents();

  void addLiteralToPool(int literal, int patchOff);
  void resolveLiteralPool();

  void addSymbolToPool(const string& symbol, int patchOff, string section);
  void resolveSymbolPool();

  void addForwardReference(int offset, const string& symbol, const string& type);
  void resolveSymbolFr(const string& symbol);
  void resolveForwardReferences();

  void addRelocation(int offset, const string& symbol,const string& type, const string& section);

  void finalizeSymbols();
  void writeObjFile(const string& filename);

  void _label(const string& label);
  void d_global(const string& symbol);
  void d_extern(const string& symbol);
  void d_section(const string& symbol);
  void d_word(const string& symbol);
  void d_word(int literal);
  void d_skip(int literal);
  void d_end();

  void i_halt();
  void i_int();
  void i_iret();
  void i_ret();

  void i_call(int literal);
  void i_call(const string& symbol);
  void i_jmp(int literal);
  void i_jmp(const string& symbol);
  void i_beq(int r1, int r2, int literal);
  void i_beq(int r1, int r2, const string& symbol);
  void i_bne(int r1, int r2, int literal);
  void i_bne(int r1, int r2, const string& symbol);
  void i_bgt(int r1, int r2, int literal);
  void i_bgt(int r1, int r2, const string& symbol);

  void i_push(int reg);
  void i_pop(int reg);

  void i_xchg(int r1, int r2);

  void i_add(int r1, int r2);
  void i_sub(int r1, int r2);
  void i_mul(int r1, int r2);
  void i_div(int r1, int r2);

  void i_not(int reg);
  void i_and(int r1, int r2);
  void i_or(int r1, int r2);
  void i_xor(int r1, int r2);

  void i_shl(int r1, int r2);
  void i_shr(int r1, int r2);

  void i_csrrd(int csr, int reg);
  void i_csrwr(int reg, int csr);

  void i_ld_immed(int literal, int reg);
  void i_ld_immed(const string& symbol, int reg);
  void i_ld_memdir(int literal, int reg);
  void i_ld_memdir(const string& symbol, int reg);
  void i_ld_regdir(int r1, int r2);
  void i_ld_regind(int r1, int r2);
  void i_ld_regpom(int r1, int literal, int r2);
  void i_ld_regpom(int r1, const string& symbol, int r2);

  void i_st_immed(int reg, int literal);
  void i_st_immed(int reg, const string& symbol);
  void i_st_memdir(int reg, int literal);
  void i_st_memdir(int reg, const string& symbol);
  void i_st_regdir(int r1, int r2);
  void i_st_regind(int r1, int r2);
  void i_st_regpom(int r1, int r2, int literal);
  void i_st_regpom(int r1, int r2, const string& symbol);

};

extern Assembler* currentAssembler;

#endif

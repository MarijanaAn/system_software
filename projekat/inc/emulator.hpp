#ifndef EMULATOR_HPP
#define EMULATOR_HPP

#include "structs.hpp"

#include <string>
#include <map>
#include <unordered_map>
#include <vector>
#include <cstdint>
using namespace std;

class Emulator {
public:
  Emulator();

private:
  map<uint32_t, uint8_t> memory;
  uint32_t reg[16];
  uint32_t csr[3];
  uint32_t initPCaddr = 0xFFFFFFFF;
  uint32_t initSPaddr = 0x00000000;
  bool finished = false;

  void push(uint32_t value);
  uint32_t pop();

  void writeWordToMem(uint32_t addr, uint32_t val);
  uint32_t readWordFromMem(uint32_t addr);
  bool getNextPC();

public:
  void loadHexFile(const string& filename);
  void initializeRegisters();
  uint32_t fetchInstruction();
  void executeInstruction();
  void printState();


};


#endif

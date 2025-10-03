#include "../inc/emulator.hpp"
#include "../inc/structs.hpp"
using namespace std;
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>

Emulator::Emulator(){}

void Emulator::push(uint32_t value){
  reg[SP] -= 4;
  if(reg[SP] < initSPaddr){
    cerr << "Greska: dosla je do stack overflow-a\n";
    exit(1);
  }
  uint32_t addr = reg[SP];
  writeWordToMem(addr, value); 
}

uint32_t Emulator::pop(){
  if(reg[SP] > 0xFFFFFFFC){
    cerr << "Greska: doslo je do stack underflow-a\n";
    exit(1);
  }
  uint32_t addr = reg[SP];
  uint32_t value = readWordFromMem(addr);
  reg[SP] +=4;
  return value;
}

void Emulator::writeWordToMem(uint32_t addr, uint32_t val){
  memory[addr] = (val >>24) & 0xFF;
  memory[addr+1] = (val >>16) & 0xFF;
  memory[addr+2] = (val >>8) & 0xFF;
  memory[addr+3] = (val >>0) & 0xFF;
  //menjano za little-endian
  // memory[addr] = (val >>0) & 0xFF;
  // memory[addr+1] = (val >>8) & 0xFF;
  // memory[addr+2] = (val >>16) & 0xFF;
  // memory[addr+3] = (val >>24) & 0xFF;
}

uint32_t Emulator::readWordFromMem(uint32_t addr){
  uint32_t res =0;
  res = (static_cast<uint32_t>(memory[addr]) << 24)
  | (static_cast<uint32_t>(memory[addr+1]) << 16)
  | (static_cast<uint32_t>(memory[addr+2]) << 8)
  | (static_cast<uint32_t>(memory[addr+3]) << 0);
  //menjano za little-endian
  // res = (static_cast<uint32_t>(memory[addr]) << 0)
  // | (static_cast<uint32_t>(memory[addr+1]) << 8)
  // | (static_cast<uint32_t>(memory[addr+2]) << 16)
  // | (static_cast<uint32_t>(memory[addr+3]) << 24);
  return res;
}

bool Emulator::getNextPC(){
  auto iter = memory.upper_bound(reg[PC]+3);
  if(iter!=memory.end()){
    reg[PC] = iter->first;
    return true;
  } else{
    return false;
  }
}

void Emulator::loadHexFile(const string& filename){
  ifstream in(filename);
  if(!in.is_open()){
    cerr << "Greska: nemoguce je otvoriti fajl " << filename << "\n";
    exit(1);
  }
  string line;
  while(getline(in, line)){
    if(line.empty())continue;
    stringstream ss(line);
    string strAddr;
    ss >> strAddr;
    if(strAddr.back() !=':'){
      cerr << "Greska: neispravna linija u hex fajlu\n";
      exit(1);
    }
    strAddr.pop_back();
    uint32_t addr = stoul(strAddr, nullptr, 16);
    if(addr > 0xFFFFFFFF){
      cerr << "Greska: neispravna adresa " << addr << ". Adresa mora biti 0x00000000-oxFFFFFFFF\n";
      exit(1); 
    }
    if(addr < initPCaddr) initPCaddr = addr;
    string strByte;
    while(ss >> strByte){
      uint8_t byte = static_cast<uint8_t>(stoul(strByte, nullptr, 16));
      memory[addr++]=byte;
    }
    if(addr > initSPaddr) initSPaddr = addr; 
  }
  in.close();
}

void Emulator::initializeRegisters(){
  for(int i =0; i < 14; i++) reg[i] = 0;
  reg[SP] = 0x00000000;
  reg[PC] = initPCaddr;
}

uint32_t Emulator::fetchInstruction(){
  uint32_t instr = 0;
  if(reg[PC] >= initSPaddr) {
    finished = true;
    return 0xFFFFFFFF;
  }
  auto it = memory.find(reg[PC]+3);
  if(it == memory.end()){
    cerr << "Greska: adresa kojoj se pristupa ne postoji\n";
    exit(1);
  }
  instr |= memory[reg[PC]] <<24;
  instr |= memory[reg[PC] +1] <<16;
  instr |= memory[reg[PC] +2] <<8;
  instr |= memory[reg[PC] +3];
  //menjano za little-endian
  // instr |= memory[reg[PC]] <<0;
  // instr |= memory[reg[PC] +1] <<8;
  // instr |= memory[reg[PC] +2] <<16;
  // instr |= memory[reg[PC] +3] << 24;
  // cout << "pc: " << hex << reg[PC] << "  ";
  // cout << hex << instr << endl;

  if(!getNextPC()){
    finished = true;
    return 0xFFFFFFFF;
  }
  return instr;

}

void Emulator::executeInstruction(){
  while (!finished){
    uint32_t instr = fetchInstruction();
    uint8_t opcode = getOpcode(instr);
    uint8_t mod = getMod(instr);
    uint8_t a = getRegA(instr);
    uint8_t b = getRegB(instr);
    uint8_t c = getRegC(instr);
    uint32_t disp = getDisp(instr);
    uint32_t address;
    uint8_t opcmod = instr >> 24;
    switch(opcmod){
      case 0x00:
        finished = true;
        break;
      case 0x10:
        push(csr[STATUS]); push(reg[PC]);
        csr[CAUSE] = 4;
        csr[STATUS] = csr[STATUS] & (~0x1);
        reg[PC] = csr[HANDLER];
        break;
      case 0x20:
        push(reg[PC]); reg[PC] = reg[a] + reg[b] + disp;
        break;
      case 0x21:
        address = reg[a] + reg[b] + disp;
        push(reg[PC]); reg[PC] = readWordFromMem(address);
        break;
      case 0x30:
        reg[PC] = reg[a] + disp;
        break;
      case 0x31:
        if(reg[b] == reg[c]) reg[PC] = reg[a] + disp;
        break;
      case 0x32:
        if(reg[b] != reg[c]) reg[PC] = reg[a] + disp;
        break;
      case 0x33:
        if(static_cast<int32_t>(reg[b]) > static_cast<int32_t>(reg[c])) reg[PC] = reg[a] + disp;
        break;
      case 0x38:
        address = reg[a] + disp;
        reg[PC] = readWordFromMem(address);
        break;
      case 0x39:
        address = reg[a] + disp;
        if(reg[b] == reg[c]) reg[PC] = readWordFromMem(address);
        break;
      case 0x3a:
        address = reg[a] + disp;
        if(reg[b] != reg[c]) reg[PC] = readWordFromMem(address);
        break;
      case 0x3b:
        address = reg[a] + disp;
        if(static_cast<int32_t>(reg[b]) > static_cast<int32_t>(reg[c]))
        reg[PC] = readWordFromMem(address);
        break;
      case 0x40:
        address = reg[b];
        reg[b] = reg[c];
        reg[c] = address;
        break;
      case 0x50:
        reg[a] = reg[b] + reg[c];
        break;
      case 0x51:
        reg[a] = reg[b] - reg[c];
        break;
      case 0x52:
        reg[a] = reg[b] * reg[c];
        break;
      case 0x53:
        reg[a] = reg[b] / reg[c];
        break;
      case 0x60:
        reg[a] = ~reg[b];
        break;
      case 0x61:
        reg[a] = reg[b] & reg[c];
        break;
      case 0x62:
        reg[a] = reg[b] | reg[c];
        break;
      case 0x63:
        reg[a] = reg[b] ^ reg[c];
        break;
      case 0x70:
        reg[a] = reg[b] << reg[c];
        break;
      case 0x71:
        reg[a] = reg[b] >> reg[c];
        break;
      case 0x80:
        address = reg[a] + reg[b] + disp;
        writeWordToMem(address, reg[c]);
        break;
      case 0x81:
        reg[a] += disp; writeWordToMem(reg[a], reg[c]);
        break;
      case 0x82:
        address = static_cast<uint32_t>(reg[a]+ reg[b]+disp);
        address = static_cast<uint32_t>(readWordFromMem(address));
        writeWordToMem(address, reg[c]);
        break;
      case 0x90:
        reg[a] = csr[b];
        break;
      case 0x91:
        reg[a] = reg[b] + disp;
        break;
      case 0x92:
        address = reg[b] + reg[c] + disp;
        reg[a] = readWordFromMem(address);
        break;
      case 0x93:
        reg[a] = readWordFromMem(reg[b]);
        reg[b] += disp;
        break;
      case 0x94:
        csr[a] = reg[b];
        break;
      case 0x95:
        csr[a] = reg[b] | disp;
        break;
      case 0x96:
        address = reg[b] + reg[c] + disp;
        csr[a] = readWordFromMem(address);
        break;
      case 0x97:
        csr[a] = readWordFromMem(reg[b]); reg[b] += disp;
        break;
      default:
        break;
    }
  }
}

void Emulator::printState(){
    cout << "-------------------------------------------------------------------\n";
    cout << "Emulated processor executed halt instruction\n";
    cout << "Emulated processor state:\n";
    for(int i=0; i < 16; i++ ){
      cout << "r" << dec << i << "=";
      cout << "0x" << setw(8) << setfill('0') << hex << reg[i];
      if((i+1) %4 == 0) cout << "\n";
      else cout << "   ";
    }
}

bool hasHexExtension(const string& filename){
  size_t pos = filename.find(".");
  return (pos != string::npos && filename.substr(pos) == ".hex");
}

int main(int argc, char* argv[]) {
  Emulator emulator;
  if(argc !=2){
    cerr << "Greska: ocekivan je jedan argument(.hex fajl)\n";
    return 1; 
  }
  string hexFile = argv[1];
  if(!hasHexExtension(hexFile)){
    cerr << "Greska: fajl " << hexFile << " mora imati .hex ekstenziju\n";
    return 1;
  }

  emulator.loadHexFile(hexFile);
  emulator.initializeRegisters();
  emulator.executeInstruction();
  emulator.printState();
  return 0;
}

#include "../inc/assembler.hpp"
#include "../parser.tab.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <fstream>

extern FILE* yyin;
Assembler* currentAssembler;

using Word = uint32_t;

Assembler::Assembler(){
  Symbol& symbol = symbolTable["UND"];
  symbol.number = 0;
  symbol.type = "NOTYP";
  symbol.name = "UND";
  symbolOrder.push_back("UND");
  currentSection = "UND";
}

void Assembler::emitByte(uint8_t byte){
  sectionTable[currentSection].content.push_back(byte);
  locationCounter++;
}

void Assembler::emitWord(Word word) {
  emitByte((word >> 24) & 0xFF);
  emitByte((word >> 16) & 0xFF);
  emitByte((word >> 8) & 0xFF);
  emitByte((word >> 0) & 0xFF);
  //menjano za little-endian
  // emitByte((word >> 0) & 0xFF);
  // emitByte((word >> 8) & 0xFF);
  // emitByte((word >> 16) & 0xFF);
  // emitByte((word >> 24) & 0xFF);
}

void Assembler::printSymbolTable(){
  cout << "------------TABELA SIMBOLA------------\n";
  cout << left << setw(7) << "R. broj"
  << setw(15) << "Ime"
  << setw(10) << "Definisan"
  << setw(15) << "Sekcija"
  << setw(16) << "Vrednost"
  << setw(10) << "Bind"
  << setw(10) << "Extern\n";
  cout << string(76, '-') << "\n";
  // int symbolNumber = 0;

  // //UND- prvi simbol
  // cout << left << setw(7) << 0
  // << setw(15) << "UND"
  // << setw(10) << "ne"
  // << setw(15) << "UND"
  // << setw(16) << "0"
  // << setw(10) << "LOC"
  // << setw(10) << "ne" << "\n";
  // symbolNumber++;

  // //sekcije
  // for(const auto& name: sectionOrder){
  //   auto it = symbolTable.find(name);
  //   if(it != symbolTable.end()){
  //     auto& sym = symbolTable[name];
  //     sym.number = symbolNumber++;
  //     cout << left << setw(7) << sym.number
  //     << setw(15) << sym.name
  //     << setw(10) << "da"
  //     << setw(15) << "UND"
  //     << setw(16) << sym.value
  //     << setw(10) << (sym.global ? "GLOB" : "LOC")
  //     << setw(10) << (sym.extrn ? "da" : "ne") << "\n";
  //   }
  // }
  for(const auto& name: sortedSymbolOrder){
    // if(find(sectionOrder.begin(), sectionOrder.end(), name) != sectionOrder.end()) continue;
    // if(name == "UND" ) continue;
    auto& sym = symbolTable[name];
    //sym.number = sym.number;
    cout << left << setw(7) << sym.number
      << setw(15) << sym.name
      << setw(10) << (sym.defined ? "da" : "ne")
      << setw(15) << (sym.section=="" ? "UND" : sym.section)
      << setw(16) << sym.value
      << setw(10) << (sym.global ? "GLOB" : "LOC")
      << setw(10) << (sym.extrn ? "da" : "ne") << "\n";
  }
  cout << "\n";


}

  void Assembler::printSectionContents(){
    for(const auto& name: sectionOrder){
    auto& section = sectionTable[name];
    cout << "--------Sadrzaj sekcije " << section.name << "--------\n";
    int i = 0;
    for(uint8_t byte: section.content){
        printf("%02X ", byte);
        i++;
        if(i%4 == 0) cout << "   ";
        if(i%16 == 0) cout << "\n";
    }
    if(i%16 != 0) cout << "\n";
    cout << "\n";
    }
  }

  void Assembler::addLiteralToPool(int literal, int patchOff){
    Section& section = sectionTable[currentSection];
    auto it = section.literalPool.find(literal);
    if(it != section.literalPool.end()){
      it->second.patchOffs.push_back(patchOff);
    } else {
      LiteralReference lr;
      lr.value = literal;
      lr.patchOffs.push_back(patchOff);
      section.literalPool[literal] = lr;
      section.literalOrder.push_back(literal);
    }
  }

  void Assembler::resolveLiteralPool(){
    map<string, Section>::iterator itSect; 
    for(itSect = sectionTable.begin(); itSect != sectionTable.end(); ++itSect){
        Section& section = itSect->second;
        map<int, LiteralReference>& pool = section.literalPool;
        if(pool.empty()) continue;
        for(vector<int>::iterator itValue = section.literalOrder.begin(); itValue != section.literalOrder.end(); ++itValue){
            int literal = *itValue;
            LiteralReference& lr = pool[literal];
            int literalAddr = section.content.size();
            section.content.push_back((literal >>24) & 0xFF);
            section.content.push_back((literal >>16) & 0xFF);
            section.content.push_back((literal >>8) & 0xFF);
            section.content.push_back((literal >>0)  & 0xFF);
            //menjano za little-endian
            // section.content.push_back((literal >>0) & 0xFF);
            // section.content.push_back((literal >>8) & 0xFF);
            // section.content.push_back((literal >>16) & 0xFF);
            // section.content.push_back((literal >>24)  & 0xFF);
            for(vector<int>::iterator itOffset = lr.patchOffs.begin(); itOffset != lr.patchOffs.end(); ++itOffset){
                int offset = *itOffset;

                if((offset +3 ) >= (int)section.content.size()){
                    cerr << "Greska: offset za literal" << literal << " je pogresan\n";
                    exit(1);
                }
                uint32_t instr = (section.content[offset] << 24) | (section.content[offset +1] << 16) | 
                (section.content[offset +2] << 8) | (section.content[offset +3] << 0);

                int32_t disp = literalAddr - offset -4;

                if(disp > 2047 || disp < -2048) {
                    cerr << "Greska: displacement ne staje u 12 bita";
                    exit(1);
                }
                section.content[offset +2] = (section.content[offset+2] & 0xF0) | ((disp>>8) & 0x0F);
                section.content[offset +3] = (disp & 0xFF);
                //menjano za little-endian
                // section.content[offset + 0] = disp & 0xFF;
                // section.content[offset + 1] = (section.content[offset + 1] & 0xF0) | (disp >> 8) & 0x0F;

            }
        }
    pool.clear();
    section.literalOrder.clear();
    }
  }

  void Assembler::addSymbolToPool(const string& symbol, int patchOff, string section){
    Section& sect = sectionTable[section];     
    for(auto& usage : sect.symbolPool) {
        if(usage.name == symbol) {
            usage.patchOffsets.push_back(patchOff);
            return;}
    }
    SymbolUsage usage;
    usage.name = symbol;
    usage.patchOffsets.push_back(patchOff);
    sect.symbolPool.push_back(usage); 
  }

  void Assembler::resolveSymbolPool(){
    for(map<string, Section>::iterator itSect = sectionTable.begin(); itSect != sectionTable.end(); ++itSect){
        Section& sect = itSect->second;
        int addr = sect.content.size(); 
        for(size_t i = 0; i < sect.symbolPool.size(); ++i){
            const SymbolUsage& us = sect.symbolPool[i];
            const string& sym = us.name;
            if(sect.symbolOffsets.count(sym)==0){
                int offSect = sect.content.size();
                sect.symbolOffsets[sym]= offSect;
                for(int j =0; j< 4; ++j) sect.content.push_back(0);
                // RelocationEntry re;
                // re.offset = offSect;
                // re.type = "ABS32";
                // re.symbol = sym;
                addRelocation(offSect, sym, "ABS32", sect.name);
            }
        }
        for(size_t i= 0; i< sect.symbolPool.size(); ++i){
            const SymbolUsage& us = sect.symbolPool[i];   
            int symOffset = sect.symbolOffsets[us.name];

            for(size_t j = 0; j < us.patchOffsets.size(); ++j) {
                //cout << "pacujem simbol " << us.name << " u sekciji " << sect.name << "\n";
                int patchOff = us.patchOffsets[j];
                int disp = symOffset - patchOff -4;
                sect.content[patchOff +2] = (sect.content[patchOff+2] & 0xF0) | ((disp>>8) & 0x0F);
                sect.content[patchOff +3] = (disp & 0xFF);
                //menjano za little-endian
                // sect.content[patchOff + 0] = disp & 0xFF;
                // sect.content[patchOff+ 1] = (sect.content[patchOff + 1] & 0xF0) | (disp >> 8) & 0x0F;
            }
        }
    }

    for(map<string, Section>::iterator itSect= sectionTable.begin(); itSect != sectionTable.end(); ++itSect){
        Section& sect = itSect->second;
        sect.symbolPool.clear();
        sect.symbolOffsets.clear();
    }
  }

  void Assembler::addForwardReference(int offset, const string& symbol, const string& type){
    ForwardReference fr;
    fr.patchOffset = offset;
    fr.symbol = symbol;
    fr.type = type;
    fr.section = currentSection;
    forwardReferenceTable[symbol].push_back(fr);
    }

  void Assembler::resolveSymbolFr(const string& symbol){
    auto refsIt = forwardReferenceTable.find(symbol);
    if(refsIt == forwardReferenceTable.end()) return;

    auto symIt = symbolTable.find(symbol);
    if(symIt == symbolTable.end()){
      cerr << "Greska: simbol " << symbol << " nije u tabeli simbola\n";
      exit(1);
    }
    const Symbol& sym = symIt->second;
    int value = sym.value;
    const auto& refs = refsIt->second;
    for(const ForwardReference& ref: refs){
        if(sym.defined && sym.section == ref.section) {
        auto secIt = sectionTable.find(ref.section);
        if(secIt == sectionTable.end()){
            cerr << "Greska: sekcija " << ref.section << " nije pronadjena za simbol\n";
            exit(1);
        }
        Section& section = secIt->second;
        int offset = ref.patchOffset;

        if(offset +3 >= (int)section.content.size()){
            cerr << "Greska: los offset pri resavanju simbola " << symbol << " u sekciji "<< ref.section <<"\n";
            exit(1);
        }

        if(ref.type == "ABS32") {
            int32_t disp = value - offset-4;
            if(disp > 2047 || disp < -2048) {
                cerr << "Greska: simbol " << symbol << " ne staje u 12-bitni offset";
                exit(1);
            }
            section.content[offset + 2] = (section.content[offset + 2] & 0xF0) | (disp >> 8) & 0x0F;
            section.content[offset + 3] = disp & 0xFF;
            //menjano za little-endian
            // section.content[offset + 0] = disp & 0xFF;
            // section.content[offset + 1] = (section.content[offset + 1] & 0xF0) | (disp >> 8) & 0x0F;

        }else {
            cerr << "Greska: nepoznati tip relokacije za simbol " << symbol << "\n";
            exit(1);
        }
    } 
    }
    forwardReferenceTable.erase(refsIt);
  }

  void Assembler::resolveForwardReferences(){
    vector<string> symbolsToResolve;
    for(const auto& pair : forwardReferenceTable){
        symbolsToResolve.push_back(pair.first);
    }
    for( const string& symbol: symbolsToResolve) resolveSymbolFr(symbol);
  }

  void Assembler::addRelocation(int offset, const string& symbol,const string& type, const string& section){
    RelocationEntry re;
    re.offset = offset; 
    re.symbol = symbol;
    re.type = type;
    sectionTable[section].relocations.push_back(re);
  }

  void Assembler::finalizeSymbols(){
    for(auto& entry: symbolTable){
      Symbol& sym = entry.second;
      if(sym.global && !sym.defined) sym.extrn = true;
    }
  }

  void Assembler::sortSymbols(){
    sortedSymbolOrder.clear();
    int symNumber = 0;

    if(symbolTable.count("UND")) {
      symbolTable["UND"].number = symNumber++;
      symbolTable["UND"].value = 0;
      symbolTable["UND"].size = 0;
      symbolTable["UND"].type = "NOTYP";
      symbolTable["UND"].global = false;
      symbolTable["UND"].defined = false;
      symbolTable["UND"].extrn = true;
      sortedSymbolOrder.push_back("UND");
    }

    int sectionIndex = 1;
    //unordered_map<string, int> sectIndexMap;
    for(const auto& name: sectionOrder) {
      sectIndexMap[name] = sectionIndex;
      auto it = symbolTable.find(name);
      if(it != symbolTable.end()){
        it->second.number = symNumber++;
        sortedSymbolOrder.push_back(name);
      }
      sectionIndex++;
    }

    for(const auto& name : symbolOrder){
      auto it = symbolTable.find(name);
      if(it != symbolTable.end() && !it->second.global && it->second.defined){
        it->second.number = symNumber++;
        sortedSymbolOrder.push_back(name);
      }
    }

    for(const auto& name : symbolOrder){
      auto it = symbolTable.find(name);
      if(it != symbolTable.end() && it->second.global && it->second.defined){
        it->second.number = symNumber++;
        sortedSymbolOrder.push_back(name);
      }
    }

    for(const auto& name : symbolOrder){
      auto it = symbolTable.find(name);
      if(it != symbolTable.end() && it->second.global && !it->second.defined){
        it->second.number = symNumber++;
        sortedSymbolOrder.push_back(name);
      }
    }
  }


  void Assembler::writeObjFile(const string& filename){
    ofstream out(filename, ios::binary);
    if (!out.is_open()) {
        cerr << "Greska: Nemoguce je otvoriti " <<filename <<" fajl";
        exit(1);
    }

    // out << "----- HEADER -----\n" ;
    // for(const auto& name: sectionOrder){
    //   const auto& sect = sectionTable[name];
    //   out << name << "\n";
    // }
    // out << "\n";  
    for(const auto& name: sectionOrder){
      const auto& sect = sectionTable[name];
      out << "#." << name << "\n";
      for(size_t i =0; i < sect.content.size(); i++){
        char byteStr[3];
        sprintf(byteStr, "%02X", sect.content[i] );
        out << byteStr;
        if((i + 1)%4 == 0) out << " ";
        if((i + 1)%16 == 0) out << "\n";
      }
      if(sect.content.size()%16 != 0) out << "\n";
      out << "\n";
    }
    
    out << "#.symtab\n";
    out << "Num\tValue\tSize\tType\tBind\tNdx\tName\n";
    sortSymbols();
    // int symNumber = 0;
    // out << symNumber++ << "\t"
    // << setw(8) << setfill('0') << hex << 0 << "\t"
    // << 0 << "\t"
    // << "NOTYP\t"
    // << "LOC\t"
    // << "UND\t"
    // << "UND\n";

    // int sectionIndex = 1;
    // unordered_map<string, int> sectIndexMap;
    // for(const auto& name: sectionOrder) {
    //   sectIndexMap[name] = sectionIndex;
    //   auto it = symbolTable.find(name);
    //   if(it != symbolTable.end()){
    //     const auto& sym = it->second;
    //     out << symNumber++ << "\t" << setw(8) << setfill('0') << hex << sym.value << "\t"
    //     << sym.size << "\t"
    //     << "SCTN\t" << "LOC\t" << sectionIndex << "\t" << name <<"\n";
    //   }
    //   sectionIndex++;
    // }

    for(const auto& name : sortedSymbolOrder) {
      const auto& sym = symbolTable.at(name);
      
      out << dec << sym.number << "\t" 
      << setw(8) << setfill('0') << hex << sym.value <<"\t"
      << sym.size << "\t"
      << sym.type << "\t" 
      << (sym.global ? "GLOB" : "LOC")  << "\t"
      << (sym.defined ? to_string(sectIndexMap[sym.section]) : "UND") << "\t"
      << sym.name << "\n";

    } out << "\n";


    for(const auto& name: sectionOrder){
      const auto& sect = sectionTable[name];
      if(sect.relocations.empty()) continue;
      out << "#.rela." << sect.name << "\n";
      out << "offset\ttype\tsymbol\taddend\n";
      for(const auto& rel: sect.relocations){
        out << rel.offset << "\t" << rel.type << "\t" << rel.symbol << "\t" << rel.addend << "\n";
      }
    }
    out.close();
  }


//---------------------DIREKTIVE------------------- 
  void Assembler::_label(const string& label){
    cout << "labela: " << label << "\n";
    auto s = symbolTable.find(label);
    if(s != symbolTable.end()){
      if(s->second.defined){
        cerr << "Greska: labela " << label << " je vec definisana\n";
        exit(1);
      }
    }
    if(find(symbolOrder.begin(), symbolOrder.end(), label) == symbolOrder.end()){
      symbolOrder.push_back(label);
    }

    Symbol& symbol = symbolTable[label];
    symbol.name = label;
    symbol.defined = true;
    symbol.section = currentSection;
   // cout << "Simbol " << label << " je definisan u sekciji " << currentSection << endl;
    symbol.value = locationCounter;
    symbol.type = "NOTYP";

    resolveSymbolFr(label);
  }

  void Assembler::d_global(const string& symbol){
    cout << ".global" << symbol << "\n";
    if(!symbolTable.count(symbol)){
      Symbol& sym = symbolTable[symbol];
      symbolOrder.push_back(symbol);
      sym.name = symbol;
      sym.global = true;
      sym.type = "NOTYP";
    } else{
      Symbol& sym = symbolTable[symbol];
      sym.global = true;
    }
  }

  void Assembler::d_extern(const string& symbol){
    cout << ".extern " << symbol << "\n";
    auto sym = symbolTable.find(symbol);
    if(sym != symbolTable.end()){
      if(sym->second.defined){
        cerr << "Greska: simbol " << symbol << " ne moze biti istovremeno eksteran i definisan\n";
        exit(1);
      }
    } else{
      symbolOrder.push_back(symbol);
    }

    Symbol& s = symbolTable[symbol];
    s.name = symbol;
    s.extrn = true;
    s.global = true;
    s.defined = false;
    s.section = "UND";
    s.type = "NOTYP";
  }

  void Assembler::d_section(const string& symbol){
    cout << ".section " << symbol << "\n";
    if(sectionTable.find(symbol) == sectionTable.end()){
      sectionTable[symbol] = Section{symbol};
      sectionOrder.push_back(symbol);
    }
    if(symbolTable.find(symbol) == symbolTable.end()){
      Symbol& sym = symbolTable[symbol];
      symbolOrder.push_back(symbol);
      sym.name = symbol;
      sym.type = "SCTN";
      sym.section = "UND";
    }
    currentSection = symbol;

   // cout << "Postavljena trenutna sekcija na " << currentSection << endl;
    locationCounter = sectionTable[symbol].content.size();
  }

  void Assembler::d_word(const string& symbol){
    cout << ".word " << symbol << "\n";
    int patchOffset = locationCounter;
    emitWord(0);
    addRelocation(patchOffset, symbol, "ABS32", currentSection);
    if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
  }

  void Assembler::d_word(int literal){
    cout << ".word " << literal << "\n";
    int lit = ((literal >> 24) & 0x000000FF) |
    ((literal >> 8) & 0x0000FF00) |
    ((literal << 8) & 0x00FF0000) |
    ((literal << 24) & 0xFF000000) ;
    emitWord(static_cast<Word>(lit));
  }

  void Assembler::d_skip(int literal){
    cout << ".skip " << literal << "\n";
    if(currentSection.empty()){
      cerr << "Greska: direktiva .skip se mora naci unutar sekcije\n";
      exit(1);
    }
    for(int i = 0; i < literal; i++){
      emitByte(0);
    }
  }

  void Assembler::d_end(){
    cout << ".end\n";
    resolveForwardReferences();
    resolveLiteralPool();
    resolveSymbolPool();
    finalizeSymbols();
  }


//---------------------INSTRUKCIJE-------------------   
  void Assembler::i_halt(){
    cout << "halt\n";
    uint32_t instr = createInstruction(OC_HALT, 0, 0, 0, 0, 0);
    emitWord(instr);
  }

  void Assembler::i_int(){
    cout << "int\n";
    uint32_t instr = createInstruction(OC_INT, 0, 0, 0, 0, 0);
    emitWord(instr);
  }

  void Assembler::i_iret(){
    cout << "iret\n";
    uint32_t instr = createInstruction(OC_LD, LD_REGDIR, SP, SP, 0, 8);
    emitWord(instr);
    instr = createInstruction(OC_LD, LD_CSRIND, STATUS, SP, 0, -4);
    emitWord(instr);
    instr = createInstruction(OC_LD, LD_REGIND, PC, SP, 0, -8);
    emitWord(instr);
  }

  void Assembler::i_ret(){
    cout << "ret\n";
    uint32_t instr = createInstruction(OC_LD, LD_POP, PC, SP, 0, 4);
    emitWord(instr);
  }

  void Assembler::i_call(int literal){
    cout << "call " << literal << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_CALL, C_MEM, PC, 0, 0, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_CALL, C_REG, 0, 0, 0, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_call(const string& symbol){
    cout << "call " << symbol << "\n";
    uint32_t instr;
    if(symbolTable[symbol].defined && symbolTable[symbol].section == currentSection){
      int patchOffset = symbolTable[symbol].value - locationCounter;
      instr = createInstruction(OC_CALL, C_REG, PC, 0, 0, patchOffset);
      emitWord(instr);
    } else{
      int patchOffset = locationCounter;
      instr = createInstruction(OC_CALL, C_MEM, PC, 0, 0, 0);
      emitWord(instr);
      addSymbolToPool(symbol, patchOffset, currentSection);
      if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
    }

  }

  void Assembler::i_jmp(int literal){
    cout << "jmp " << literal << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM, PC, 0, 0, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_JMP, J_REG, 0, 0, 0, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_jmp(const string& symbol){
    cout << "jmp " << symbol << "\n";
    uint32_t instr;
    if(symbolTable[symbol].defined && symbolTable[symbol].section == currentSection){
      int patchOffset = symbolTable[symbol].value - locationCounter - 4;
      instr = createInstruction(OC_JMP, J_REG, PC, 0, 0, patchOffset);
      emitWord(instr);
    } else{
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM, PC, 0, 0, 0);
      emitWord(instr);
      addSymbolToPool(symbol, patchOffset, currentSection);
      if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
    }
  }

  void Assembler::i_beq(int r1, int r2, int literal){
    cout << "beq r" << r1 << ", r" << r2 << ", " << literal << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_EQ, PC, r1, r2, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_JMP, J_REG_EQ, 0, r1, r2, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_beq(int r1, int r2, const string& symbol){
    cout << "beq r" << r1 << ", r" << r2 << ", " << symbol << "\n";
    uint32_t instr;
    if(symbolTable[symbol].defined && symbolTable[symbol].section == currentSection){
      int patchOffset = symbolTable[symbol].value - locationCounter - 4;
      instr = createInstruction(OC_JMP, J_REG_EQ, PC, r1, r2, patchOffset);
      emitWord(instr);
    } else{
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_EQ, PC, r1, r2, 0);
      emitWord(instr);
      addSymbolToPool(symbol, patchOffset, currentSection);
      if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
    }
  }

  void Assembler::i_bne(int r1, int r2, int literal){
    cout << "bne r" << r1 << ", r" << r2 << ", " << literal << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_NE, PC, r1, r2, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_JMP, J_REG_NE, 0, r1, r2, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_bne(int r1, int r2, const string& symbol){
    cout << "bne r" << r1 << ", r" << r2 << ", " << symbol << "\n";
    uint32_t instr;
    if(symbolTable[symbol].defined && symbolTable[symbol].section == currentSection){
      int patchOffset = symbolTable[symbol].value - locationCounter - 4;
      instr = createInstruction(OC_JMP, J_REG_NE, PC, r1, r2, patchOffset);
      emitWord(instr);
    } else{
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_NE, PC, r1, r2, 0);
      emitWord(instr);
      addSymbolToPool(symbol, patchOffset, currentSection);
      if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
    }
  }

  void Assembler::i_bgt(int r1, int r2, int literal){
    cout << "bgt r" << r1 << ", r" << r2 << ", " << literal << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_GT, PC, r1, r2, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_JMP, J_REG_GT, 0, r1, r2, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_bgt(int r1, int r2, const string& symbol){
    cout << "bgt r" << r1 << ", r" << r2 << ", " << symbol << "\n";
    uint32_t instr;
    if(symbolTable[symbol].defined && symbolTable[symbol].section == currentSection){
      int patchOffset = symbolTable[symbol].value - locationCounter - 4;
      instr = createInstruction(OC_JMP, J_REG_GT, PC, r1, r2, patchOffset);
      emitWord(instr);
    } else{
      int patchOffset = locationCounter;
      instr = createInstruction(OC_JMP, J_MEM_GT, PC, r1, r2, 0);
      emitWord(instr);
      addSymbolToPool(symbol, patchOffset, currentSection);
      if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
    }
  }

  void Assembler::i_push(int reg){
    cout << "push r" << reg << "\n";
    uint32_t instr = createInstruction(OC_ST, ST_PUSH, SP, 0, reg, -4);
    emitWord(instr);
  }

  void Assembler::i_pop(int reg){
    cout << "pop r" << reg << "\n";
    uint32_t instr = createInstruction(OC_LD, LD_POP, reg, SP, 0, 4);
    emitWord(instr);
  }

  void Assembler::i_xchg(int r1, int r2){
    cout << "xchg r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_XCHG, 0, 0, r1, r2, 0);
    emitWord(instr);
  }

  void Assembler::i_add(int r1, int r2){
    cout << "add r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_ARTH, A_ADD, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_sub(int r1, int r2){
    cout << "sub r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_ARTH, A_SUB, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_mul(int r1, int r2){
    cout << "mul r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_ARTH, A_MUL, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_div(int r1, int r2){
    cout << "div r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_ARTH, A_DIV, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_not(int reg){
    cout << "not r" << reg << "\n";
    uint32_t instr = createInstruction(OC_LGC, L_NOT, reg, reg, 0, 0);
    emitWord(instr);
  }

  void Assembler::i_and(int r1, int r2){
    cout << "and r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_LGC, L_AND, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_or(int r1, int r2){
    cout << "or r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_LGC, L_OR, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_xor(int r1, int r2){
    cout << "xor r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_LGC, L_XOR, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_shl(int r1, int r2){
    cout << "shl r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_SH, SH_LEFT, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_shr(int r1, int r2){
    cout << "shr r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_SH, SH_RIGHT, r2, r2, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_csrrd(int csr, int reg){
    cout << "csrrd csr" << csr << ", r" << reg << "\n";
    uint32_t instr = 0;
    switch(csr){
      case 16: instr = createInstruction(OC_LD, LD_CSRRD, reg, STATUS, 0, 0); break;
      case 17: instr = createInstruction(OC_LD, LD_CSRRD, reg, HANDLER, 0, 0); break;
      case 18: instr = createInstruction(OC_LD, LD_CSRRD, reg, CAUSE, 0, 0); break;
      default:
      cerr << "Greska: nepoznati csr registar" << csr << "\n";
      exit(1);
    }
    emitWord(instr);
  }

  void Assembler::i_csrwr(int reg, int csr){
    cout << "csrwr r" << reg << ", csr" << csr << "\n";
    uint32_t instr = 0;
    switch(csr){
      case 16: instr = createInstruction(OC_LD, LD_CSRWR, STATUS, reg, 0, 0); break;
      case 17: instr = createInstruction(OC_LD, LD_CSRWR, HANDLER, reg, 0, 0); break;
      case 18: instr = createInstruction(OC_LD, LD_CSRWR, CAUSE, reg, 0, 0); break;
      default:
      cerr << "Greska: nepoznati csr registar" << csr << "\n";
      exit(1);
    }
    emitWord(instr);
  }

  void Assembler::i_ld_immed(int literal, int reg){
    cout << "ld $" << literal << ", r" << reg << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_LD, LD_REGIND, reg, PC, 0, 0);
      emitWord(instr);
      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_LD, LD_REGDIR, reg, 0, 0, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_ld_immed(const string& symbol, int reg){
    cout << "ld $" << symbol << ", r" << reg << "\n";
    int patchOffset = locationCounter;
    uint32_t instr = createInstruction(OC_LD, LD_REGIND, reg, PC, 0, 0);
    emitWord(instr);

    addSymbolToPool(symbol, patchOffset, currentSection);
    if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
  }

  void Assembler::i_ld_memdir(int literal, int reg){
    cout << "ld " << literal << ", r" << reg << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      i_ld_immed(literal, reg);
      instr = createInstruction(OC_LD, LD_REGIND, reg, reg, 0, 0);
      emitWord(instr);
    } else{
      instr = createInstruction(OC_LD, LD_REGIND, reg, 0, 0, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_ld_memdir(const string& symbol, int reg){
    cout << "ld " << symbol << ", r" << reg << "\n";
    int patchOffset = locationCounter;
    i_ld_immed(symbol, reg);
    uint32_t instr = createInstruction(OC_LD, LD_REGIND, reg, reg, 0, 0);
    emitWord(instr);

    if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
  }

  void Assembler::i_ld_regdir(int r1, int r2){
    cout << "ld r" << r1 << ", r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_LD, LD_REGDIR, r2, r1, 0, 0);
    emitWord(instr);
  }

  void Assembler::i_ld_regind(int r1, int r2){
    cout << "ld [r" << r1 << "], r" << r2 << "\n";
    uint32_t instr = createInstruction(OC_LD, LD_REGIND, r2, r1, 0, 0);
    emitWord(instr);
  }

  void Assembler::i_ld_regpom(int r1, int literal, int r2){
    cout << "ld [r" << r1 << "+" << literal << "], r" << r2 << "\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      cerr << "Greska: literal " << literal << " ne staje u 12-bitni offset\n";
      exit(1);
    } else{
      instr = createInstruction(OC_LD, LD_REGIND, r2, r1, 0, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_ld_regpom(int r1, const string& symbol, int r2){
    cout << "ld [r" << r1 << "+" << symbol << "], r" << r2 << "\n";
    cerr << "Greska: neodgovarajuci operand za LOAD instrukciju";
    exit(1);
  }

  void Assembler::i_st_immed(int reg, int literal){
    cout << "st r" << reg << ", $" << literal << "\n";
    cerr << "Greska: neodgovarajuci operand za STORE instrukciju";
    exit(1);
  }

  void Assembler::i_st_immed(int reg, const string& symbol){
    cout << "st r" << reg << ", $" << symbol << "\n";
    cerr << "Greska: neodgovarajuci operand za STORE instrukciju";
    exit(1);
  }

  void Assembler::i_st_memdir(int reg, int literal){
    cout << "st r" << reg << ", " << literal << "\n";
      uint32_t instr;
      if(literal > 2047 || literal < -2048){
      int patchOffset = locationCounter;
      instr = createInstruction(OC_ST, ST_IND, 0, PC, reg, 0);
      emitWord(instr);

      addLiteralToPool(literal, patchOffset);
    } else{
      instr = createInstruction(OC_ST, ST_DIR, 0, 0, reg, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_st_memdir(int reg, const string& symbol){
    cout << "st r" << reg << ", " << symbol << "\n";
    int patchOffset = locationCounter;
    uint32_t instr = createInstruction(OC_ST, ST_IND, PC, 0, reg, 0);
    emitWord(instr);

    addSymbolToPool(symbol, patchOffset, currentSection);
    if(!symbolTable[symbol].defined || !symbolTable.count(symbol)) addForwardReference(patchOffset, symbol, "ABS32");
  }

  void Assembler::i_st_regdir(int r1, int r2){
    cout << "st r" << r1 << ", r" << r2 << "\n";
    cerr << "Greska: neodgovarajuci operand za STORE instrukciju";
    exit(1);
  }

  void Assembler::i_st_regind(int r1, int r2){
    cout << "st r" << r1 << ", [r" << r2 << "]\n";
    uint32_t instr = createInstruction(OC_ST, ST_DIR, r2, 0, r1, 0);
    emitWord(instr);
  }

  void Assembler::i_st_regpom(int r1, int r2, int literal){
    cout << "st r" << r1 << ", [r" << r2 << "+" << literal << "]\n";
    uint32_t instr;
    if(literal > 2047 || literal < -2048){
      cerr << "Greska: literal " << literal << " ne staje u 12-bitni offset\n";
      exit(1);
    } else{
      instr = createInstruction(OC_ST, ST_DIR, r2, 0, r1, literal);
      emitWord(instr);
    }
  }

  void Assembler::i_st_regpom(int r1, int r2, const string& symbol){
    cout << "st r" << r1 << ", [r" << r2 << "+" << symbol << "]\n";
    cerr << "Greska: neodgovarajuci operand za STORE instrukciju";
    exit(1);
  } 

bool hasSExtension(const string& filename){
  size_t pos = filename.find(".");
  return (pos != string::npos && filename.substr(pos) == ".s");
}

bool hasObjExtension(const string& filename){
  size_t pos = filename.find(".");
  return (pos != string::npos && filename.substr(pos) == ".o");
}

  int main(int argc, char** argv){
    string inputFile;
    string outputFile = "program.o";

    if(argc == 4 && string(argv[1]) == "-o"){

      outputFile = argv[2];
      inputFile = argv[3];
    // if(!hasObjExtension(outputFile)){
    //   cerr << "Greska: fajl " << outputFile << " mora imati .o ekstenziju\n";
    //   exit(1);
    // }
    // if(!hasSExtension(inputFile)){
    //   cerr << "Greska: fajl " << inputFile << " mora imati .s ekstenziju\n";
    //   exit(1);
    // }
    } else if(argc == 2){
      inputFile = argv[1];
      // if(!hasSExtension(inputFile)){
      // cerr << "Greska: fajl " << inputFile << " mora imati .s ekstenziju\n";
      // exit(1);
    //}
    } else{
      cerr << "Greska: " << argv[0] << " argumenti nisu pravilno uneseni\n";
      return 1;
    }

    yyin = fopen(inputFile.c_str(), "r");
    if(!yyin){
      perror("Greska: nije moguce otvoriti fajl");
      return 1;
    }

    Assembler assembler;
    currentAssembler = &assembler;
    int res = yyparse();
    fclose(yyin);

    if(res == 0){
      cout << "Parsiranje uspesno zavrseno!\n";
      assembler.writeObjFile(outputFile);
      //assembler.printSectionContents();
      //assembler.printSymbolTable(); // bitno da se poziva posle funkcije writ4eObjFile - zbog funkcije za sortiranje
    } else{
      cerr << "Greska: parsiranje nije uspesno zavrseno\n";
    }
    return res;
  }

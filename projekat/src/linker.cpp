#include "../inc/linker.hpp"
#include <cstdio>
#include <iostream>
#include <iomanip>
#include <fstream>
#include "../inc/structs.hpp"
#include <sstream>
#include <string>

using namespace std;

Linker::Linker(){}

void Linker::readObjectFile(const string& filename){
  ifstream in(filename);
  if(!in.is_open()){
    cerr << "Greska: neuspesno otvoren fajl " << filename << "\n";
    exit(1);
  }
  State state = NONE;
  string currentSection;
  ObjectFile obj;
  string line;
  while(getline(in, line)){
    if(line.empty())continue;
    // if(line.find("----- HEADER") != string::npos){
    //   state = HEADER; continue;
    // }
    if(line.find("#.symtab" ) != string::npos){
      state = SYMBOLS;
      getline(in, line); continue;
    }
    if(line.find("#.rela." ) != string::npos){
      state = RELOCATIONS;
      currentSection = line.substr(7);
      getline(in, line); continue;
    }

    if(line.find("#.")!=string::npos){
      state = CONTENT;
      currentSection = line.substr(2);
      //currentSection = currentSection.substr(0, currentSection.find( " -----"));
      if(!obj.sections.count(currentSection)){
        Section sctn;
        sctn.name = currentSection;
        obj.sections[currentSection] = sctn;
        obj.sectionOrder.push_back(currentSection);

      }continue;
    }

    switch(state){
      // case HEADER:{
      //   break;
      // }
      case CONTENT:{
        stringstream ss(line);
        string word;
        while(ss >> word){
          uint32_t value = stoul(word, nullptr, 16);
          obj.sections[currentSection].content.push_back((value >> 24) & 0xFF);
          obj.sections[currentSection].content.push_back((value >> 16) & 0xFF);
          obj.sections[currentSection].content.push_back((value >> 8) & 0xFF);
          obj.sections[currentSection].content.push_back((value >> 0) & 0xFF);
        }
        break;
      }
      case SYMBOLS:{
        if(line.find("Num") != string::npos)break;
        stringstream ss(line);
        string valueStr, sizeStr, bind, type, name, ndx;
        int num;
        ss >> num >> valueStr >> sizeStr >> type >> bind >> ndx >> name;
        Symbol sym;
        sym.number = num;
        sym.value = stoi(valueStr, nullptr, 16);
        sym.size = stoi(sizeStr, nullptr, 16);
        sym.name = name;
        sym.type = type;
        sym.defined = (ndx != "UND");
        sym.extrn = (ndx == "UND");
        sym.sectionNdx = (ndx == "UND") ? 0 : stoi(ndx);
        sym.global = (bind == "GLOB");

        if(sym.type == "SCTN"){
          sym.section = sym.name;
        } else if(sym.defined){
          for(auto it = obj.symbols.begin(); it != obj.symbols.end(); ++it){
            string sname = it->first;
            Symbol& symbol = it->second;
            if(symbol.type == "SCTN" && symbol.number == sym.sectionNdx){
              sym.section = symbol.name;
              break;
            }
          }
        }
        obj.symbols[sym.name] = sym;
        obj.symbolOrder.push_back(sym.name);
        if(sym.defined && sym.type != "SCTN"){
          obj.sections[sym.section].symbolOffsets[sym.name] = sym.value;
        }
        break;
      }
      case RELOCATIONS:{
        istringstream iss(line);
        string type, symbol, offset, add;
        iss >> offset >> type >> symbol >> add;
        int off = stoul(offset, nullptr, 16);
        int addend = stoul(add, nullptr, 16);
        RelocationEntry re;
        re.offset = off;
        re.type = type;
        re.symbol = symbol;
        re.addend = addend;
        obj.sections[currentSection].relocations.push_back(re);        
        break;
      }
      default: break;
      
    }
  }
  objectFiles.push_back(obj);
}

  void Linker::mergeSections(){
   for(auto& obj : objectFiles){
      for(const auto& secName : obj.sectionOrder){
        const auto& secData = obj.sections.at(secName);
        if(sectionTable.find(secName) == sectionTable.end()){
          sectionTable[secName] = secData;
          sectionInsertionOrder.push_back(secName);
        }else {
          Section& sect = sectionTable[secName];
          uint32_t offset = sect.content.size();
          sect.content.insert(sect.content.end(), secData.content.begin(), secData.content.end());
          for(const auto& rel: secData.relocations){
            RelocationEntry newRel = rel;
            newRel.offset +=offset;
            sect.relocations.push_back(newRel);
          }
          for(auto it =obj.symbols.begin(); it!= obj.symbols.end(); ++it){
            Symbol& sym = it->second;
            if(sym.defined && sym.section == secName && sym.type == "NOTYP"){
              sym.value +=offset;
            }

          }
        }
      }
    }
  }

void Linker::placeSectionAddress(const string& sectionName, int address){
  auto it = sectionTable.find(sectionName);
  if(it == sectionTable.end()){
    cerr << "Greska: Sekcija " << sectionName << " ne postoji\n";
    exit(1);
  }
  int newStart = address;
  int newEnd = address + it->second.content.size();

  for(auto it = sectionTable.begin(); it != sectionTable.end(); ++it){
    string otherName = it->first;
    Section& otherSection = it->second;
    if(otherName == sectionName) continue;
    if(otherSection.startAddress == -1) continue;

    int otherStart = otherSection.startAddress;
    int otherEnd = otherStart + otherSection.content.size();
    if(!(newEnd <= otherStart || newStart >= otherEnd)){
      cerr << "Greska: sekcija " << sectionName << " se preklapa sa sekcijom "
      << otherName << "\n";
      exit(1);
    }
  }
  it->second.startAddress = address;
  if(newEnd > biggestAddress){
    biggestAddress = newEnd;
  }
}

void Linker::assignSectionAddresses(){
  int currentAddr = biggestAddress;
  for(const string& name: sectionInsertionOrder){
    Section& section = sectionTable[name];
    if(section.startAddress != -1){
      continue;
    } else {
      section.startAddress = currentAddr;
      currentAddr += section.content.size(); 
    }
  }
}

void Linker::writeHexOutput(const string& outputFile){
  ofstream out(outputFile);
  if(!out.is_open()){
    cerr << "Greska: nemoguce je otvoriti fajl " << outputFile << "\n";
    exit(1);
  }
  vector<Section> sortedSections;
  for(auto it = sectionTable.begin(); it != sectionTable.end(); ++it){
    if(!it->second.content.empty()){
      sortedSections.push_back(it->second);
    }
  }

  for(size_t i =0; i < sortedSections.size(); i++){
    for(size_t j = i +1; j < sortedSections.size(); j++){
      if(sortedSections[i].startAddress > sortedSections[j].startAddress){
        Section temp = sortedSections[i];
        sortedSections[i] = sortedSections[j];
        sortedSections[j] = temp;
      }
    }
  }
  for(const Section& sec : sortedSections){
    uint32_t currentAddr = sec.startAddress;
    for(size_t i =0; i < sec.content.size(); i++){
      if(i %8 == 0) {
        if(i !=0 ) out << "\n";
        out << hex << setw(8) << setfill('0') << currentAddr << ": ";
      }
      out << hex << setw(2) << setfill('0') << (uint32_t)(uint8_t)sec.content[i] << " ";
      ++currentAddr;
    }
    out << "\n";
  }
  out.close();
}

void Linker::printGlobalSymbolTable() const{
  cout << "----------------- TABELA SIMBOLA -----------------\n";
  cout << left << setw(5) << "R.broj"
  <<setw(15) << "Ime"
  <<setw(10) << "Ndx"
  <<setw(14) << "Vrednost"
  <<setw(8) << "Tip"
  <<setw(8) << "Definisan"
  <<setw(8) << "Bind"
  <<setw(8) << "Eksteran" << "\n";
  for(const auto& name: globalSymbolOrder) {
    const Symbol& sym = globalSymbolTable.at(name);
    cout << left << setw(5) << sym.number
  <<setw(15) << sym.name
  <<setw(10) << sym.sectionNdx
  << "0x" << setw(8) << setfill('0') << hex << uppercase <<sym.value << "    " << setfill(' ') <<dec
  <<setw(8) << sym.type
  <<setw(8) << (sym.defined ? "da" : "ne")
  <<setw(8) << (sym.global ? "da" : "ne")
  <<setw(8) << (sym.extrn ? "da" : "ne") << "\n";
  }

}

void Linker::mergeSymbolTables(){
  globalSymbolTable.clear();
  globalSymbolOrder.clear();
  int order = 0;

  Symbol undSym;
  undSym.number = order++;
  undSym.name = "UND";
  undSym.section = "UND";
  undSym.sectionNdx = 0;
  undSym.value = 0;
  undSym.type = "SCTN";
  undSym.defined = true;

  globalSymbolOrder.push_back("UND");
  globalSymbolTable["UND"] = undSym;

  for(const auto& name : sectionInsertionOrder){
    Symbol secSym;
    secSym.number = order++;
    secSym.name = name;
    secSym.section = name;
    secSym.sectionNdx = secSym.number;
    secSym.value = sectionTable[name].startAddress;
    secSym.type = "SCTN";
    secSym.defined = true;

    globalSymbolOrder.push_back(name);
    globalSymbolTable[name] = secSym;
  }

  for(auto& objFile : objectFiles){
    for(const string& symName :  objFile.symbolOrder){
      Symbol& sym = objFile.symbols[symName];
      if(sym.type == "SCTN" || sym.name == "UND") continue;
      if(globalSymbolTable.count(symName)){
        Symbol& globalSym = globalSymbolTable[symName];
        if(sym.defined){
          if(globalSym.defined) {
            cerr << "Greska: simbol " << symName << " je vec definisan\n";
            exit(1); 
          } else{
            globalSym.defined = true;
            globalSym.value = sym.value + sectionTable[sym.section].startAddress;
            globalSym.section = sym.section;
            globalSym.sectionNdx = globalSymbolTable[sym.section].number;
            globalSym.extrn = false;
          }
        }
        continue;
      }
      Symbol newSym = sym;
      newSym.name = symName;
      newSym.number = order++;
      newSym.sectionNdx = globalSymbolTable[sym.section].number;
      newSym.value += sectionTable[sym.section].startAddress;

      globalSymbolTable[symName] = newSym;
      globalSymbolOrder.push_back(symName);
      }
  }
  for(const auto& name : globalSymbolOrder) {
    const Symbol& sym = globalSymbolTable.at(name);
    if(!sym.defined){
      cerr << "Greska: simbol " << sym.name << " nije definisan\n";
      exit(1);
    }
  }

}

void Linker::resolveRelocations(){
  for(auto it = sectionTable.begin(); it != sectionTable.end(); ++it){
    Section& section = it->second;
    for(const auto& rel : section.relocations){
      if(globalSymbolTable.find(rel.symbol) == globalSymbolTable.end()){
        cerr << "Greska: simbol " << rel.symbol << " je nepoznat\n";
        exit(1);
      }
      uint32_t value = globalSymbolTable[rel.symbol].value;
      if(rel.type == "ABS32"){
        if(rel.offset +3 >= section.content.size()){
          cerr <<"Greska: offset je van granica sekcije " << section.name << "\n";
          exit(1);
        }
        section.content[rel.offset] = (value >>24)& 0xFF;
        section.content[rel.offset+1] = (value >>16)& 0xFF;
        section.content[rel.offset+2] = (value >>8)& 0xFF;
        section.content[rel.offset+3] = (value >>0)& 0xFF;
        //menjano za little-endian
        // section.content[rel.offset] = (value >>0)& 0xFF;
        // section.content[rel.offset+1] = (value >>8)& 0xFF;
        // section.content[rel.offset+2] = (value >>16)& 0xFF;
        // section.content[rel.offset+3] = (value >>24)& 0xFF;
      } else {
        cerr << "Greska: nepodrzan tip relokacije " << rel.type << 
        "\n";
        exit(1);
      }
    }
  }
}


void Linker::checkDefinedSymbols(){
  for(auto it = globalSymbolTable.begin(); it != globalSymbolTable.end(); ++it){
    if(!it->second.defined) {
      cerr << "Greska: simbol " << it->second.name << " nije definisan ni u jednom fajlu\n";
      exit(1);
    }
  }
}

int main(int argc, char* argv[]){
  Linker linker;
  bool hexOutput = false;
  string outputFile;
  vector<pair<string, int>> placementRequests;
  vector<string> objectFiles;

  for(int i=1; i< argc ; i++){
    string arg = argv[i];
    if(arg == "-hex"){
      if(hexOutput){
        cerr << "Greska: -hex moze biti naveden samo jednom\n";
        return 1;
      }
      hexOutput = true;
    } else if(arg.rfind("-place=", 0) == 0){
      size_t atPos = arg.find('@');
      if(atPos == string::npos){
        cerr << "Greska: neispravan format za -place, koristiti format -place=name@0xaddress\n";
        return 1;
      }
      string sectionName = arg.substr(7, atPos -7);
      string addrStr = arg.substr(atPos +1);
      if(sectionName.empty()){
        cerr << "Greska: neispravan format za -place, ime sekcije nije dato\n";
        return 1;
      }
      if(addrStr.empty()){
        cerr << "Greska: neispravan format za -place, adresa nije data\n";
        return 1;
      }
      try {
        unsigned long temp = stoul(addrStr, nullptr, 0);
        if(temp > UINT32_MAX){
          cerr << "Greska: Adresa je van opsega, mora biti 32b\n";
          return 1;
        }
        uint32_t addr = static_cast<uint32_t> (temp);
        placementRequests.emplace_back(sectionName, addr);
      } catch (const invalid_argument& e){
        cerr << "Greska: Adresa u -place nije validan broj\n";
        return 1;
      } catch (const out_of_range& e){
        cerr << "Greska: Adr4esa u -place je van opsega, mora biti maksimalno 32b\n";
        return 1;
      }
    } else if(arg == "-o"){
      if(i+1 >= argc){
        cerr << "Greska: Nedostaje ime izlaznog fajla nakon -o\n";
        return 1;
      }
      outputFile = argv[++i];
    } else {
      objectFiles.push_back(arg);
    }
  }
  if(!hexOutput){
    cerr << "Greska: Argument -hex je obavezan\n";
    return 1;
  }

  linker.link(outputFile, placementRequests, objectFiles);
  
  return 0;
}

bool hasHexExtension(const string& filename){
  size_t pos = filename.find(".");
  return (pos != string::npos && filename.substr(pos) == ".hex");
}

bool hasObjExtension(const string& filename){
  size_t pos = filename.find(".");
  return (pos != string::npos && filename.substr(pos) == ".o");
}

void Linker::link(const string& outputFile, vector<pair<string, int>>& placeReqs, vector<string>& objFiles){
  for(const string& file : objFiles){
    if(!hasObjExtension(file)){
      cerr << "Greska: fajl " << file << " mora imati .o ekstenziju\n";
      exit(1);
    }
    readObjectFile(file);
  }
  mergeSections();
  for(auto it = placeReqs.begin(); it != placeReqs.end(); ++it){
    string name = it->first;
    int addr = it->second;
    placeSectionAddress(name, addr);
  }
  assignSectionAddresses();
  mergeSymbolTables();
 // printGlobalSymbolTable();
  resolveRelocations();

  if(!hasHexExtension(outputFile)){
      cerr << "Greska: fajl " << outputFile << " mora imati .hex ekstenziju\n";
      exit(1);
    }
  writeHexOutput(outputFile);
}

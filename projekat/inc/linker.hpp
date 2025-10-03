#ifndef LINKER_HPP
#define LINKER_HPP

#include "structs.hpp"
#include <unordered_map>
#include <string>
using namespace std;

class Linker {
public:
  Linker();

private:
  vector<ObjectFile> objectFiles;
  unordered_map<string, Section> sectionTable;
  vector<string> sectionInsertionOrder;
  unordered_map<string, Symbol> globalSymbolTable;
  vector<string> globalSymbolOrder;
  unordered_map<const Section*, int> sectionOffsets;
  uint32_t biggestAddress = 0;
  unordered_map<int, string> sectionNumNames;

public:
  void readObjectFile(const string& filename);
  void mergeSections();
  void placeSectionAddress(const string& sectionName, int address);
  void assignSectionAddresses();

  void writeHexOutput(const string& outputFile);

  void printGlobalSymbolTable() const;
  void mergeSymbolTables();
  void resolveRelocations();

  void link(const string& outputFile, vector<pair<string, int>>& placeReqs, vector<string>& objFiles);
  void checkDefinedSymbols();

};

#endif
all: clean assembler linker emulator

parser.tab.hpp parser.tab.cpp: misc/parser.ypp
	bison -d misc/parser.ypp

lex.yy.c: misc/lexer.l parser.tab.hpp
	flex misc/lexer.l

assembler: lex.yy.c parser.tab.hpp parser.tab.cpp ./inc/structs.hpp
	g++ -g -o assembler lex.yy.c parser.tab.cpp ./src/assembler.cpp

linker: ./inc/structs.hpp
	g++ -g -o linker ./src/linker.cpp

emulator: ./inc/structs.hpp
	g++ -g -o emulator ./src/emulator.cpp

clean:
	rm -f parser.tab.hpp
	rm -f parser.tab.cpp
	rm -f lex.yy.c
	rm -f lexer.hpp
	rm -f assembler
	rm -f linker
	rm -f emulator

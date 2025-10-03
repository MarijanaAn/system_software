%{
  #include "parser.tab.hpp"
  #include <string.h>
%}

%option header-file="lexer.hpp"
%option noyywrap
%%

[ \t]+ {/*whitespaces*/}
\n {return EOL;}
#.* {return COMMENT;}

".global" {return GLOBAL;}
".extern" {return EXTERN;}
".section" {return SECTION;}
".word" {return WORD;}
".skip" {return SKIP;}
".end" {return END;}

"halt" {return HALT;}
"int" {return INT;}
"iret" {return IRET;}
"ret" {return RET;}

"call" {return CALL;}
"jmp" {return JMP;}
"beq" {return BEQ;}
"bne" {return BNE;}
"bgt" {return BGT;}

"push" {return PUSH;}
"pop" {return POP;}

"xchg" {return XCHG;}

"add" {return ADD;}
"sub" {return SUB;}
"mul" {return MUL;}
"div" {return DIV;}

"not" {return NOT;}
"and" {return AND;}
"or" {return OR;}
"xor" {return XOR;}

"shl" {return SHL;}
"shr" {return SHR;}

"ld" {return LD;}
"st" {return ST;}

"csrrd" {return CSRRD;}
"csrwr" {return CSRWR;}

"%sp" {yylval.reg = 14; return REG;}
"%pc" {yylval.reg = 15; return REG;}
"%r14" {yylval.reg = 14; return REG;}
"%r15" {yylval.reg = 15; return REG;}
"%r"([0-9]|1[0-3]) {yylval.reg = atoi(yytext+2); return REG;}
"%status" {yylval.reg = 16; return CSRREG;}
"%handler" {yylval.reg = 17; return CSRREG;}
"%cause" {yylval.reg = 18; return CSRREG;}

"(" {return LPAREN;}
")" {return RPAREN;}
"[" {return LBRACKET;}
"]" {return RBRACKET;}
"+" {return PLUS;}
"-" {return MINUS;}
"*" {return ASTERISK;}
"/" {return DIVIDE;}
"%" {return PERCENT;}
"$" {return DOLLAR;}
"," {return COMMA;}
":" {return COLON;}
";" {return SEMI;}

0b[0-1]+ {yylval.num = strtol(yytext, NULL, 2); return LITERAL;}
0[0-7]+ {yylval.num = strtol(yytext, NULL, 8); return LITERAL;}
0x[0-9a-fA-F]+ {yylval.num = strtol(yytext, NULL, 16); return LITERAL;}
[0-9]+ {yylval.num = atoi(yytext); return LITERAL;}
[a-zA-Z_][a-zA-Z0-9_]* {yylval.str = strdup(yytext); return SYMBOL;}


%%
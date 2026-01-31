%option noyywrap

%{
#include <stdio.h>
%}

%%

"if"|"else"|"while"        { printf("KW(%s)\n", yytext); }

[0-9]+                     { printf("NUMBER(%s)\n", yytext); }

[a-zA-Z_][a-zA-Z0-9_]*      { printf("IDENT(%s)\n", yytext); }

"="                        { printf("EQUALS\n"); }

[ \t\r\n]+                 { /* ignore spaces */ }

.                          { printf("CHAR(%s)\n", yytext); }

%%

int main() {
    yylex();
    return 0;
}


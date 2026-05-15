%{
#include <stdio.h>
#include <string.h>
#include "pogo_types.h"
#include "parser.tab.h" // Yacc tarafından üretilecek
%}

%option noyywrap
%option caseless

%%

[ \t\n\r]+      { /* Boşlukları ve satır sonlarını yoksay */ }

"cp"            { return TOK_CP; }
"hp"            { return TOK_HP; }
"age"           { return TOK_AGE; }
"year"          { return TOK_YEAR; }

"shiny"         { strcpy(yylval.sval, yytext); return TOK_BOOL; }
"shadow"        { strcpy(yylval.sval, yytext); return TOK_BOOL; }
"legendary"     { strcpy(yylval.sval, yytext); return TOK_BOOL; }
"mythical"      { strcpy(yylval.sval, yytext); return TOK_BOOL; }
"evolve"        { strcpy(yylval.sval, yytext); return TOK_BOOL; }

"&"             { return TOK_AND; }
","             { return TOK_OR; }
"!"             { return TOK_NOT; }
"("             { return '('; }
")"             { return ')'; }
"-"             { return '-'; }

[0-4]\*         { yylval.ival = yytext[0] - '0'; return TOK_IV_STAR; }

[0-9]+          { yylval.ival = atoi(yytext); return TOK_NUMBER; }

@[a-zA-Z0-9_]+  { strncpy(yylval.sval, yytext, 63); yylval.sval[63]='\0'; return TOK_MOVE; }
<[a-zA-Z0-9_]+  { strncpy(yylval.sval, yytext + 1, 63); yylval.sval[63]='\0'; return TOK_WEAK; }
>[a-zA-Z0-9_]+  { strncpy(yylval.sval, yytext + 1, 63); yylval.sval[63]='\0'; return TOK_STRONG; }

[a-zA-Z_]+      { strncpy(yylval.sval, yytext, 63); yylval.sval[63]='\0'; return TOK_STRING; }

.               { /* Diğer her şeyi şimdilik yoksay veya hata bas */ }

%%
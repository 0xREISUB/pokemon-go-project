%{
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "pogo_types.h"

int yylex(void);
void yyerror(const char *s);

FilterNode *ast_root = NULL;
%}

%union {
    int ival;
    char sval[64];
    FilterNode *node;
}

%token <ival> TOK_NUMBER TOK_IV_STAR
%token <sval> TOK_STRING TOK_MOVE TOK_WEAK TOK_STRONG TOK_BOOL
%token TOK_CP TOK_HP TOK_AGE TOK_YEAR
%token TOK_AND TOK_OR TOK_NOT

%type <node> query expr term range_condition string_condition

/* İşlem öncelikleri: Virgül (en düşük), Ve (Orta), Değil (En yüksek) */
%left TOK_OR
%left TOK_AND
%right TOK_NOT

%%

query:
    /* boş */   { ast_root = NULL; }
    | expr      { ast_root = $1; }
    | error     { ast_root = NULL; }
    ;

expr:
    expr TOK_OR expr    { $$ = create_logic_node(NODE_OR, $1, $3); }
    | expr TOK_AND expr { $$ = create_logic_node(NODE_AND, $1, $3); }
    | TOK_NOT expr      { $$ = create_logic_node(NODE_NOT, $2, NULL); }
    | '(' expr ')'      { $$ = $2; }
    | term              { $$ = $1; }
    ;

term:
    range_condition     { $$ = $1; }
    | string_condition  { $$ = $1; }
    | TOK_BOOL          { $$ = create_string_node(NODE_BOOL_FLAG, $1); }
    | TOK_IV_STAR       { $$ = create_int_node(NODE_IV_STAR, $1); }
    ;

range_condition:
    TOK_CP TOK_NUMBER '-' TOK_NUMBER { $$ = create_range_node(NODE_CP_RANGE, $2, $4); }
    | TOK_CP TOK_NUMBER '-'          { $$ = create_range_node(NODE_CP_RANGE, $2, INT_MAX); }
    | TOK_CP '-' TOK_NUMBER          { $$ = create_range_node(NODE_CP_RANGE, 0, $3); }
    | TOK_CP TOK_NUMBER              { $$ = create_range_node(NODE_CP_RANGE, $2, $2); }

    | TOK_HP TOK_NUMBER '-' TOK_NUMBER { $$ = create_range_node(NODE_HP_RANGE, $2, $4); }
    | TOK_HP TOK_NUMBER '-'          { $$ = create_range_node(NODE_HP_RANGE, $2, INT_MAX); }
    | TOK_HP '-' TOK_NUMBER          { $$ = create_range_node(NODE_HP_RANGE, 0, $3); }
    | TOK_HP TOK_NUMBER              { $$ = create_range_node(NODE_HP_RANGE, $2, $2); }

    | TOK_AGE TOK_NUMBER '-' TOK_NUMBER { $$ = create_range_node(NODE_AGE_RANGE, $2, $4); }
    | TOK_AGE TOK_NUMBER '-'         { $$ = create_range_node(NODE_AGE_RANGE, $2, INT_MAX); }
    | TOK_AGE '-' TOK_NUMBER         { $$ = create_range_node(NODE_AGE_RANGE, 0, $3); }
    | TOK_AGE TOK_NUMBER             { $$ = create_range_node(NODE_AGE_RANGE, $2, $2); }

    | TOK_YEAR TOK_NUMBER '-' TOK_NUMBER { $$ = create_range_node(NODE_YEAR_RANGE, $2, $4); }
    | TOK_YEAR TOK_NUMBER '-'        { $$ = create_range_node(NODE_YEAR_RANGE, $2, INT_MAX); }
    | TOK_YEAR '-' TOK_NUMBER        { $$ = create_range_node(NODE_YEAR_RANGE, 0, $3); }
    | TOK_YEAR TOK_NUMBER            { $$ = create_range_node(NODE_YEAR_RANGE, $2, $2); }

    | TOK_NUMBER '-' TOK_NUMBER      { $$ = create_range_node(NODE_ID_RANGE, $1, $3); }
    | TOK_NUMBER '-'                 { $$ = create_range_node(NODE_ID_RANGE, $1, INT_MAX); }
    | '-' TOK_NUMBER                 { $$ = create_range_node(NODE_ID_RANGE, 0, $2); }
    | TOK_NUMBER                     { $$ = create_range_node(NODE_ID_RANGE, $1, $1); }
    ;

string_condition:
    TOK_STRING      { $$ = create_string_node(NODE_STRING_MATCH, $1); }
    | TOK_MOVE      { $$ = create_string_node(NODE_STRING_MATCH, $1); }
    | TOK_WEAK      { $$ = create_string_node(NODE_WEAK_TO, $1); }
    | TOK_STRONG    { $$ = create_string_node(NODE_STRONG_AGAINST, $1); }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parser Hatası: %s\n", s);
}
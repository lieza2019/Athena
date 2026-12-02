/*
  -----------
  (2026/9/14)
  a as poly;
  n as int := ++a;
  a : int := UNKNOWN_VALUE
  -----------
  #(2026/9/14)
  #substitution imposing is missing for the case of MNC_NEG,
  # MNC_PREDECR/MNC_PSTDECR, MNC_PREINCR/MNC_PSTINCR in ty_infer() @tychk.c
  #substitution hasn't applied current type-environment, to record latest
  # type for each type-variable.
  #Only the type-variables belonging to functions, should be generalized,
  # and instantiated also, in tychk.c
  -----------
  #(2026/9/21)
  #n as int;
  #a as int := ++n;
  #Assertion failed: ((pini->mnemonic == MNC_RVALUE) || (pini->mnemonic == MNC_CONST)), function show_var_decl, file misc.c, line 135.
  #Abort trap: 6
  -----------
  (2026/9/22)
  a as int;
  b as int := ++c;
  (2, 16): symbol c has no definition.
  Assertion failed: (EXAM_RVALUE_EXPR( pexpr )), function ty_infer, file tychk.c, line 859.
  Abort trap: 6
  -----------
  (2026/9/22)
  #a as string = 1;
  #symbol a isnt declared.
  #* n as int := "hello world.";
  #* TK_STR_LITERAL: hello world.
  #* (1, 2): type constraint mismatched on assignment from incompatible type.
  #* symbol a isnt declared.
  -----------
  (2026/9/23)
  allocation for the memory-area of ident, is different for each creation with SAME-NAME, calling in ty_infer().
  -----------
  (2026/9/27)
  error-msg emission with SIMPLE printf has no arguments for error described in TYCHK_RESULT_DESC, s.t.
   ptychk_res->reason = TYCON_ASGN_TYPEMISMATCH;
   ptychk_res->err_lv = COMP_ERROR_FATAL;
   ptychk_res->pexpr = pexp_inf;
   ptychk_res->errmsg = NULL;
   pexp_inf = NULL;
  -----------
  (2026/9/27)
  What's the meaning of TYPE_CONS.type.pstuck? Eliminate it if its not needed.
  -----------
  (2026/9/27)
  #cleaning up the redundant / obsolete code fragments in the files as fellows,
  -#Makefile   -#ath_expr.h -#ath_misc.h  -#ath_symtbl.h -#decl.c   -#lisp.c     -#misc.c     -#par_stmt.c  -#stmt.c   -#type.c
  -#ath_decl.h -#ath_lex.l  -#ath_parse.y -#ath_type.h   -#err.c    -#main.c     -#par_decl.c -#par_tychk.c -#symtbl.c
  -#ath_err.h  -#ath_mem.h  -#ath_stmt.h  -#athena.h     -#expr.c   -#mem.c      -#par_expr.c  -#tychk.c     runarg.txt
  -----------
  (2026/10/10)
  #proc int foo ( n as int ) {
  #  an as string;
  #  a as int;
  #assertion "statements.plast == (yyvsp[-1].pstmt_last)" failed: file "ath_parse.y", line 223, function "yyparse"
  -----------
  (2026/10/10)
  #proc int foo ( n as int ) {
  #  m as int;
  #  a as string;
  #assertion "statements.plast == (yyvsp[-1].pstmt_last)" failed: file "ath_parse.y", line 262, function "yyparse"
  #Abort trap                 (core dumped) ./athena
  #proc int foo() {
  #  m as int;
  #  n as int;
  #  a as string := "hello world.";
  #TK_STR_LITERAL: hello world.
  #}
  #a : string := "hello world.":string
  -----------
  (2026/10/10)
  #proc int baz( ) {
  #  a as string := "hello world.";;
  #TK_STR_LITERAL: hello world.
  #a : string := "hello world.":string
  #[a_goto@:athena]$
  -----------
  (2026/10/25)
  #proc int foo ( n as int ) {
  #  m as int;
  #}
  #proc string foo ( m as int ) {
  #(4, 20): symbol m redefinition previous at (2, 4).
  #  l as int;
  #}
  -----------
  (2026/10/25)
  (7, 4): symbol n redefinition previous at (6, 4).
  (4, 5): symbol foo redefinition previous at (1, 5).
  -----------
  o 1st: parsing & type-infer over variable-declarations.
  decl_var_attrib() called at var_decl: in ath_parse.y
  -> int_var_attrib()/string_var_attrib():creating VAR_ATTRIB_PTR for variable-declaration
  -> vardecl2_stmt called at statement: in ath_parse.y
  -> stmt_decl_var() -> decl_var(), and then reg_symbol() is called here. では、一体いつ、Symbol-tableに登録しているのか.
  o 2nd: type-infer over expressions, in statements.
  o 3rd: type-infer over RETURN statements.
  o 4th: Refactoring to arrange them up all.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include "athena.h"

extern int yyparse( void );
extern FILE *yyin;

#if 0
int main ( void ) {
  int r = 0;
  FILE *fp_src = stdin;
  
  if( ! enter_scope() ) {
    SRC_POS_C pos = { -1, -1 };
    ath_abort( pos, ABORT_CANNOT_CREAT_SCOPE );
  }
  yyin = fp_src;  
  r = yyparse();  
  {
    const char var_print[] = "a";
    SYM_ENTITY_PTR psym = NULL;
    psym = find_symbol( var_print );
    if( psym ) {
      char sbuf[8 * 1024] = "";
      show_var_decl( sbuf, psym->u.decl.u.variable.pvar );
      printf( "%s\n", sbuf );
    } else
      printf( "symbol a isnt declared.\n " );
  }
  return r;
}
#else
struct {
  char *psrc_fname;
} ath_cmdopts;
static int get_cmdopts ( int argc, char **argv ) {
  int nopts = 0;
  int i;
  assert( argc > 0 );
  assert( argv );
  
  for( i = 1; i < argc; i++ ) {
    if(strlen( argv[i] ) == 2) {
      if( (strncmp( argv[i], "-f", 2 ) == 0) && (argc >= (i + 1)) ) {
	ath_cmdopts.psrc_fname = argv[i + 1];
	nopts++;
      }
    }
  }
  return nopts;
}

static void ath_bannar( void ) {
  printf( "athena " );
  printf( "-f SRC_FILENAME " );
  printf( "\n" );
}

#define ATH_ERR_INVALID_CMDOPTS -1
#define ATH_ERR_CANNOT_OPEN_SRCFILE -2

int main ( int argc, char **argv ) {
  int r = 0;
  FILE *fp_src = NULL;
  
  if( get_cmdopts( argc, argv ) < 1 ) {
    ath_bannar();
    r = ATH_ERR_INVALID_CMDOPTS;
  } else {
    if( ath_cmdopts.psrc_fname ) {
      fp_src = fopen( ath_cmdopts.psrc_fname, "r" );
      if( !fp_src ) {
	printf( "cannot open source file: %s\n", ath_cmdopts.psrc_fname );
	r = ATH_ERR_CANNOT_OPEN_SRCFILE;
      }
    } else
      fp_src = stdin;
  }
  if( r != 0 )
    return r;
  
  if( ! enter_scope() ) {
    SRC_POS_C pos = { -1, -1 };
    ath_abort( pos, ABORT_CANNOT_CREAT_SCOPE );
  }
  yyin = fp_src;
  r = yyparse();  
  {
    const char var_print[] = "a";
    SYM_ENTITY_PTR psym = NULL;
    psym = find_symbol( var_print );
    if( psym ) {
      char sbuf[8 * 1024] = "";
      show_var_decl( sbuf, psym->u.decl.u.variable.pvar );
      printf( "%s\n", sbuf );
    } else
      printf( "symbol a isnt declared.\n " );
  }
  return r;
}
#endif

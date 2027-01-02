%{
  int yylex();
  int yyerror ( const char *s );
%}
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "athena.h"

#define YYDEBUG 1
%}
%union {
  char tk_chr;
  int nat;
  char *str;
  TYPE_CONS_PTR pty_obj;
  TYPE_CONS_PTR pty_list_elem;
  EXPR_CONS_PTR pvar_init;
  VAR_ATTRIB_PTR pvar_attr;
  PROC_ATTRIB_PTR pproc_attr;
  STATEMENT_PTR pstmt_last;
  DECLARATION_PTR pdecl_last;
}
%token <tk_chr> TK_SMCL
%token TK_COMMA
%token TK_DQUOT
%token TK_LBRA TK_RBRA
%token TK_LPAR TK_RPAR
%token TK_LSQBL TK_RSQBL
%token TK_ASGN
%token TK_STAR
%token TK_SLASH
%token TK_DECR TK_PREDECR TK_PSTDECR
%token TK_MINUS
%token TK_INCR TK_PREINCR TK_PSTINCR
%token TK_CROSS
%token TK_KEYWORD_AS
%token TK_KEYWORD_INT
%token TK_KEYWORD_POLY
%token TK_KEYWORD_PROC
%token TK_KEYWORD_RETURN
%token TK_KEYWORD_STRING
%token <nat> TK_INT_LITERAL
%token <str> TK_IDENT
%token <str> TK_STR_LITERAL

%right TK_ASGN
%left TK_CROSS TK_MINUS
%left TK_STAR TK_SLASH
%right TK_DECR TK_INCR

%type <pty_obj> obj_type
%type <pty_list_elem> list_elem_type
%type <pvar_init> expression unary_expr primary_expr binary_expr
%type <pvar_init> const_int const_str
%type <pvar_init> const_list list_init_elems list_init_elems_tail
 /* %type <pvar_attr> var_decl var_decl_list proc_args */
%type <pvar_attr> var_decl var_decl_list proc_arg proc_args
%type <pstmt_last> statement statements
%type <pproc_attr> proc_face proc_decl
%type <pdecl_last> declaration declarations

%start declarations
%%
declarations : declarations declaration {
  assert( $1 );
  assert( $2 );
  assert( declarations.phead );
  assert( declarations.plast == $1 );
  (declarations.plast)->pnext = $2;
  $2->pnext = NULL;
  declarations.plast = $2;
  $$ = declarations.plast;
 }
| declaration {
  assert( $1 );
  if( ! declarations.phead ) {
    assert( ! declarations.plast );
    declarations.phead = $1;
    declarations.plast = $1;
  }
  $1->pnext = NULL;
  $$ = $1;
 };
declaration : proc_decl {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  SYMTBL_ENTRY_PTR psym = NULL;
  PROC_ATTRIB_PTR pproc_attr = $1;
  assert( $1 );
  psym = new_memarea( sizeof(SYMTBL_ENTRY) );
  if( psym ) {
    psym->ident = pproc_attr->ident;
    psym->entity.kind = SYM_DECL;
    psym->entity.u.decl.pos = pos;
    psym->entity.u.decl.ident = pproc_attr->ident;
    psym->entity.u.decl.kind = DECL_PROC;
    psym->entity.u.decl.u.procedure.pproc = pproc_attr;
    psym->passoc = NULL;
    psym->pnext = NULL;
    {
      SYMTBL_ENTRY_PTR ps = NULL;
      ps = reg_symbol( psym );
      assert( ps );
      assert( strcmp( ps->ident, pproc_attr->ident ) == 0 );
      if( ps == psym ) {
	TYPE_CONS_PTR pty_inf = NULL;
	assert( ps->ident == pproc_attr->ident );
	assert( ps->entity.kind == SYM_DECL );
	assert( ps->entity.u.decl.kind == DECL_PROC );
	assert( CMP_SRCPOS( ps->entity.u.decl.pos, pos ) );
	assert( ps->entity.u.decl.u.procedure.pproc );
#if 0 // *****
	pty_inf = tyinf_decl_proc( ps->entity.u.decl.u.procedure.pproc, (ps->entity.u.decl.u.procedure.pproc)->pos );
#else
	pty_inf = tychk_decl_proc( ps->entity.u.decl.u.procedure.pproc, pos );
#endif
	(ps->entity.u.decl.u.procedure.pproc)->ptype = pty_inf;
      } else {
	err_redef( &ps->entity.u.decl, pproc_attr->pos );
	// and release unused psym, here.
      }
      $$ = &ps->entity.u.decl; // *pdecl = &ps->entity.u.decl;
    }
  } else
    ath_abort( pos, ABORT_MEMLACK );
 };

proc_decl : proc_face statements TK_RBRA {
  /* e.g. proc int foo ( n as int, s as string, b as bool ) { statements } */
  /* staffs as follows, may have no-value. in such cases,
     the DEFAULT value designated for each, would be applied.
     obj_type
     proc_args
     statements
  */
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  PROC_ATTRIB_PTR pproc_attr = $1;
  assert( $1 );
  if( statements.phead ) {
    assert( statements.plast );
    assert( ! (statements.plast)->psucc );
#if 0 // *****
    pproc->pstmts = statements.phead;
#else
    pproc_attr->stmts.phead = statements.phead;
    pproc_attr->stmts.plast = statements.plast;
#endif
    statements.phead = NULL;
    statements.plast = NULL;
  }
  leave_scope();
  $$ = pproc_attr;
};
proc_face : proc_decl_begin obj_type TK_IDENT TK_LPAR proc_args TK_RPAR TK_LBRA {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  PROC_ATTRIB_PTR pproc_attr = NULL;
  assert( $2 );
  assert( $3 );
  assert( $5 );
  pproc_attr = decl_proc( $3, $2, $5, pos );
  $$ = pproc_attr;
 }
| proc_decl_begin obj_type TK_IDENT TK_LPAR TK_RPAR TK_LBRA {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  PROC_ATTRIB_PTR pproc_attr = NULL;
  assert( $2 );
  assert( $3 );
  pproc_attr = decl_proc( $3, $2, NULL, pos );
  $$ = pproc_attr;
 }
| proc_decl_begin TK_IDENT TK_LPAR proc_args TK_RPAR TK_LBRA {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  PROC_ATTRIB_PTR pproc_attr = NULL;
  assert( $2 );
  assert( $4 );
  pproc_attr = decl_proc( $2, NULL, $4, pos );
  $$ = pproc_attr;
 }
| proc_decl_begin TK_IDENT TK_LPAR TK_RPAR TK_LBRA {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  PROC_ATTRIB_PTR pproc_attr = NULL;
  assert( $2 );
  pproc_attr = decl_proc( $2, NULL, NULL, pos );
  $$ = pproc_attr;
 };
proc_decl_begin : TK_KEYWORD_PROC {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  if( ! enter_scope() ) {
    ath_abort( pos, ABORT_CANNOT_CREAT_SCOPE );
  }
 };

/*
proc_args : proc_args TK_COMMA var_decl {
  SRC_POS_C pos = { @3.first_line, @3.first_column };
  assert( $1 );
  assert( $3 );
  assert( ! $3->opts.proc_args.parg_next );
  if( $3->opts.var_decl.with_init )
    err_print( pos, "procedure arguments are not allowed to have any initialization.\n" );
  $3->opts.proc_args.parg_next = NULL;
  if( $1->opts.proc_args.parg_head )
    $3->opts.proc_args.parg_head = $1->opts.proc_args.parg_head;
  else
    $3->opts.proc_args.parg_head = $1;
  $1->opts.proc_args.parg_next = $3;
  $$ = $3;
 }
| var_decl {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  if( $1->opts.var_decl.with_init )
    err_print( pos, "procedure arguments are not allowed to have any initialization.\n" );
  $1->opts.proc_args.parg_head = NULL;
  $1->opts.proc_args.parg_next = NULL;
  $$ = $1;
 };
*/
proc_args : proc_args TK_COMMA proc_arg {
  SRC_POS_C pos = { @3.first_line, @3.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  assert( ! $3->opts.proc_args.parg_next );
  if( $3->opts.var_decl.with_init )
    err_print( pos, "procedure arguments are not allowed to have any initialization.\n" );
#endif
  $3->opts.proc_args.parg_next = NULL;
#if 0 // *****
  if( $1->opts.proc_args.parg_head )
    $3->opts.proc_args.parg_head = $1->opts.proc_args.parg_head;
  else
    $3->opts.proc_args.parg_head = $1;
#else
  assert( $1->opts.proc_args.parg_head );
  $3->opts.proc_args.parg_head = $1->opts.proc_args.parg_head;
#endif
  $1->opts.proc_args.parg_next = $3;
  $$ = $3;
 }
| proc_arg {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
#if 0 // *****
  $1->opts.proc_args.parg_head = NULL;
#else
  $1->opts.proc_args.parg_head = $1;
#endif
  $1->opts.proc_args.parg_next = NULL;
  $$ = $1;
 };
proc_arg : var_decl {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  if( $1->opts.var_decl.with_init )
    err_print( pos, COMP_ERROR_FATAL, "procedure arguments are not allowed to have any initialization.\n" );
  $$ = $1;
 };

statements : statements statement {
  assert( statements.plast == $1 );
  if( statements.phead ) {
    assert( statements.plast );
    assert( ! (statements.plast)->psucc );
    (statements.plast)->psucc = $2;
  } else {
    assert( ! statements.plast );
    statements.phead = $2;
  }
  if( $2 ) {
    statements.plast = $2;
    $2->psucc = NULL;
  }
  $$ = statements.plast;
 }
| statement {
  if( $1 ) {
    if( ! statements.phead ) {
      assert( ! statements.plast );
      statements.phead = $1;
    } else {
      assert( statements.plast );
      assert( ! (statements.plast)->psucc );
    }
    statements.plast = $1;
    $1->psucc = NULL;
  }
  $$ = statements.plast;
 };
statement : var_decl TK_SMCL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  STATEMENT_PTR pstmt = NULL;
  assert( $1 );
  pstmt = vardecl2_stmt( $1, pos );
  assert( pstmt );
  $$ = pstmt;
 }
| expression TK_SMCL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  STATEMENT_PTR pstmt = NULL;
  assert( $1 );
#if 0 // *****
  pstmt = expr2_stmt( $1, pos );
#else
  TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
  TYPE_SUBST_PTR psubst = NULL;
  TYPE_ENV_PTR penv = NULL;
  EXPR_CONS_PTR pe_inf = NULL;
  if( statements.plast ) {
    assert( statements.phead );
    penv = (statements.plast)->penv;
  } else {
    assert( ! statements.phead );
    penv = alloc_type_env( pos );
    if( !penv )
      ath_abort( pos, ABORT_MEMLACK );
  }
  assert( penv );
  pe_inf = tychk_expr( &tychk_res, &psubst, &penv, $1, pos );
  assert( psubst );
  assert( penv );
  assert( pe_inf );
  pstmt = expr2_stmt( pe_inf, pos );
#endif
  assert( pstmt );
  $$ = pstmt;
 }
| TK_KEYWORD_RETURN expression TK_SMCL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  STATEMENT_PTR pstmt = NULL;
  assert( $2 );
#if 0 // *****
  pstmt = stmt_return( $2, pos );
#else
  TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
  TYPE_SUBST_PTR psubst = NULL;
  TYPE_ENV_PTR penv = NULL;
  EXPR_CONS_PTR pe_inf = NULL;
  if( statements.plast ) {
    assert( statements.phead );
    penv = (statements.plast)->penv;
  } else {
    assert( ! statements.phead );
    penv = alloc_type_env( pos );
    if( !penv )
      ath_abort( pos, ABORT_MEMLACK );
  }
  assert( penv );
  pe_inf = tychk_expr( &tychk_res, &psubst, &penv, $2, pos );
  assert( psubst );
  assert( penv );
  assert( pe_inf );
  pstmt = stmt_return( pe_inf, pos );
#endif
  assert( pstmt );
  $$ = pstmt;
 }
| TK_SMCL {
  $$ = NULL;
 };

var_decl : TK_IDENT TK_KEYWORD_AS obj_type {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  VAR_ATTRIB_PTR pattr = NULL;
  assert( $3 );
  pattr = alloc_var_attr( pos );
  if( pattr ) {
    pattr->opts.var_decl.with_init = FALSE;
    decl_var_attrib( pattr, $1, $3->type.ty, NULL, NULL, pos );
  } else
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pattr;
 }
| TK_IDENT TK_KEYWORD_AS obj_type TK_ASGN expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  VAR_ATTRIB_PTR pattr = NULL;
  assert( $3 );
  assert( $5 );
  pattr = alloc_var_attr( pos );
  if( pattr ) {
    pattr->opts.var_decl.with_init = TRUE;
    decl_var_attrib( pattr, $1, $3->type.ty, NULL, $5, pos );
  } else
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pattr;
 }
| var_decl_list {
  $$ = $1;
 };

var_decl_list : TK_IDENT TK_KEYWORD_AS list_elem_type {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  VAR_ATTRIB_PTR pattr = NULL;
  pattr = alloc_var_attr( pos );
  if( pattr )
    decl_var_attrib( pattr, $1, TY_LIST, $3, NULL, pos );
  else
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pattr;
 }
| TK_IDENT TK_KEYWORD_AS list_elem_type TK_ASGN expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  VAR_ATTRIB_PTR pattr = NULL;
  pattr = alloc_var_attr( pos );
  if( pattr ) {
    decl_var_attrib( pattr, $1, TY_LIST, $3, $5, pos );
  } else
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pattr;
 };
list_elem_type : TK_LSQBL TK_RSQBL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = var_list_type( NULL, TY_POLY, pos );
 }
| TK_LSQBL TK_KEYWORD_POLY TK_RSQBL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = var_list_type( NULL, TY_POLY, pos );
 }
| TK_LSQBL TK_KEYWORD_INT TK_RSQBL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = var_list_type( NULL, TY_INT, pos );
 }
| TK_LSQBL TK_KEYWORD_STRING TK_RSQBL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = var_list_type( NULL, TY_STRING, pos );
 }
| TK_LSQBL list_elem_type TK_RSQBL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = var_list_type( $2, TY_LIST, pos );
 };

obj_type : TK_KEYWORD_POLY {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  TYPE_CONS_PTR pty_poly = NULL;
  pty_poly = alloc_type_cons( pos );
  if( pty_poly ) {
    pty_poly->type.ty = TY_POLY;
    $$ = pty_poly;
  } else
    ath_abort( pos, ABORT_MEMLACK );
 }
| TK_KEYWORD_INT {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  TYPE_CONS_PTR pty_int = NULL;
  pty_int = alloc_type_cons( pos );
  if( pty_int ) {
    pty_int->type.ty = TY_INT;
    $$ = pty_int;
  } else
    ath_abort( pos, ABORT_MEMLACK );
 }
| TK_KEYWORD_STRING {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  TYPE_CONS_PTR pty_string = NULL;
  pty_string = alloc_type_cons( pos );
  if( pty_string ) {
    pty_string->type.ty = TY_STRING;
    $$ = pty_string;
  } else
    ath_abort( pos, ABORT_MEMLACK );
 };

expression : binary_expr {
  $$ = $1;
 }
| unary_expr {
  $$ = $1;
 }
| primary_expr {
  $$ = $1;
 };

binary_expr : expression TK_STAR expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  $$ = rval_binary_expr( $1, $3, TK_STAR, pos );
#else
  $$ = cons_binary_expr( $1, $3, TK_STAR, pos );
#endif
 }
| expression TK_SLASH expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  $$ = rval_binary_expr( $1, $3, TK_SLASH, pos );
#else
  $$ = cons_binary_expr( $1, $3, TK_SLASH, pos );
#endif
 }
| expression TK_CROSS expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  $$ = rval_binary_expr( $1, $3, TK_CROSS, pos );
#else
  $$ = cons_binary_expr( $1, $3, TK_CROSS, pos );
#endif
 }
| expression TK_MINUS expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  $$ = rval_binary_expr( $1, $3, TK_MINUS, pos );
#else
  $$ = cons_binary_expr( $1, $3, TK_MINUS, pos );
#endif
}
| expression TK_ASGN expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
  assert( $3 );
#if 0 // *****
  $$ = rval_binary_expr( $1, $3, TK_ASGN, pos );
#else
  $$ = cons_binary_expr( $1, $3, TK_ASGN, pos );
#endif
 }

unary_expr : TK_MINUS expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $2 );
#if 0 // *****
  $$ = rval_unary_expr( $2, TK_MINUS, pos );
#else
  $$ = cons_unary_expr( $2, TK_MINUS, pos );
#endif
 }
| TK_DECR expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $2 );
#if 0 // *****
  $$ = rval_unary_expr( $2, TK_PREDECR, pos );
#else
  $$ = cons_unary_expr( $2, TK_PREDECR, pos );
#endif
 }
| expression TK_DECR {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
#if 0 // *****
  $$ = rval_unary_expr( $1, TK_PSTDECR, pos );
#else
  $$ = cons_unary_expr( $1, TK_PSTDECR, pos );
#endif
 }
| TK_INCR expression {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $2 );
#if 0 // *****
  $$ = rval_unary_expr( $2, TK_PREINCR, pos );
#else
  $$ = cons_unary_expr( $2, TK_PREINCR, pos );
#endif
 }
| expression TK_INCR {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
#if 0 // *****
  $$ = rval_unary_expr( $1, TK_PSTINCR, pos );
#else
  $$ = cons_unary_expr( $1, TK_PSTINCR, pos );
#endif
 };

primary_expr : TK_IDENT {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $1 );
#if 0 // *****
  $$ = rval_primary_expr( $1, pos );
#else
  EXPR_CONS_PTR pe_pri = NULL;
  const char *ident = $1;
  assert( ident );
  pe_pri = alloc_expr_cons( pos );
  if( pe_pri ) {
    DECLARATION_PTR pdecl = NULL;
    VAR_ATTRIB_PTR pvar = NULL;
    SYM_ENTITY_PTR psym = NULL;
    pe_pri->pos = pos;
    pe_pri->mnemonic = MNC_RVALUE;
    psym = find_symbol( ident );
    while( psym ) {
      if( psym->kind == SYM_DECL ) {
	pdecl = &psym->u.decl;
	assert( pdecl->ident );
	assert( strcmp( pdecl->ident, ident ) == 0 );
	switch( pdecl->kind ) {
	case DECL_PROC:
	  break;
	case DECL_VAR:
	  assert( pdecl->u.variable.pvar );
	  pvar = pdecl->u.variable.pvar;
	  assert( pvar->ident );
	  assert( strcmp( pvar->ident, pdecl->ident ) == 0 );
	  break;
	case END_OF_DECL_KIND:
	  /* fall thru. */
	default:
	  assert( FALSE );
	}
	break;
      }
      psym = find_symbol_again( psym, ident );
    }
    if( !pvar ) {
      assert( !psym );
      err_nodef( ident, pos );
      pvar = alloc_var_attr( pos );
      if( pvar ) {
	DECLARATION_PTR pd_var = NULL;
	pvar->opts.var_decl.with_init = FALSE;
	decl_var_attrib( pvar, ident, TY_POLY, NULL, NULL, pos );
	assert( pvar );	
	assert( pvar->ptype );
	pdecl = decl_var( &pd_var, pvar, pos );
	assert( pd_var );
	assert( pdecl );
	if( pdecl != pd_var )
	  err_print( pos, COMP_ERROR_INTERNAL,
		     "undefined symbol found in symbol-table with same name: %s.\n", ident );
      } else
	ath_abort( pos, ABORT_MEMLACK );
    }
    assert( pvar );
    pe_pri->kids.body.refaddr.pvar = pvar;
    $$ = pe_pri;
  } else
    ath_abort( pos, ABORT_MEMLACK );
#endif
 }
| const_int {
  $$ = $1;
 }
| const_str {
  $$ = $1;
 }
| const_list {
  $$ = $1;
 };

const_int : TK_INT_LITERAL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };  
  EXPR_CONS_PTR pval_int = NULL;
  pval_int = alloc_expr_cons( pos );
  if( pval_int ) {
    TYPE_CONS_PTR pty_int = NULL;
    pval_int->pos = pos;
    pval_int->mnemonic = MNC_CONST;
    pval_int->kids.body.literal.integer.n = $1;
    pty_int = alloc_type_cons( pos );
    if( pty_int ) {
      pty_int->pos = pos;
      pty_int->type.ty = TY_INT;
    } else
      goto failed_memalloc_const_int;
    pval_int->ptype = pty_int;
  } else
  failed_memalloc_const_int:
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pval_int;
 };

const_str : TK_STR_LITERAL {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  EXPR_CONS_PTR pval_string = NULL;
  pval_string = alloc_expr_cons( pos );
  if( pval_string ) {
    TYPE_CONS_PTR pty_str = NULL;
    pval_string->pos = pos;
    pval_string->mnemonic = MNC_CONST;
    pval_string->kids.body.literal.string.s = find_literal( $1, pos );
    assert( pval_string->kids.body.literal.string.s );
    pty_str = alloc_type_cons( pos );
    if( pty_str ) {
      pty_str->pos = pos;
      pty_str->type.ty = TY_STRING;
    } else
      goto failed_memalloc_const_str;
    pval_string->ptype = pty_str;
  } else
  failed_memalloc_const_str:
    ath_abort( pos, ABORT_MEMLACK );
  $$ = pval_string;
 };

const_list : TK_LSQBL list_init_elems {
  $$ = $2;
 }
| TK_RSQBL {
  $$ = NULL;
 }

list_init_elems : TK_INT_LITERAL list_init_elems_tail {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = value_list_elem( TY_INT, &$1, $2, pos );
 }
| TK_STR_LITERAL list_init_elems_tail {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = value_list_elem( TY_STRING, $1, $2, pos );
 }
| TK_LSQBL TK_RSQBL list_init_elems_tail {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  $$ = value_list_elem( TY_LIST, NULL, $3, pos );
 }
| TK_LSQBL list_init_elems list_init_elems_tail {
  SRC_POS_C pos = { @1.first_line, @1.first_column };
  assert( $2 );
  assert( ($2)->ptype );
  assert( (($2)->ptype)->type.ty == TY_LIST );
  $$ = value_list_elem( TY_LIST, $2, $3, pos );
 };
list_init_elems_tail : TK_COMMA list_init_elems {
  $$ = $2;
}
| TK_RSQBL {
  $$ = NULL;
 };
%%
int yyerror ( const char *s ) {
  return 1;
}

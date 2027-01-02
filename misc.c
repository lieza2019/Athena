#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "athena.h"

#if 0 // *****
#include <stdlib.h>
static char *ath_abort_str[] = {
  "UNASSIGNED",
  "ABORT_MEMLACK",
  "ABORT_CANNOT_CREATE_SCOPE",
  "ABORT_CANNOT_REG_SYNBOL",
  "INTERNALERR_TYPE_CONS",
  "END_OF_ATH_ABORT"
};
void ath_abort ( SRC_POS_C pos, const ATH_ABORT reason ) {
  const char *pmsg = ath_abort_str[reason];
  assert( (pos.row > 0) && (pos.col > 0) );
  assert( reason < END_OF_ATH_ABORT );
  printf( "(%d, %d): aborted for %s.\n", pos.row, pos.col, pmsg );
  exit( ABORT_CODE );
}
#endif

static char *print_value_type ( char *sbuf, EXPR_CONS_PTR_C pval ) {
  char *ps = NULL;
  assert( sbuf );
  assert( pval );
  assert( pval->ptype );
  
  ps = sbuf;
  switch( (pval->ptype)->type.ty ) {
  case TY_INT:
    sprintf( ps, "%d", pval->kids.body.literal.integer.n );
    ps += strlen( ps );
    assert( *ps == 0 );
    strcpy( ps, ":" );
    ps++;
    ps = print_type( ps, pval->ptype );
    assert( *ps == 0 );
    break;
  case TY_CHAR:
    sprintf( ps, "%d", pval->kids.body.literal.character.c );
    ps += strlen( ps );
    assert( *ps == 0 );
    strcpy( ps, ":" );
    ps++;
    ps = print_type( ps, pval->ptype );
    assert( *ps == 0 );
    break;
  case TY_STRING:
    strcpy( ps,  "\"" );
    ps++;
    if( pval->kids.body.literal.string.s ) {
      strcpy( ps, pval->kids.body.literal.string.s );
      ps += strlen( ps );
    }
    assert( *ps == 0 );
    strcpy( ps,  "\"" );
    ps++;
    strcpy( ps, ":" );
    ps++;
    ps = print_type( ps, pval->ptype );
    assert( *ps == 0 );
    break;
  case TY_LIST:
    if( pval->kids.body.list.car ) {
      EXPR_CONS_PTR_C pcell = pval;
      strcpy( ps, "[" );
      ps++;
      do {
	assert( pcell->ptype );
	if( pcell != pval ) {
	  sprintf( ps, "%s", ", " );
	  ps += strlen( ps );
	  assert( *ps == 0 );
	}
	assert( (pcell->ptype)->type.ty == TY_LIST );
	ps = print_value_type( ps, pcell->kids.body.list.car );
	assert( *ps == 0 );
	pcell = pcell->kids.body.list.cdr;
      } while( pcell );
      strcpy( ps, "]" );
      ps++;
    } else {
      assert( ! pval->kids.body.list.cdr );
      strcpy( ps, "[]" );
      ps += 2;
    }
    assert( *ps == 0 );    
    strcpy( ps, ":" );
    ps++;
    strcpy( ps, "[" );
    ps++;
    ps = print_type( ps, (pval->ptype)->attrs.list.pty_elem );
    strcpy( ps, "]" );
    ps++;
    assert( *ps == 0 );
    break;
  case TY_POLY:
    strcpy( ps, "UNKNOWN_VALUE" );
    ps += strlen( ps );
    assert( *ps == 0 );
    strcpy( ps, ":" );
    ps++;
    ps = print_type( ps, pval->ptype );
    assert( *ps == 0 );
    break;
  case TY_OTHERS:
    /* fall thru. */
  case END_OF_TYPE_CODE:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  return ps;
}

char *show_var_decl ( char *sbuf, VAR_ATTRIB_PTR pvar_attr ) {
  char *ps = NULL;
  assert( sbuf );
  assert( pvar_attr );
  assert( pvar_attr->ptype );
  
  ps = sbuf;
  strcpy( ps, pvar_attr->ident );
  ps += strlen( ps );
  assert( *ps == 0 );
  
  strcpy( ps, " : " );
  ps += strlen( ps );
  assert( *ps == 0 );
  ps = print_type( ps, pvar_attr->ptype );
  assert( *ps == 0 );
  
  strcpy( ps, " := " );
  ps += strlen( ps );
  assert( *ps == 0 );
  if( pvar_attr->opts.var_decl.pinitializer )
    ps = print_value_type( ps, pvar_attr->opts.var_decl.pinitializer );
  else {
    strcpy( ps, "UNKNOWN_VALUE" );
    ps += strlen( ps );
  }
  assert( *ps == 0 );
  
  return ps;
}

/* below are to do, to construct aic emitter.
   Update VAR_ATTRIB.ptype to the LATEST with the one obtained at finalizing on compiling.
   Refine the form of LVALUE & RVALUE, to implement appropriate structure for them.
*/
static void print_typecode ( FILE *pfp_out, TYPE_CODE ty_code ) {
  assert( pfp_out );
  switch( ty_code ) {
  case TY_INT:
    fprintf( pfp_out, "TY_INT" );
    break;
  case TY_CHAR:
    fprintf( pfp_out, "TY_CHAR" );
    break;
  case TY_STRING:
    fprintf( pfp_out, "TY_STRING" );
    break;
  case TY_LIST:
    fprintf( pfp_out, "TY_LIST" );
    break;
  case TY_POLY:
    fprintf( pfp_out, "TY_POLY" );
    break;
  case TY_GEN:
    fprintf( pfp_out, "TY_GEN" );
    break;
  case TY_OTHERS:
    fprintf( pfp_out, "TY_OTHERS" );
    break;
  case END_OF_TYPE_CODE:
    fprintf( pfp_out, "END_OF_TYPE_CODE" );
    break;
  default:
    fprintf( pfp_out, "UNKNOWN_TYPE_CODE" );
  }
}

static void print_expr_mnemonic ( FILE *pfp_out, MNEMONIC_CODE mnemonic ) {
  switch( mnemonic ) {
  case MNC_RET:
    fprintf( pfp_out, "MNC_RET" );
    break;
  case MNC_CALL:
    fprintf( pfp_out, "MNC_CALL" );
    break;
  case MNC_ASGN:
    fprintf( pfp_out, "MNC_ASGN" );
    break;
  case MNC_LVALUE:
    fprintf( pfp_out, "MNC_LVALUE" );
    break;
  case MNC_RVALUE:
    fprintf( pfp_out, "MNC_RVALUE" );
    break;
  case MNC_NEG:
    fprintf( pfp_out, "MNC_NEG" );
    break;
  case MNC_PREDECR:
    fprintf( pfp_out, "MNC_PREDECR" );
    break;
  case MNC_PSTDECR:
    fprintf( pfp_out, "MNC_PSTDECR" );
    break;
  case MNC_PREINCR:
    fprintf( pfp_out, "MNC_PREINCR" );
    break;
  case MNC_PSTINCR:
    fprintf( pfp_out, "MNC_PSTINCR" );
    break;
  case MNC_MUL:
    fprintf( pfp_out, "MNC_MUL" );
    break;
  case MNC_ADD:
    fprintf( pfp_out, "MNC_ADD" );
    break;
  case MNC_SUB:
    fprintf( pfp_out, "MNC_SUB" );
    break;
  case MNC_DIV:
    fprintf( pfp_out, "MNC_DIV" );
    break;
  case MNC_LIST:
    fprintf( pfp_out, "MNC_LIST" );
    break;
  case MNC_CONST:
    fprintf( pfp_out, "MNC_CONST" );
    break;
  case END_OF_MNEMONIC_CODE:
    fprintf( pfp_out, "END_OF_MNEMONIC_CODE" );
    break;
  default:
    fprintf( pfp_out, "UNKNOWN_MNEMONIC_CODE" );
  }
}

static void emit_type_attr ( FILE *pfp_out, TYPE_CONS_PTR pty_attr ) {
  assert( pfp_out );
  if( pty_attr ) {
    print_typecode( pfp_out, pty_attr->type.ty );
    switch( pty_attr->type.ty ) {
    case TY_INT:
      break;
    case TY_CHAR:
      break;
    case TY_STRING:
      break;
    case TY_LIST:
      break;
    case TY_POLY:
      break;
    case TY_GEN:
      break;
    case TY_OTHERS:
      break;
    case END_OF_TYPE_CODE:
      break;
    default:
      break;
    }
  } else
    fprintf( pfp_out, "NO_TYPE_DESC" );
}

#define EMIT_OPENING_LPAR(pfp_out) {		\
    assert( (pfp_out) );			\
    fprintf( (pfp_out), "(" );			\
  }
#define EMIT_CLOSING_RPAR(pfp_out) {		\
    assert( (pfp_out) );			\
    fprintf( (pfp_out), ")" );			\
  }
#define EMIT_DELIMITER_COMMA(pfp_out) {		\
    assert( (pfp_out) );			\
    fprintf( (pfp_out), ", " );			\
  }
#define EMIT_TYPESPECIFIER_COLON(pfp_out) {	\
    assert( (pfp_out) );			\
    fprintf( (pfp_out), ":" );			\
  }
#define EMIT_AIC_OPECODE_EXPR(pfp_out, op) {			\
    assert( (pfp_out) );					\
    print_expr_mnemonic( (pfp_out), (op) );			\
  }
#define EMIT_AIC_OPECODE_PROCDECL(pfp_out, proc_name) {			\
    fprintf( (pfp_out), "%s ", "DECL_PROC" );				\
    fprintf( (pfp_out), "%s", ((proc_name) ? (proc_name) : "NO_NAME") ); \
  }
#define EMIT_AIC_OPECODE_VARDECL(pfp_out, var_name) {			\
    fprintf( (pfp_out), "%s ", "DECL_VAR" );				\
    fprintf( (pfp_out), "%s", ((var_name) ? (var_name) : "NO_NAME") );	\
  }
#define EMIT_NO_OPERAND_EXPR(pfp_out) {		\
    assert( (pfp_out) );			\
    fprintf( (pfp_out), "NO_OPERAND" );		\
  }

static void aic_rvalue_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr ) {
  VAR_ATTRIB_PTR_C pvar_attr = NULL;
  assert( pfp_out );
  assert( pexpr );
  assert( pexpr->mnemonic == MNC_RVALUE );
  
  EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_RVALUE );
  EMIT_DELIMITER_COMMA( pfp_out );
  if( pexpr->kids.body.refaddr.pvar ) {
    pvar_attr = pexpr->kids.body.refaddr.pvar;
    if( pvar_attr->ident )
      fprintf( pfp_out, "%s", pvar_attr->ident );
    else
      fprintf( pfp_out, "NO_NAME" );
  } else
    fprintf( pfp_out, "NO_VAR_ATTR" );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  if( pvar_attr )
    emit_type_attr( pfp_out, pvar_attr->ptype ); /* and emitting its type-descriptions. */
  else
    emit_type_attr( pfp_out, NULL );
}

static void aic_const_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr ) {
  assert( pfp_out );
  assert( pexpr );
  assert( pexpr->mnemonic == MNC_CONST );
  
  EMIT_AIC_OPECODE_EXPR( pfp_out ,MNC_CONST );
  EMIT_DELIMITER_COMMA( pfp_out );
  if( pexpr->ptype ) {
    switch( (pexpr->ptype)->type.ty ) {
    case TY_INT:
      fprintf( pfp_out, "%d", pexpr->kids.body.literal.integer.n );
      break;
    case TY_CHAR:
      fprintf( pfp_out, "%d", pexpr->kids.body.literal.character.c );
      break;
    case TY_STRING:
      fprintf( pfp_out, "%s", pexpr->kids.body.literal.string.s );
      break;
    case TY_LIST:
      /* fall thru. */
    case TY_POLY:
      /* fall thru. */
    case TY_GEN:
      /* fall thru. */
    case TY_OTHERS:
      /* fall thru. */
    case END_OF_TYPE_CODE:
      /* fall thru. */
    default:
      fprintf( pfp_out, "UNKNOWN_CONST" );
    }
  } else
    fprintf( pfp_out, "UNKNOWN_CONST" );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  emit_type_attr( pfp_out, pexpr->ptype ); /* and emitting its type-description. */
}

static void emit_aic_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr );
static void aic_unary_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr ) {
  assert( pfp_out );
  assert( pexpr );
  
  switch( pexpr->mnemonic ) {
  case MNC_RET:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_RET );
    break;
  case MNC_LVALUE:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_LVALUE );
    break;
  case MNC_RVALUE:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_RVALUE );
    break;
  case MNC_NEG:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_NEG );
    break;
  case MNC_PREDECR:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_PREDECR );
    break;
  case MNC_PSTDECR:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_PSTDECR );
    break;
  case MNC_PREINCR:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_PREINCR );
    break;
  case MNC_PSTINCR:
    EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_PSTINCR );
    break;
  case MNC_CONST:
    break;
  case END_OF_MNEMONIC_CODE:
    /* fall thru. */
  default:
    fprintf( pfp_out, "UNKNOWN_UNARY_EXPR" );
  }
  EMIT_DELIMITER_COMMA( pfp_out );
  if( pexpr->kids.pleft )
    emit_aic_expr( pfp_out, pexpr->kids.pleft );
  else
    EMIT_NO_OPERAND_EXPR( pfp_out );
  assert( ! pexpr->kids.pright );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  emit_type_attr( pfp_out, pexpr->ptype ); /* and emitting its type-descriptions. */
}

static void aic_binary_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr, MNEMONIC_CODE bin_ope ) {
  assert( pfp_out );
  assert( pexpr );
  
  switch( bin_ope ) {
  case MNC_ASGN:
  case MNC_MUL:
  case MNC_ADD:
  case MNC_SUB:
  case MNC_DIV:
    EMIT_AIC_OPECODE_EXPR( pfp_out, bin_ope );
    break;
  default:
    fprintf( pfp_out, "UNKNOWN_BINARY_EXPR" );
  }
  EMIT_DELIMITER_COMMA( pfp_out );
  if( pexpr->kids.pleft )
    emit_aic_expr( pfp_out, pexpr->kids.pleft );
  else
    EMIT_NO_OPERAND_EXPR( pfp_out );
  if( pexpr->kids.pright )
    emit_aic_expr( pfp_out, pexpr->kids.pright );
  else
    EMIT_NO_OPERAND_EXPR( pfp_out );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  emit_type_attr( pfp_out, pexpr->ptype ); /* and emitting its type-descriptions. */
}

static void aic_lvalue_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr );
static void emit_aic_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr ) {
  assert( pfp_out );
  assert( pexpr );
  
  /* (mnc_return, expr_return):retexpr_type
   *  for MNC_RET
   * (mnc_const, expr_imm_value):immval_type
   *  ,for MNC_CONST.
   * (mnc_unary_expr, expr_operand):expr_type
   *  ,for MNC_NEG, MNC_PREDECR, MNC_PSTDECR, MNC_PREINCR, MNC_PSTINCR.
   * (mnc_binary_expr, expr_operand_1, expr_operand_2):expr_type
   *  ,for MNC_ASGN, MNC_MUL, MNC_ADD, MNC_SUB, MNC_DIV, 
   */
  EMIT_OPENING_LPAR( pfp_out );
  switch( pexpr->mnemonic ) {
  case MNC_RET:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_CALL:
    break;
  case MNC_ASGN:
    aic_binary_expr( pfp_out, pexpr, MNC_ASGN );
    break;
  case MNC_LVALUE:
    aic_lvalue_expr( pfp_out, pexpr );
    break;
  case MNC_RVALUE:
    aic_rvalue_expr( pfp_out, pexpr );
    break;
  case MNC_NEG:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_PREDECR:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_PSTDECR:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_PREINCR:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_PSTINCR:
    aic_unary_expr( pfp_out, pexpr );
    break;
  case MNC_CONST:
    aic_const_expr( pfp_out, pexpr );
    break;
  case MNC_MUL:
    /* fall thru. */
  case MNC_ADD:
    /* fall thru. */
  case MNC_SUB:
    /* fall thru. */
  case MNC_DIV:
    /* fall thru. */
  case MNC_LIST:
    /* fall thru. */
    aic_binary_expr( pfp_out, pexpr, pexpr->mnemonic );
    break;
  case END_OF_MNEMONIC_CODE:
    /* fall thru. */
  default:
    fprintf( pfp_out, "UNKNOWN_EXPR" );
  }
}

static void aic_lvalue_expr ( FILE *pfp_out, EXPR_CONS_PTR pexpr ) {
  assert( pfp_out );
  assert( pexpr );
  assert( pexpr->mnemonic == MNC_LVALUE );
  
  EMIT_AIC_OPECODE_EXPR( pfp_out, MNC_LVALUE );
  EMIT_DELIMITER_COMMA( pfp_out );
  if( pexpr->kids.pleft ) {
    emit_aic_expr( pfp_out, pexpr->kids.pleft );
  } else
    fprintf( pfp_out, "NO_REFVALUE" );
  assert( ! pexpr->kids.pright );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  emit_type_attr( pfp_out, pexpr->ptype );
}

#define EMIT_ILLFORMED_STMT(pfp_out, auxmsg) {		\
  fprintf( (pfp_out), "NOT_ILLFORMED_STMT" );		\
  if( auxmsg )						\
    fprintf( (pfp_out), "_%s", auxmsg );		\
  }

static void emit_aic_stmt ( FILE *pfp_out, STATEMENTS_PTR pstmts ) {
  STATEMENT_PTR pstmt = NULL;
  assert( pfp_out );
  assert( pstmts );

  pstmt = pstmts->phead;
  while( pstmt ) {
    switch( pstmt->sort ) {
    case STMT_DECL_VAR:
      break;
    case STMT_EXPR:
      if( pstmt->u.pexpr ) {
	emit_aic_expr( pfp_out, pstmt->u.pexpr );
      } else
	EMIT_ILLFORMED_STMT( pfp_out, "STMT_EXPR with no expression instance" );
      break;
    case STMT_RETURN:
      break;
    case END_OF_STMT_SORT:
      fprintf( pfp_out, "END_OF_STMT_SORT" );
    default:
      fprintf( pfp_out, "UNIDENTIFIED_STMT" );
    }
    assert( !pstmt->psucc ? (pstmt == pstmts->plast) : TRUE );
    pstmt = pstmt->psucc;
  }
}

/* (DECL_VAR var_name):var_type
 */
static void emit_aic_decl_var ( FILE *pfp_out, VAR_ATTRIB_PTR pvar_attr ) {
  assert( pfp_out );
  assert( pvar_attr );
  
  EMIT_OPENING_LPAR( pfp_out );
  EMIT_AIC_OPECODE_VARDECL( pfp_out, pvar_attr->ident );
  EMIT_CLOSING_RPAR( pfp_out );
  EMIT_TYPESPECIFIER_COLON( pfp_out );
  emit_type_attr( pfp_out, pvar_attr->ptype );
}

static void emit_aic_decl ( FILE *pfp_out, DECLARATION_PTR pdecl ) {
  assert( pfp_out );
  assert( pdecl );
  assert( pdecl->ident );
  
  switch( pdecl->kind ) {
  case DECL_PROC:
    /* (DECL_PROC proc_name, (arg_1, ..., arg_n), proc_body):proc_type
     * ,where arg_j := (DECL_VAR, var_name):var_type, s.t. 1 <= j <= n;
     *        proc_body := 
     */
    EMIT_OPENING_LPAR( pfp_out );
    if( pdecl->u.procedure.pproc ) {
      PROC_ATTRIB_PTR pproc_attr = pdecl->u.procedure.pproc;
      STATEMENTS proc_stmts = { pproc_attr->stmts.phead, pproc_attr->stmts.plast };
      EMIT_AIC_OPECODE_PROCDECL( pfp_out, pproc_attr->ident );
      assert( pproc_attr->ident ? (strcmp( pdecl->ident, pproc_attr->ident ) == 0) : TRUE );
      EMIT_DELIMITER_COMMA( pfp_out );
      if( pproc_attr->pargs ) {
	VAR_ATTRIB_PTR parg = pproc_attr->pargs;
	while( parg ) {
	  emit_aic_decl_var( pfp_out, parg );
	  parg = parg->opts.proc_args.parg_next;
	}
	EMIT_DELIMITER_COMMA( pfp_out );
      }
      emit_aic_stmt( pfp_out, &proc_stmts );
      EMIT_CLOSING_RPAR( pfp_out );
      EMIT_TYPESPECIFIER_COLON( pfp_out );
      emit_type_attr( pfp_out, pproc_attr->ptype );
    } else
      ;
    break;
  case DECL_VAR:
    /* (DECL_VAR, var_name):var_type
     */
    if( pdecl->u.variable.pvar ) {
      emit_aic_decl_var( pfp_out, pdecl->u.variable.pvar );
    } else
      ;
    break;
  case END_OF_DECL_KIND:
    fprintf( pfp_out, "END_OF_DECL_KIND" );
    break;
  default:
    fprintf( pfp_out, "UNIDENTIFIED_DECL" );
    break;
  }
}

void emit_aic ( FILE *pfp_out ) {
  DECLARATION_PTR pdecl = NULL;
  pdecl = declarations.phead;
  while( pdecl ) {
    emit_aic_decl( pfp_out, pdecl );
    assert( (! pdecl->pnext) ? (pdecl == declarations.plast) : TRUE );
    pdecl = pdecl->pnext;
  }
}

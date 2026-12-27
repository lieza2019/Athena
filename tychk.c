#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "athena.h"

#if 0 // *****
char *print_tycon_mismatch_reason ( char *sbuf, TYCHK_RESULT_DESC_PTR ptychk_res ) {
  assert( sbuf );
  assert( ptychk_res );
  sprintf( sbuf, "type constraint mismatched " );
  switch( ptychk_res->reason ) {
  case TYCON_WELLTYPED:
    sprintf( sbuf, "%s", "" );
    break;
  case TYCON_ASGN_TYPEMISMATCH:
    strcat( sbuf, "on assignment from incompatible type." );
    break;
  case TYCON_UNAEXPR_TYPEMISMATCH:
    strcat( sbuf, "with type of unary expression operand." );
    break;
  case TYCON_UNAEXPR_ILLOPERAND:
    strcat( sbuf, "with invalid operand in unary expression." );
    break;
  case TYCON_BINEXPR_TYPEMISMATCH:
    strcat( sbuf, "with type of binary expression operands." );
    break;
  case END_OF_TYCON_MISMATCH_REASON:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  if( ptychk_res->errmsg ) {
    strcat( sbuf, " " );
    strcat( sbuf, ptychk_res->errmsg );
  }
  return sbuf;
}
#else
char *print_tycon_mismatch_reason ( char *sbuf, TYCHK_RESULT_DESC_PTR ptychk_res ) {
  const char *errmsg_brief = "type constraint mismatched";
  assert( sbuf );
  assert( ptychk_res );
  
  assert( strlen( errmsg_brief ) < ERRMSG_BUF_SIZE );
#if 0 // *****
  sprintf( sbuf, "%s", "type constraint mismatched " );
#else
  sprintf( sbuf, "%s", errmsg_brief );
#endif
  switch( ptychk_res->reason ) {
  case TYCON_WELLTYPED:
    sprintf( sbuf, "%s", "" );
    break;
  case TYCON_ASGN_TYPEMISMATCH:
#if 0 // *****
    strcat( sbuf, "on assignment from incompatible type." );
#else
    {
      const char *errmsg_more = " on assignment from incompatible type.";
      assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + strlen(errmsg_more)) < ERRMSG_BUF_SIZE );
      strcat( sbuf, errmsg_more );
    }
#endif
    break;
  case TYCON_UNAEXPR_TYPEMISMATCH:
#if 0 // *****
    strcat( sbuf, "with type of unary expression operand." );
#else
    {
      const char *errmsg_more = " with type of unary expression operand.";
      assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + strlen(errmsg_more)) < ERRMSG_BUF_SIZE );
      strcat( sbuf, errmsg_more );
    }
#endif
    break;
  case TYCON_UNAEXPR_ILLOPERAND:
#if 0 // *****
    strcat( sbuf, "with invalid operand in unary expression." );
#else
    {
      const char *errmsg_more = " with invalid operand in unary expression.";
      assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + strlen(errmsg_more)) < ERRMSG_BUF_SIZE );
      strcat( sbuf, errmsg_more );
    }
#endif
    break;
  case TYCON_BINEXPR_TYPEMISMATCH:
#if 0 // *****
    strcat( sbuf, "with type of binary expression operands." );
#else
    {
      const char *errmsg_more = " with type of binary expression operands.";
      assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + strlen(errmsg_more)) < ERRMSG_BUF_SIZE );
      strcat( sbuf, errmsg_more );
    }
#endif
    break;
  case TYCON_ILLTYENV_NOTFOUND:
    {
      const char *errmsg_more = " for unknown variable, not found in type environment.";
      assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + strlen(errmsg_more)) < ERRMSG_BUF_SIZE );
      strcat( sbuf, errmsg_more );
    }
    break;
  case END_OF_TYCON_MISMATCH_REASON:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  if( ptychk_res->errmsg ) {
    assert( (strnlen(sbuf, ERRMSG_BUF_SIZE) + (strlen(ptychk_res->errmsg) + 1)) < ERRMSG_BUF_SIZE );
    strcat( sbuf, " " );
    strcat( sbuf, ptychk_res->errmsg );
  }
  assert( strnlen( sbuf, ERRMSG_BUF_SIZE ) < ERRMSG_BUF_SIZE );
  return sbuf;
}
#endif

static TYPE_CONS_PTR acc_tyv ( TYPE_CONS_PTR *pptvs, const char *tv_ident, SRC_POS_C pos ) {
  BOOL found = FALSE;
  assert( pptvs );
  assert( tv_ident );
  
  {
    TYPE_CONS_PTR ptv = *pptvs;
    while( ptv ) {
      assert( ptv->type.ty == TY_OTHERS );
      assert( ptv->type.tyvars.var.ident );
      if( strcmp( ptv->type.tyvars.var.ident, tv_ident ) == 0 ) {
	found = TRUE;
	break;
      }
      ptv = ptv->type.tyvars.var.pnext;
    }
  }
  if( !found ) {
    TYPE_CONS_PTR pnew = NULL;
    pnew = alloc_type_cons( pos );
    if( pnew ) {
      pnew->type.ty = TY_OTHERS;
      pnew->type.tyvars.var.ident = tv_ident;
      pnew->type.tyvars.var.pnext = *pptvs;
      *pptvs = pnew;
    } else
      ath_abort( pos, ABORT_MEMLACK );
  }
  return *pptvs;
}

static TYPE_CONS_PTR ty_enum_tvs ( TYPE_CONS_PTR *ppacc, TYPE_CONS_PTR pty, SRC_POS_C pos ) {
  assert( ppacc );
  assert( pty );
  
  switch( pty->type.ty ) {
  case TY_INT:
  case TY_CHAR:
  case TY_STRING:
    break;
  case TY_LIST:
    assert( pty->attrs.list.pty_elem );
    ty_enum_tvs( ppacc, pty->attrs.list.pty_elem, pos );
    break;
  case TY_POLY:
    if( pty->type.tyvars.var.ident )
      acc_tyv( ppacc, pty->type.tyvars.var.ident, pos );
    break;
  case TY_GEN:
    /* fall thru. */
  case TY_OTHERS:
    /* fall thru. */
  case END_OF_TYPE_CODE:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  return *ppacc;
}
static TYPE_CONS_PTR env_enum_tvs ( TYPE_CONS_PTR *ppacc, TYPE_ENV_PTR penv, SRC_POS_C pos ) {
  TYENV_ELEM_PTR pe = NULL;
  assert( ppacc );
  assert( penv );
  
  pe = penv->pmappings;
  while( pe ) {
    if( pe->u.var.v.ptype )
      ty_enum_tvs( ppacc, pe->u.var.v.ptype, pos );
    pe = pe->pnext;
  }
  if( penv->uplink )
    env_enum_tvs( ppacc, penv->uplink, pos );
  return *ppacc;
}

static TYPE_CONS_PTR find_tyv ( TYPE_CONS_PTR ptvs, const char *tv_ident ) {
  TYPE_CONS_PTR ptv = NULL;
  
  ptv = ptvs;
  while( ptv ) {
    assert( ptv->type.ty == TY_OTHERS );
    assert( ptv->type.tyvars.var.ident );
    if( strcmp( ptv->type.tyvars.var.ident, tv_ident ) == 0 )
      break;
    ptv = ptv->type.tyvars.var.pnext;
  }
  return ptv;
}
TYPE_CONS_PTR gen_tvs ( TYPE_ENV_PTR penv, TYPE_CONS_PTR pty, SRC_POS_C pos ) {
  TYPE_CONS_PTR ptvs_env = NULL;
  TYPE_CONS_PTR ptvs_ty = NULL;
  assert( penv );
  assert( pty );
  
  if( penv->uplink )
    env_enum_tvs( &ptvs_env, penv->uplink, pos );
  ty_enum_tvs( &ptvs_ty, pty, pos );
  {
    TYPE_CONS_PTR ptv = ptvs_ty;
    while( ptv ) {
      TYPE_CONS_PTR pgv = ptv;
      assert( ptv->type.ty == TY_OTHERS );
      assert( ptv->type.tyvars.var.ident );
      ptv = ptv->type.tyvars.var.pnext;      
      if( ! find_tyv( ptvs_env, ptv->type.tyvars.var.ident ) ) {
	pgv->type.ty = TY_GEN;
	pgv->type.tyvars.var.pnext = pty->type.tyvars.pgenvars;
	pty->type.tyvars.pgenvars = pgv;
      }
    }
  }
  return pty;
}

TYPE_CONS_PTR inst_gtvs ( TYPE_CONS_PTR pty, SRC_POS_C pos ) {
  TYPE_SUBST_PTR ps_inst = NULL;
  TYPE_CONS_PTR pty_inst = NULL;
  assert( pty );
  
  ps_inst = alloc_type_subst( pos );
  if( ps_inst ) {
    TYPE_CONS_PTR pgv = pty->type.tyvars.pgenvars;
    while( pgv ) {
      TYPE_CONS_PTR ptyv_fresh = NULL;
      assert( pgv->type.ty == TY_GEN );
      assert( pgv->type.tyvars.var.ident );
      ptyv_fresh = alloc_type_cons( pos );
      if( ptyv_fresh ) {
	ptyv_fresh->type.ty = TY_POLY;
	ptyv_fresh->type.tyvars.var.ident = fresh_tyvar( pos );
	assert( ptyv_fresh->type.tyvars.var.ident );
	subst_add( ps_inst, pgv->type.tyvars.var.ident, ptyv_fresh, pos );
      } else
	goto failed_memalloc;
      pgv = pgv->type.tyvars.var.pnext;
    }
    pty_inst = ty_subst( ps_inst, pty, pos );
  } else
  failed_memalloc:
    ath_abort( pos, ABORT_MEMLACK );
  return pty_inst;
}

static BOOL chk_tyvar_occur ( const char *tyv_ident, TYPE_CONS_PTR pty ) {
  BOOL r = FALSE;
  assert( tyv_ident );
  assert( pty );
  
  switch( pty->type.ty ) {
  case TY_INT:
  case TY_CHAR:
  case TY_STRING:
    break;
  case TY_LIST:
    assert( pty->attrs.list.pty_elem );
    r = chk_tyvar_occur( tyv_ident, pty->attrs.list.pty_elem );
    break;
  case TY_POLY:
    assert( pty->type.tyvars.var.ident );
    r = (strcmp( pty->type.tyvars.var.ident, tyv_ident ) == 0);
    break;
  case TY_GEN:
    /* fall thru. */
  case TY_OTHERS:
    /* fall thru. */
  case END_OF_TYPE_CODE:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  return r;
}
static BOOL unif_mkequ ( TYPE_SUBST_PTR ps_unif, TYPE_CONS_PTR pvar, TYPE_CONS_PTR pty, SRC_POS_C pos ) {
  BOOL r = FALSE;
  assert( ps_unif );
  assert( pvar );
  assert( pty );
  
  assert( pvar->type.ty == TY_POLY );
  assert( pvar->type.tyvars.var.ident );
  if( ! chk_tyvar_occur( pvar->type.tyvars.var.ident, pty ) ) {
    subst_add( ps_unif, pvar->type.tyvars.var.ident, pty, pos );
    r = TRUE;
  }
  return r;
}

BOOL ty_unify ( TYPE_SUBST_PTR *pps_unif, TYPE_CONS_PTR pty_1, TYPE_CONS_PTR pty_2, SRC_POS_C pos ) {
  BOOL r = FALSE;
  assert( pps_unif );
  assert( pty_1 );
  assert( pty_2 );
  
  *pps_unif = NULL;
  switch( pty_1->type.ty ) {
  case TY_INT:
    r = (pty_2->type.ty == TY_INT);
    if( !r ) {
      if( pty_2->type.ty == TY_POLY )
	r = ty_unify( pps_unif, pty_2, pty_1, pos );
    }
    break;
  case TY_CHAR:
    r = (pty_2->type.ty == TY_CHAR);
    if( !r ) {
      if( pty_2->type.ty == TY_POLY )
	r = ty_unify( pps_unif, pty_2, pty_1, pos );
    }
    break;
  case TY_STRING:
    r = (pty_2->type.ty == TY_STRING);
    if( !r ) {
      if( pty_2->type.ty == TY_POLY )
	r = ty_unify( pps_unif, pty_2, pty_1, pos );
    }
    break;
  case TY_LIST:
    assert( pty_1->attrs.list.pty_elem );
    if( pty_2->type.ty == TY_POLY ) {
      assert( pty_2->type.tyvars.var.ident );
      r = unif_mkequ( *pps_unif, pty_2, pty_1, pos );
    } else
      if( pty_2->type.ty == TY_LIST ) {
	assert( pty_2->attrs.list.pty_elem );
	r = ty_unify( pps_unif, pty_1->attrs.list.pty_elem, pty_2->attrs.list.pty_elem, pos );
      }
    break;
  case TY_POLY:
    assert( pty_1->type.tyvars.var.ident );
    *pps_unif = alloc_type_subst( pos );
    if( *pps_unif )
      r = unif_mkequ( *pps_unif, pty_1, pty_2, pos );
    else
      ath_abort( pos, ABORT_MEMLACK );
    break;
  case TY_GEN:
    /* fall thru. */
  case TY_OTHERS:
    /* fall thru. */
  case END_OF_TYPE_CODE:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  if( r && !*pps_unif ) {
    *pps_unif = alloc_type_subst( pos );
    if( !*pps_unif )
      ath_abort( pos, ABORT_MEMLACK );
  }
  return r;
}

EXPR_CONS_PTR ty_infer ( TYCHK_RESULT_DESC_PTR ptychk_res, TYPE_SUBST_PTR *ppsubst,
			 TYPE_ENV_PTR *ppenv, EXPR_CONS_PTR pexpr, SRC_POS_C pos ) {
  EXPR_CONS_PTR pexp_inf = NULL;
  assert( ptychk_res );
  assert( TYCHK_RESULT_WELLTYPED(*ptychk_res) );
  assert( ppsubst );
  assert( ppenv );
  assert( pexpr );
  
  switch( pexpr->mnemonic ) {
  case MNC_RET:
    assert( EXAM_RET_EXPR( pexpr ) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_RET;
      pexp_inf->kids = pexpr->kids;
      assert( pexp_inf->kids.pleft );
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexp_inf->kids.pleft, pos );
      if( pe_infl ) {
#if 0 // *****
	TYPE_CONS_PTR pty_proc = (pexpr->kids.body.refaddr.pproc)->ptype;
#else
	TYPE_CONS_PTR pty_proc = NULL;
	if( pexpr->kids.body.refaddr.pproc )
	  pty_proc = (pexpr->kids.body.refaddr.pproc)->ptype;
#endif
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pexp_inf->kids.pleft = pe_infl;
	pexp_inf->ptype = pe_infl->ptype;
	if( pty_proc ) {
	  TYPE_SUBST_PTR psubst_u = NULL;
	  if( ty_unify( &psubst_u, pe_infl->ptype, pty_proc, pos ) ) {
	    TYPE_ENV_PTR penv_unif = NULL;
	    TYPE_CONS_PTR pty_infl_su = NULL;
	    assert( psubst_u );
	    pty_infl_su = ty_subst( psubst_u, pe_infl->ptype, pos );
	    assert( pty_infl_su );
	    pexp_inf->ptype = pty_infl_su;
	    penv_unif = dup_env( penv_infl, pos );
	    assert( penv_unif );
	    *ppenv = env_subst( penv_unif, psubst_u, pos );
	    assert( *ppenv );
	    *ppsubst = comp_subst( psubst_u, psubst_l, pos );
	    assert( *ppsubst );
	    ptychk_res->reason = TYCON_WELLTYPED;
	  } else {
	    const char *errmsg = "Type mismatched with procedure type declaration.";
	    ptychk_res->reason = TYCON_UNAEXPR_TYPEMISMATCH;
	    ptychk_res->err_lv = COMP_ERROR_FATAL;
	    ptychk_res->pexpr = pexp_inf;
	    ptychk_res->errmsg = find_literal( errmsg, pos );
	    pexp_inf = NULL;
	  }
	} else {
	  const char *errmsg = "return statement has no procedure.";
	  ptychk_res->reason = TYCON_UNAEXPR_TYPEMISMATCH;
	  ptychk_res->err_lv = COMP_ERROR_FATAL;
	  ptychk_res->pexpr = pexp_inf;
	  ptychk_res->errmsg = find_literal( errmsg, pos );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
  case MNC_CALL:
    break;
  case MNC_ASGN:
    assert( EXAM_ASGN_EXPR( pexpr ) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_ASGN;
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexpr->kids.pleft, pos );
      if( pe_infl ) {
	TYPE_ENV_PTR penv_infr = penv_infl;
	TYPE_SUBST_PTR psubst_r = NULL;
	EXPR_CONS_PTR pe_infr = NULL;
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pe_infr = ty_infer( ptychk_res, &psubst_r, &penv_infr, pexpr->kids.pright, pos );
	if( pe_infr ) {
	  TYPE_SUBST_PTR psubst_u = NULL;
	  TYPE_CONS_PTR pty_infl_sr = NULL;
	  assert( pe_infr->ptype );
	  assert( psubst_r );
	  assert( penv_infr );
	  pexp_inf->kids.pright = pe_infr;
	  pexp_inf->kids.pleft = pe_infl;
	  pty_infl_sr = ty_subst( psubst_r, pe_infl->ptype, pos );
	  assert( pty_infl_sr );
#if 0 // *****
	  pexp_inf->ptype = pty_infl_sr;
#endif
	  if( ty_unify( &psubst_u, pty_infl_sr, pe_infr->ptype, pos ) ) {
	    TYPE_ENV_PTR penv_unif = NULL;
	    assert( psubst_u );
	    pexp_inf->ptype = ty_subst( psubst_u, pty_infl_sr, pos );
	    assert( pexp_inf->ptype );
	    penv_unif = dup_env( penv_infr, pos );
	    assert( penv_unif );
	    *ppenv = env_subst( penv_unif, psubst_u, pos );
	    assert( *ppenv );
	    *ppsubst = comp_subst( psubst_u, comp_subst( psubst_r, psubst_l, pos ), pos );
	    assert( *ppsubst );
	    ptychk_res->reason = TYCON_WELLTYPED;
	  } else {
	    ptychk_res->reason = TYCON_ASGN_TYPEMISMATCH;
	    ptychk_res->err_lv = COMP_ERROR_FATAL;
	    ptychk_res->pexpr = pexp_inf;
	    ptychk_res->errmsg = NULL;
	    pexp_inf = NULL;
	  }
	} else {
	  ERRMSG_SUPPRESS( ptychk_res );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
  case MNC_LVALUE:
    assert( EXAM_LVALUE_EXPR( pexpr ) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_inf = NULL;
      TYENV_ELEM_PTR pe = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_LVALUE;
      pexp_inf->kids = pexpr->kids;
      penv_inf = dup_env( *ppenv, pos );
      assert( penv_inf );
#if 0 // *****
#if 0 // *****
      assert( pexp_inf->kids.body.refaddr.var.ptype );
      pexp_inf->ptype = pexp_inf->kids.body.refaddr.var.ptype;
#else
      assert( (pexp_inf->kids.body.refaddr.pvar)->ptype );
      pexp_inf->ptype = (pexp_inf->kids.body.refaddr.pvar)->ptype;
#endif
      ptychk_res->reason = TYCON_WELLTYPED;
#else
      pe = env_lkup( penv_inf, (pexp_inf->kids.body.refaddr.pvar)->ident );
      if( pe ) {
	assert( strcmp( pe->u.var.v.ident, (pexp_inf->kids.body.refaddr.pvar)->ident ) == 0 );
	assert( pe->u.var.plnk_symtbl );
	assert( pe->u.var.v.ptype );
	ptychk_res->reason = TYCON_WELLTYPED;
      } else {
	err_print( pos, COMP_ERROR_INTERNAL, "environment has no type for %s.\n",
		   (pexp_inf->kids.body.refaddr.pvar)->ident );
	ty_curve( (pexp_inf->kids.body.refaddr.pvar)->ptype, pos );
	env_add( penv_inf, pexpr->kids.body.refaddr.pvar, pos );
	assert( penv_inf );
	pe = env_lkup( penv_inf, (pexp_inf->kids.body.refaddr.pvar)->ident );
	assert( pe );
	ptychk_res->reason = TYCON_ILLTYENV_NOTFOUND;
	ptychk_res->err_lv = COMP_ERROR_INTERNAL;
      }
#endif
      pexp_inf->ptype = pe->u.var.v.ptype;
      *ppenv = penv_inf;
    } else
      goto memlack;
    break;
  case MNC_RVALUE:
    assert( EXAM_RVALUE_EXPR( pexpr ) );
#if 0 // *****
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_inf = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_RVALUE;
      pexp_inf->kids = pexpr->kids;
#if 0 // *****
      assert( pexp_inf->kids.body.refaddr.var.ptype );
      if( (pexp_inf->kids.body.refaddr.var.ptype)->type.tyvars.gencond )
	inst_gtvs( pexp_inf->kids.body.refaddr.var.ptype, pos );
      pexp_inf->ptype = pexp_inf->kids.body.refaddr.var.ptype;
#else
      assert( (pexp_inf->kids.body.refaddr.pvar)->ptype );
      if( ((pexp_inf->kids.body.refaddr.pvar)->ptype)->type.tyvars.gencond )
	inst_gtvs( (pexp_inf->kids.body.refaddr.pvar)->ptype, pos );
      pexp_inf->ptype = (pexp_inf->kids.body.refaddr.pvar)->ptype;
#endif
      penv_inf = dup_env( *ppenv, pos );
      assert( penv_inf );
      *ppenv = penv_inf;
      ptychk_res->reason = TYCON_WELLTYPED;
    } else
      goto memlack;
#else
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_inf = NULL;
      TYENV_ELEM_PTR pe = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_RVALUE;
      pexp_inf->kids = pexpr->kids;
      penv_inf = dup_env( *ppenv, pos );
      assert( penv_inf );
      pe = env_lkup( penv_inf, (pexp_inf->kids.body.refaddr.pvar)->ident );
      if( pe ) {
	assert( strcmp( pe->u.var.v.ident, (pexp_inf->kids.body.refaddr.pvar)->ident ) == 0 );
	assert( pe->u.var.plnk_symtbl );
	assert( pe->u.var.v.ptype );
	pexp_inf->ptype = pe->u.var.v.ptype;
	if( (pe->u.var.v.ptype)->type.tyvars.gencond )
	  pexp_inf->ptype = inst_gtvs( pe->u.var.v.ptype, pos );
	ptychk_res->reason = TYCON_WELLTYPED;
      } else {
	err_print( pos, COMP_ERROR_INTERNAL, "environment has no type for %s.\n",
		   (pexpr->kids.body.refaddr.pvar)->ident );
	ty_curve( (pexp_inf->kids.body.refaddr.pvar)->ptype, pos );
	env_add( penv_inf, pexp_inf->kids.body.refaddr.pvar, pos );
	assert( penv_inf );
	pe = env_lkup( penv_inf, (pexp_inf->kids.body.refaddr.pvar)->ident );
	assert( pe );
	pexp_inf->ptype = pe->u.var.v.ptype;
	ptychk_res->reason = TYCON_ILLTYENV_NOTFOUND;
	ptychk_res->err_lv = COMP_ERROR_INTERNAL;
      }
      *ppenv = penv_inf;
    } else
      goto memlack;
#endif
    break;
  case MNC_NEG:
    assert( EXAM_NEG_EXPR( pexpr ) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = MNC_NEG;
      pexp_inf->kids = pexpr->kids;
      assert( pexp_inf->kids.pleft );
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexp_inf->kids.pleft, pos );
      if( pe_infl ) {
	TYPE_CONS_PTR pty_int = NULL;
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pexp_inf->kids.pleft = pe_infl;
#if 0 // *****
	pexp_inf->ptype = pe_infl->ptype;
#endif
	pty_int = alloc_type_cons( pos );
	if( pty_int ) {
	  TYPE_SUBST_PTR psubst_u = NULL;
	  pty_int->type.ty = TY_INT;
	  if( ty_unify( &psubst_u, pe_infl->ptype, pty_int, pos ) ) {
	    TYPE_ENV_PTR penv_unif = NULL;
	    TYPE_CONS_PTR pty_infl_su = NULL;
	    assert( psubst_u );
	    pty_infl_su = ty_subst( psubst_u, pe_infl->ptype, pos );
	    assert( pty_infl_su );
	    assert( pty_infl_su->type.ty == TY_INT );
#if 0 // *****
	    pe_infl->ptype = pty_infl_su; // !!!!!
	    pexp_inf->ptype = pe_infl->ptype;
#else
	    pexp_inf->ptype = pty_infl_su;
#endif	    
	    penv_unif = dup_env( penv_infl, pos );
	    assert( penv_unif );
	    *ppenv = env_subst( penv_unif, psubst_u, pos );
	    assert( *ppenv );
	    *ppsubst = comp_subst( psubst_u, psubst_l, pos );
	    assert( *ppsubst );
	    ptychk_res->reason = TYCON_WELLTYPED;
	  } else {
	    const char *errmsg = "wrong type for negate operation.";
	    ptychk_res->reason = TYCON_UNAEXPR_ILLOPERAND;
	    ptychk_res->err_lv = COMP_ERROR_FATAL;
	    ptychk_res->pexpr = pexp_inf;
	    ptychk_res->errmsg = find_literal( errmsg, pos );
	    pexp_inf = NULL;
	  }
	} else
	  goto memlack;
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
  case MNC_PREDECR:
    assert( EXAM_PREDECR_EXPR( pexpr ) );
#if 0 // *****
    goto tyinf_decr;
#else
    goto tyinf_incr;
#endif
  case MNC_PSTDECR:
    assert( EXAM_PSTDECR_EXPR( pexpr ) );
#if 0 // *****
  tyinf_decr:
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      if( pexpr->mnemonic == MNC_PSTDECR )
	pexp_inf->mnemonic = MNC_PSTDECR;
      else {
	assert( pexpr->mnemonic == MNC_PREDECR );
	pexp_inf->mnemonic = MNC_PREDECR;
      }
      pexp_inf->kids = pexpr->kids;
      assert( pexp_inf->kids.pleft );
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexp_inf->kids.pleft, pos );
      if( pe_infl ) {
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pexp_inf->kids.pleft = pe_infl;
#if 0 // *****
	pexp_inf->ptype = pe_infl->ptype;
#endif
	if( pe_infl->mnemonic == MNC_RVALUE ) {
	  TYPE_CONS_PTR pty_int = NULL;
	  pty_int = alloc_type_cons( pos );
	  if( pty_int ) {
	    TYPE_SUBST_PTR psubst_u = NULL;
	    pty_int->type.ty = TY_INT;
	    if( ty_unify( &psubst_u, pe_infl->ptype, pty_int, pos ) ) {
	      TYPE_ENV_PTR penv_unif = NULL;
	      TYPE_CONS_PTR pty_infl_su = NULL;
	      assert( psubst_u );
	      pty_infl_su = ty_subst( psubst_u, pe_infl->ptype, pos );
	      assert( pty_infl_su );
	      assert( pty_infl_su->type.ty == TY_INT );
#if 0 // ******
	      pe_infl->ptype = pty_infl_su; // !!!!!
	      pexp_inf->ptype = pe_infl->ptype;
#else
	      pexp_inf->ptype = pty_infl_su;
#endif
	      *ppsubst = comp_subst( psubst_u, psubst_l, pos );
	      penv_unif = dup_env( penv_infl, pos );
	      assert( penv_unif );
	      *ppenv = env_subst( penv_unif, psubst_u, pos );
	      ptychk_res->reason = TYCON_WELLTYPED;
	    } else {
	      const char *errmsg = "wrong type for decrement operation.";
	      ptychk_res->reason = TYCON_UNAEXPR_TYPEMISMATCH;
	      ptychk_res->err_lv = COMP_ERROR_FATAL;
	      ptychk_res->pexpr = pexp_inf;
	      ptychk_res->errmsg = find_literal( errmsg, pos );
	      pexp_inf = NULL;
	    }
	  } else
	    goto memlack;
	} else {
	  const char *errmsg = "memory object is requred as decrement operation.";
	  ptychk_res->reason = TYCON_UNAEXPR_ILLOPERAND;
	  ptychk_res->err_lv = COMP_ERROR_FATAL;
	  ptychk_res->pexpr = pexp_inf;
	  ptychk_res->errmsg = find_literal( errmsg, pos );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
#else
    goto tyinf_incr;
#endif
  case MNC_PREINCR:
    assert( EXAM_PREINCR_EXPR( pexpr ) );
    goto tyinf_incr;
  case MNC_PSTINCR:
    assert( EXAM_PSTINCR_EXPR( pexpr ) );
  tyinf_incr:
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
#if 0 // *****
      if( pexpr->mnemonic == MNC_PSTINCR )
	pexp_inf->mnemonic = MNC_PSTINCR;
      else {
	assert( pexpr->mnemonic == MNC_PREINCR );
	pexp_inf->mnemonic = MNC_PREINCR;
      }
#else
      assert( (pexpr->mnemonic == MNC_PREDECR) ||
	      (pexpr->mnemonic == MNC_PSTDECR) ||
	      (pexpr->mnemonic == MNC_PREINCR) ||
	      (pexpr->mnemonic == MNC_PSTINCR) );
      pexp_inf->mnemonic = pexpr->mnemonic;
#endif
      pexp_inf->kids = pexpr->kids;
      assert( pexp_inf->kids.pleft );
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexp_inf->kids.pleft, pos );
      if( pe_infl ) {
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pexp_inf->kids.pleft = pe_infl;
#if 0 // *****
	pexp_inf->ptype = pe_infl->ptype;
#endif
	if( pe_infl->mnemonic == MNC_RVALUE ) {
	  TYPE_CONS_PTR pty_int = NULL;
	  pty_int = alloc_type_cons( pos );
	  if( pty_int ) {
	    TYPE_SUBST_PTR psubst_u = NULL;
	    pty_int->type.ty = TY_INT;
	    if( ty_unify( &psubst_u, pe_infl->ptype, pty_int, pos ) ) {
	      TYPE_ENV_PTR penv_unif = NULL;
	      TYPE_CONS_PTR pty_infl_su = NULL;
	      assert( psubst_u );
	      pty_infl_su = ty_subst( psubst_u, pe_infl->ptype, pos );
	      assert( pty_infl_su );
	      assert( pty_infl_su->type.ty == TY_INT );
#if 0 // *****
	      pe_infl->ptype = pty_infl_su;
	      pexp_inf->ptype = pe_infl->ptype;
#else
	      pexp_inf->ptype = pty_infl_su;
#endif	      
	      penv_unif = dup_env( penv_infl, pos );
	      assert( penv_unif );
	      *ppenv = env_subst( penv_unif, psubst_u, pos );
	      assert( *ppenv );
	      *ppsubst = comp_subst( psubst_u, psubst_l, pos );
	      assert( *ppsubst );
	      ptychk_res->reason = TYCON_WELLTYPED;
	    } else {
	      const char *errmsg = "wrong type for increment operation.";
	      ptychk_res->reason = TYCON_UNAEXPR_TYPEMISMATCH;
	      ptychk_res->err_lv = COMP_ERROR_FATAL;
	      ptychk_res->pexpr = pexp_inf;
	      ptychk_res->errmsg = find_literal( errmsg, pos );
	      pexp_inf = NULL;
	    }
	  } else
	    goto memlack;
	} else {
	  const char *errmsg = "memory object is requred as increment operation.";
	  ptychk_res->reason = TYCON_UNAEXPR_ILLOPERAND;
	  ptychk_res->err_lv = COMP_ERROR_FATAL;
	  ptychk_res->pexpr = pexp_inf;
	  ptychk_res->errmsg = find_literal( errmsg, pos );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
#if 0 // *****
  case MNC_MUL:
    assert( EXAM_MUL_EXPR( pexpr ) );
    goto tyinf_binexpr;
  case MNC_ADD:
    assert( EXAM_ADD_EXPR( pexpr ) );
    goto tyinf_binexpr;
  case MNC_SUB:
    assert( EXAM_SUB_EXPR( pexpr ) );
  tyinf_binexpr:
    assert( (pexpr->mnemonic == MNC_MUL) ||
	    (pexpr->mnemonic == MNC_ADD) ||
	    (pexpr->mnemonic == MNC_SUB) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = pexpr->mnemonic;
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexpr->kids.pleft, pos );
      if( pe_infl ) {
	TYPE_ENV_PTR penv_infr = penv_infl;
	TYPE_SUBST_PTR psubst_r = NULL;
	EXPR_CONS_PTR pe_infr = NULL;
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pe_infr = ty_infer( ptychk_res, &psubst_r, &penv_infr, pexpr->kids.pright, pos );
	if( pe_infr ) {
	  TYPE_SUBST_PTR psubst_u = NULL;
	  TYPE_CONS_PTR pty_infl_sr = NULL;
	  assert( pe_infr->ptype );
	  assert( psubst_r );
	  assert( penv_infr );
	  pexp_inf->kids.pright = pe_infr;
	  pexp_inf->kids.pleft = pe_infl;
	  pty_infl_sr = ty_subst( psubst_r, pe_infl->ptype, pos );
	  assert( pty_infl_sr );
	  pexp_inf->ptype = pty_infl_sr; // !!!!!
	  if( ty_unify( &psubst_u, pty_infl_sr, pe_infr->ptype, pos ) ) {
	    TYPE_CONS_PTR pty_infl_su = NULL;
	    TYPE_CONS_PTR pty_infr_su = NULL;
	    TYPE_CONS_PTR pty_int = NULL;
	    assert( psubst_u );
	    pty_infl_su = ty_subst( psubst_u, pty_infl_sr, pos );
	    assert( pty_infl_su );
	    pty_infr_su = ty_subst( psubst_u, pe_infr->ptype, pos );
	    assert( pty_infr_su );
	    (pexp_inf->kids.pright)->ptype = pty_infr_su;
	    (pexp_inf->kids.pleft)->ptype = pty_infl_su;
	    pexp_inf->ptype = pty_infl_su;
	    pty_int = alloc_type_cons( pos );
	    if( pty_int ) {
	      TYPE_SUBST_PTR psubst_int = NULL;
	      pty_int->type.ty = TY_INT;
	      if( ty_unify( &psubst_int, pty_infl_su, pty_int, pos ) ) {
 		TYPE_ENV_PTR penv_unif = NULL;
		TYPE_SUBST_PTR psubst_env = NULL;
		TYPE_CONS_PTR pty_infl_sint = NULL;
		TYPE_CONS_PTR pty_infr_sint = NULL;
		assert( psubst_int );
		pty_infl_sint = ty_subst( psubst_int, pty_infl_su, pos );
		assert( pty_infl_sint );
		pty_infr_sint = ty_subst( psubst_int, pty_infr_su, pos );
		assert( pty_infr_sint );
		(pexp_inf->kids.pright)->ptype = pty_infr_sint;
		(pexp_inf->kids.pleft)->ptype = pty_infl_sint;
		pexp_inf->ptype = pty_infl_sint;
		assert( (pexp_inf->ptype)->type.ty == TY_INT );
		psubst_env = comp_subst( psubst_int, psubst_u, pos );
		assert( psubst_env );
		penv_unif = dup_env( penv_infr, pos );
		assert( penv_unif );
		*ppenv = env_subst( penv_unif, psubst_env, pos );
		assert( *ppenv );
		*ppsubst = comp_subst( psubst_env, comp_subst( psubst_r, psubst_l, pos ), pos );
		assert( *ppsubst );
	      } else {
		const char *errmsg = "wrong type for binary operation.";
		ptychk_res->reason = TYCON_BINEXPR_TYPEMISMATCH;
		ptychk_res->pexpr = pexp_inf;
		ptychk_res->errmsg = find_literal( errmsg, pos );
		pexp_inf = NULL;
	      }
	    } else
	      goto memlack;
	  } else {
	    const char *errmsg = "type inconsistency in binary expression operands.";
	    ptychk_res->reason = TYCON_BINEXPR_TYPEMISMATCH;
	    ptychk_res->pexpr = pexp_inf;
	    ptychk_res->errmsg = find_literal( errmsg, pos );
	    pexp_inf = NULL;
	  }
	} else {
	  ERRMSG_SUPPRESS( ptychk_res );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
  case MNC_DIV:
    assert( EXAM_DIV_EXPR( pexpr ) );
    break;
#else
  case MNC_MUL:
    assert( EXAM_MUL_EXPR( pexpr ) );
    goto tyinf_binexpr;
  case MNC_ADD:
    assert( EXAM_ADD_EXPR( pexpr ) );
    goto tyinf_binexpr;
  case MNC_SUB:
    assert( EXAM_SUB_EXPR( pexpr ) );
    goto tyinf_binexpr;
  case MNC_DIV:
    assert( EXAM_DIV_EXPR( pexpr ) );
  tyinf_binexpr:
    assert( (pexpr->mnemonic == MNC_MUL) ||
	    (pexpr->mnemonic == MNC_ADD) ||
	    (pexpr->mnemonic == MNC_SUB) ||
	    (pexpr->mnemonic == MNC_DIV) );
    pexp_inf = alloc_expr_cons( pos );
    if( pexp_inf ) {
      TYPE_ENV_PTR penv_infl = *ppenv;
      TYPE_SUBST_PTR psubst_l = NULL;
      EXPR_CONS_PTR pe_infl = NULL;
      pexp_inf->pos = pos;
      pexp_inf->mnemonic = pexpr->mnemonic;
      pe_infl = ty_infer( ptychk_res, &psubst_l, &penv_infl, pexpr->kids.pleft, pos );
      if( pe_infl ) {
	TYPE_ENV_PTR penv_infr = penv_infl;
	TYPE_SUBST_PTR psubst_r = NULL;
	EXPR_CONS_PTR pe_infr = NULL;
	assert( pe_infl->ptype );
	assert( psubst_l );
	assert( penv_infl );
	pe_infr = ty_infer( ptychk_res, &psubst_r, &penv_infr, pexpr->kids.pright, pos );
	if( pe_infr ) {
	  TYPE_SUBST_PTR psubst_u = NULL;
	  TYPE_CONS_PTR pty_infl_sr = NULL;
	  assert( pe_infr->ptype );
	  assert( psubst_r );
	  assert( penv_infr );
	  pexp_inf->kids.pright = pe_infr;
	  pexp_inf->kids.pleft = pe_infl;
	  pty_infl_sr = ty_subst( psubst_r, pe_infl->ptype, pos );
	  assert( pty_infl_sr );
#if 0 // *****
	  pexp_inf->ptype = pty_infl_sr; // !!!!!
#endif
	  if( ty_unify( &psubst_u, pty_infl_sr, pe_infr->ptype, pos ) ) {
	    TYPE_CONS_PTR pty_infl_su = NULL;
#if 0 // *****
	    TYPE_CONS_PTR pty_infr_su = NULL;
#endif
	    TYPE_CONS_PTR pty_int = NULL;
	    assert( psubst_u );
	    pty_infl_su = ty_subst( psubst_u, pty_infl_sr, pos );
	    assert( pty_infl_su );
#if 0 // *****
	    pty_infr_su = ty_subst( psubst_u, pe_infr->ptype, pos );
	    assert( pty_infr_su );
	    (pexp_inf->kids.pright)->ptype = pty_infr_su; // !!!!!
	    (pexp_inf->kids.pleft)->ptype = pty_infl_su; // !!!!!
	    pexp_inf->ptype = pty_infl_su; // !!!!!
#endif
	    pty_int = alloc_type_cons( pos );
	    if( pty_int ) {
	      TYPE_SUBST_PTR psubst_int = NULL;
	      pty_int->type.ty = TY_INT;
	      if( ty_unify( &psubst_int, pty_infl_su, pty_int, pos ) ) {
 		TYPE_ENV_PTR penv_unif = NULL;
		TYPE_SUBST_PTR psubst_env = NULL;
		TYPE_CONS_PTR pty_infl_sint = NULL;
#if 0 // *****
		TYPE_CONS_PTR pty_infr_sint = NULL;
#endif
		assert( psubst_int );
		pty_infl_sint = ty_subst( psubst_int, pty_infl_su, pos );
		assert( pty_infl_sint );
#if 0 // *****
		pty_infr_sint = ty_subst( psubst_int, pty_infr_su, pos );
		assert( pty_infr_sint );
		(pexp_inf->kids.pright)->ptype = pty_infr_sint;
		(pexp_inf->kids.pleft)->ptype = pty_infl_sint;
#endif
		pexp_inf->ptype = pty_infl_sint;
		assert( (pexp_inf->ptype)->type.ty == TY_INT );
		psubst_env = comp_subst( psubst_int, psubst_u, pos );
		assert( psubst_env );
		penv_unif = dup_env( penv_infr, pos );
		assert( penv_unif );
		*ppenv = env_subst( penv_unif, psubst_env, pos );
		assert( *ppenv );
		*ppsubst = comp_subst( psubst_env, comp_subst( psubst_r, psubst_l, pos ), pos );
		assert( *ppsubst );
		ptychk_res->reason = TYCON_WELLTYPED;
	      } else {
		const char *errmsg = "wrong type for binary operation.";
		ptychk_res->reason = TYCON_BINEXPR_TYPEMISMATCH;
		ptychk_res->err_lv = COMP_ERROR_FATAL;
		ptychk_res->pexpr = pexp_inf;
		ptychk_res->errmsg = find_literal( errmsg, pos );
		pexp_inf = NULL;
	      }
	    } else
	      goto memlack;
	  } else {
	    const char *errmsg = "type inconsistency in binary expression operands.";
	    ptychk_res->reason = TYCON_BINEXPR_TYPEMISMATCH;
	    ptychk_res->err_lv = COMP_ERROR_FATAL;
	    ptychk_res->pexpr = pexp_inf;
	    ptychk_res->errmsg = find_literal( errmsg, pos );
	    pexp_inf = NULL;
	  }
	} else {
	  ERRMSG_SUPPRESS( ptychk_res );
	  pexp_inf = NULL;
	}
      } else {
	ERRMSG_SUPPRESS( ptychk_res );
	pexp_inf = NULL;
      }
    } else
      goto memlack;
    break;
#endif
  case MNC_LIST:
    break;
  case MNC_CONST:
    assert( EXAM_CONST_EXPR( pexpr ) );
    pexp_inf = pexpr;
    break;
  case END_OF_MNEMONIC_CODE:
    /* fall thru. */
  default:
    break;
  }
  if( pexp_inf ) {
    assert( pexp_inf->ptype );
    if( ! *ppsubst ) {
      *ppsubst = alloc_type_subst( pos );
      if( ! *ppsubst )
      memlack:
	ath_abort( pos, ABORT_MEMLACK );
    }
  }
  assert( *ppenv );
  return pexp_inf;
}

EXPR_CONS_PTR tychk_expr ( TYCHK_RESULT_DESC_PTR ptychk_res, TYPE_SUBST_PTR *ppsubst,
			   TYPE_ENV_PTR *ppenv, EXPR_CONS_PTR pexpr, SRC_POS_C pos ) {
  EXPR_CONS_PTR pe_inf = NULL;
  assert( ptychk_res );
  assert( ppsubst );
  assert( *ppsubst );
  assert( ppenv );
  assert( *ppenv );
  assert( pexpr );
  
  pe_inf = ty_infer( ptychk_res, ppsubst, ppenv, pexpr, pos );
  if( ! pe_inf ) {
    assert( ptychk_res->reason != TYCON_WELLTYPED );
    pexpr->ptype = alloc_type_cons( pos );
    if( pexpr->ptype ) {
      (pexpr->ptype)->type.ty = EXPR_DEFAULT_TYPE;
      pe_inf = pexpr;
    } else
      ath_abort( pos, ABORT_MEMLACK );
  }
  assert( pe_inf );
  if( ptychk_res->reason != TYCON_WELLTYPED ) {
    ERRMSG_TYCON_MISMATCH( ptychk_res, COMP_ERROR_FATAL, pos, NOAUXMSG_TYCON_MISMATCH );
  }
  return pe_inf;
}

#if 0 // *****
TYPE_CONS_PTR tyinf_decl_proc ( PROC_ATTRIB_PTR pproc_attr, SRC_POS_C pos ) {
  assert( pproc_attr );
  if( pproc_attr->stmts.phead ) {
    STATEMENT_PTR pst_last = pproc_attr->stmts.plast;
    assert( pproc_attr->stmts.plast );
    if( pst_last->sort == STMT_RETURN ) {
      if( pst_last->u.pexpr ) {
	EXPR_CONS_PTR pe_ret = NULL;
	pe_ret = alloc_expr_cons( pos );
	if( pe_ret ) {
	  TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
	  TYPE_SUBST_PTR psubst = NULL;
	  EXPR_CONS_PTR pretexp_inf = NULL;
	  pe_ret->pos = pos;
	  pe_ret->mnemonic = MNC_RET;
	  pe_ret->kids.pleft = pst_last->u.pexpr;
	  pe_ret->kids.body.refaddr.pproc = pproc_attr;
	  pretexp_inf = ty_infer( &tychk_res, &psubst, &pst_last->penv, pe_ret, pos );
	  if( pretexp_inf ) {
	    assert( EXAM_RET_EXPR( pretexp_inf ) );
	    assert( pretexp_inf->ptype );
	    (pproc_attr->stmts.plast)->u.pexpr = pretexp_inf->kids.pleft;
	    pproc_attr->ptype = pretexp_inf->ptype;
	  }
	} else
	  ath_abort( pos, ABORT_MEMLACK );
      }
    }
  } else
    assert( ! pproc_attr->stmts.plast );
  return pproc_attr->ptype;
}
#else
#if 0 // *****
TYPE_CONS_PTR tyinf_decl_proc ( TYCHK_RESULT_DESC_PTR ptychk_res, TYPE_SUBST_PTR *ppsubst,
				PROC_ATTRIB_PTR pproc_attr, SRC_POS_C pos ) {
  assert( ptychk_res );
  assert( ppsubst );
  assert( pproc_attr );
  if( pproc_attr->stmts.phead ) {
    STATEMENT_PTR pst_last = pproc_attr->stmts.plast;
    assert( pproc_attr->stmts.plast );
    if( pst_last->sort == STMT_RETURN ) {
      if( pst_last->u.pexpr ) {
	EXPR_CONS_PTR pe_ret = NULL;
	pe_ret = alloc_expr_cons( pos );
	if( pe_ret ) {
	  EXPR_CONS_PTR pretexp_inf = NULL;
	  pe_ret->pos = pos;
	  pe_ret->mnemonic = MNC_RET;
	  pe_ret->kids.pleft = pst_last->u.pexpr;
	  pe_ret->kids.body.refaddr.pproc = pproc_attr;
	  pretexp_inf = ty_infer( ptychk_res, ppsubst, &pst_last->penv, pe_ret, pos );
	  if( pretexp_inf ) {
	    assert( EXAM_RET_EXPR( pretexp_inf ) );
	    assert( pretexp_inf->ptype );
	    (pproc_attr->stmts.plast)->u.pexpr = pretexp_inf->kids.pleft;
	    pproc_attr->ptype = pretexp_inf->ptype;
	  }
	} else
	  ath_abort( pos, ABORT_MEMLACK );
      }
    }
  } else
    assert( ! pproc_attr->stmts.plast );
  return pproc_attr->ptype;
}
#endif
#endif

#if 0 // *****
TYPE_CONS_PTR tyinf_decl_var ( TYCHK_RESULT_DESC_PTR ptychk_res, TYPE_SUBST_PTR *ppsubst,
			       TYPE_ENV_PTR *ppenv, VAR_ATTRIB_PTR pvar_attr, SRC_POS_C pos ) {
  EXPR_CONS_PTR pty_inf = NULL;
  EXPR_CONS_PTR pe_lval = NULL;
  TYPE_CONS_PTR r = NULL;
  assert( ptychk_res );
  assert( ppsubst );
  assert( ppenv );
  assert( pvar_attr );
  assert( pvar_attr->ident );
  assert( pvar_attr->ptype );
  
  pe_lval = alloc_expr_cons( pos );
  if( pe_lval ) {
    pe_lval->pos = pos;
    pe_lval->mnemonic = MNC_LVALUE;
    pe_lval->kids.pleft = NULL;
    pe_lval->kids.pright = NULL;
#if 0 // *****
    pe_lval->kids.body.refaddr.var = *pvar_attr;
#else
    pe_lval->kids.body.refaddr.pvar = pvar_attr;
#endif
    if( pvar_attr->opts.var_decl.pinitializer ) {
      EXPR_CONS_PTR pe_asgn = NULL;
      pe_asgn = alloc_expr_cons( pos );
      if( pe_asgn ) {
	pe_asgn->pos = pos;
	pe_asgn->mnemonic = MNC_ASGN;
	pe_asgn->kids.pleft = pe_lval;
	pe_asgn->kids.pright = pvar_attr->opts.var_decl.pinitializer;
	pty_inf = ty_infer( ptychk_res, ppsubst, ppenv, pe_asgn, pos );
	if( pty_inf ) {
	  assert( EXAM_ASGN_EXPR( pty_inf ) );
	  assert( EXAM_LVALUE_EXPR( pty_inf->kids.pleft ) );
	  assert( pty_inf->ptype );
	  pvar_attr->ptype = pty_inf->ptype;
	  pvar_attr->opts.var_decl.pinitializer = pty_inf->kids.pright;
	} else {
	  /* type error in variable declaration with its initialization. */
	  ;
	}
      } else
	goto failed_memalloc;
    } else {
      pty_inf = ty_infer( ptychk_res, ppsubst, ppenv, pe_lval, pos );
      if( pty_inf ) {
	assert( EXAM_LVALUE_EXPR( pty_inf ) );
	assert( pty_inf->ptype );
	pvar_attr->ptype = pty_inf->ptype;
      } else {
	/* type error on variable declaration with no initialization. */
	;
      }
    }
    r = pvar_attr->ptype;
  } else
  failed_memalloc:
    ath_abort( pos, ABORT_MEMLACK );
  return r;
}
#else
TYPE_CONS_PTR tyinf_decl_var ( TYCHK_RESULT_DESC_PTR ptychk_res, TYPE_SUBST_PTR *ppsubst,
			       TYPE_ENV_PTR *ppenv, VAR_ATTRIB_PTR pvar_attr, SRC_POS_C pos ) {
  EXPR_CONS_PTR pty_inf = NULL;
  EXPR_CONS_PTR pe_lval = NULL;
  TYPE_CONS_PTR r = NULL;
  assert( ptychk_res );
  assert( ppsubst );
  assert( ppenv );
  assert( pvar_attr );
  assert( pvar_attr->ident );
  assert( pvar_attr->ptype );
  
  ty_curve( pvar_attr->ptype, pos );
  env_add( *ppenv, pvar_attr, pos );
  assert( *ppenv );
  assert( env_lkup( *ppenv, pvar_attr->ident ) );
  pe_lval = alloc_expr_cons( pos );
  if( pe_lval ) {
    pe_lval->pos = pos;
    pe_lval->mnemonic = MNC_LVALUE;
    pe_lval->kids.pleft = NULL;
    pe_lval->kids.pright = NULL;
#if 0 // *****
    pe_lval->kids.body.refaddr.var = *pvar_attr;
#else
    pe_lval->kids.body.refaddr.pvar = pvar_attr;
#endif
    if( pvar_attr->opts.var_decl.pinitializer ) {
      EXPR_CONS_PTR pe_asgn = NULL;
      pe_asgn = alloc_expr_cons( pos );
      if( pe_asgn ) {
	pe_asgn->pos = pos;
	pe_asgn->mnemonic = MNC_ASGN;
	pe_asgn->kids.pleft = pe_lval;
	pe_asgn->kids.pright = pvar_attr->opts.var_decl.pinitializer;
	pty_inf = ty_infer( ptychk_res, ppsubst, ppenv, pe_asgn, pos );
	if( pty_inf ) {
	  assert( EXAM_ASGN_EXPR( pty_inf ) );
	  assert( EXAM_LVALUE_EXPR( pty_inf->kids.pleft ) );
	  assert( pty_inf->ptype );
	  pvar_attr->ptype = pty_inf->ptype;
	  pvar_attr->opts.var_decl.pinitializer = pty_inf->kids.pright;
	} else {
	  /* type error in variable declaration with its initialization. */
	  ;
	}
      } else
	goto failed_memalloc;
    } else {
      pty_inf = ty_infer( ptychk_res, ppsubst, ppenv, pe_lval, pos );
      if( pty_inf ) {
	assert( EXAM_LVALUE_EXPR( pty_inf ) );
	assert( pty_inf->ptype );
	pvar_attr->ptype = pty_inf->ptype;
      } else {
	/* type error on variable declaration with no initialization. */
	;
      }
    }
    r = pvar_attr->ptype;
  } else
  failed_memalloc:
    ath_abort( pos, ABORT_MEMLACK );
  return r;
}
#endif

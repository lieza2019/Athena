#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "athena.h"
#include "y.tab.h"

#if 0 // *****
TYPE_CONS_PTR tychk_decl_proc ( PROC_ATTRIB_PTR pproc, SRC_POS_C pos ) {
  TYPE_CONS_PTR pty_inf = NULL;
  assert( pproc );
  
  if( pproc->stmts.phead ) {
    STATEMENT_PTR pst_last = pproc->stmts.plast;
    assert( pproc->stmts.plast );
    if( pst_last->sort == STMT_RETURN ) {
      if( pst_last->u.pexpr ) {
	TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
	TYPE_SUBST_PTR psubst = NULL;
	pty_inf = tyinf_decl_proc( &tychk_res, &psubst, pproc, pos );
	if( pty_inf )
	  pproc->ptype = pty_inf;
      } else {
	;
      }
    } else {
      ;
    }
  } else {
    assert( ! pproc->stmts.plast );
    ;
  }
  return pproc->ptype;
}
#else
TYPE_CONS_PTR tychk_decl_proc ( PROC_ATTRIB_PTR pproc_attr, SRC_POS_C pos ) {
  assert( pproc_attr );
  
  if( pproc_attr->stmts.phead ) {
    STATEMENT_PTR pst_last = pproc_attr->stmts.plast;
    assert( pproc_attr->stmts.plast );
    if( pst_last->sort == STMT_RETURN ) {
      if( pst_last->u.pexpr ) {
	TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
	TYPE_SUBST_PTR psubst = NULL;
	EXPR_CONS_PTR prete_inf = NULL;
	prete_inf =  tyinf_decl_proc( &tychk_res, &psubst, &pst_last->penv,
				      pproc_attr, pst_last->u.pexpr, pos );
	if( prete_inf ) {
	  assert( prete_inf->ptype );
	  assert( pproc_attr->stmts.plast );
	  (pproc_attr->stmts.plast)->u.pexpr = prete_inf;
	  pproc_attr->ptype = prete_inf->ptype;
	}
      } else {
	;
      }
    } else {
      ;
    }
  } else {
    assert( ! pproc_attr->stmts.plast );
    ;
  }
  return pproc_attr->ptype;
}
#endif

static void reveal_env ( TYPE_ENV_PTR penv_stmt ) {
  TYPE_ENV_PTR penv = penv_stmt;
  while( penv ) {
    TYENV_ELEM_PTR pelem = penv->pmappings;
    while( pelem ) {
      assert( pelem->u.var.v.ident );
      assert( pelem->u.var.v.ptype );
      assert( pelem->u.var.plnk_symtbl );
      (pelem->u.var.plnk_symtbl)->ptype = pelem->u.var.v.ptype;
      pelem = pelem->pnext;
    }
    penv = penv->uplink;
  }
}

#if 0 // *****
TYPE_CONS_PTR tychk_decl_var ( STATEMENT_PTR pstmt, SRC_POS_C pos ) {
  TYPE_CONS_PTR r = NULL;
  TYPE_ENV_PTR pe_vardecl = NULL;
  assert( pstmt );
  assert( pstmt->sort == STMT_DECL_VAR );
  assert( pstmt->u.pdecl );
  assert( (pstmt->u.pdecl)->kind == DECL_VAR );
  assert( (pstmt->u.pdecl)->u.variable.pvar );
  
  pe_vardecl = alloc_type_env( pos );
  if( pe_vardecl ) {
    TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
    TYPE_SUBST_PTR psubst = NULL;
    if( statements.plast ) {
      assert( statements.phead );
      env_link( statements.plast->penv, pe_vardecl );
    } else
      assert( ! statements.phead );
    pstmt->penv = pe_vardecl;
#if 1 // *****
    pe_vardecl->pstmt = pstmt;
#endif
    assert( (pstmt->u.pdecl->u.variable.pvar)->ident );
    assert( (pstmt->u.pdecl->u.variable.pvar)->ptype );
    ty_curve( (pstmt->u.pdecl->u.variable.pvar)->ptype, pos );
#if 0 // *****
    env_add( pstmt->penv, pstmt->u.pdecl, pos );
#else
    env_add( pstmt->penv, (pstmt->u.pdecl)->u.variable.pvar, pos );
#endif
    assert( pstmt->penv );
    assert( env_lkup( pstmt->penv, (pstmt->u.pdecl->u.variable.pvar)->ident ) );
    r = tyinf_decl_var( &tychk_res, &psubst, &pstmt->penv, (pstmt->u.pdecl)->u.variable.pvar, pos );
    assert( psubst );
    assert( pstmt->penv );
    if( r ) {
      if( tychk_res.reason != TYCON_WELLTYPED ) {
	ERRMSG_TYCON_MISMATCH( &tychk_res, COMP_ERROR_FATAL, pos, NOAUXMSG_TYCON_MISMATCH );
      }
      reveal_env( pstmt->penv );
#if 1 // for use of temporal debugging.
      {
	const char *var_id = "a";
	SYM_ENTITY_PTR psym = NULL;
	TYPE_ENV_PTR pev = pstmt->penv;
	BOOL found = FALSE;
	while( pev ) {
	  TYENV_ELEM_PTR pe = pev->pmappings;
	  while( pe ) {
	    if( strcmp( pe->u.var.v.ident, var_id ) == 0 ) {
	      found = TRUE;
	      break;
	    }
	    pe = pe->pnext;
	  }
	  if( !found )
	    pev = pev->uplink;
	  else
	    break;
	}
	if( found ) {
	  psym = find_symbol( var_id );
	  if( psym ) {
	    assert( TRUE );
	  }
	}
      }
#endif
    }
  } else
    ath_abort( pos, ABORT_MEMLACK );
  return r;
}
#else
TYPE_CONS_PTR tychk_decl_var ( STATEMENT_PTR pstmt, SRC_POS_C pos ) {
  TYPE_CONS_PTR pty_declvar = NULL;
  TYPE_ENV_PTR pe_vardecl = NULL;
  assert( pstmt );
  assert( pstmt->sort == STMT_DECL_VAR );
  assert( pstmt->u.pdecl );
  assert( (pstmt->u.pdecl)->kind == DECL_VAR );
  assert( (pstmt->u.pdecl)->u.variable.pvar );
  
  pe_vardecl = alloc_type_env( pos );
  if( pe_vardecl ) {
    TYCHK_RESULT_DESC tychk_res = { TYCON_WELLTYPED };
    TYPE_SUBST_PTR psubst = NULL;
    if( statements.plast ) {
      assert( statements.phead );
      env_link( statements.plast->penv, pe_vardecl );
    } else
      assert( ! statements.phead );
    pstmt->penv = pe_vardecl;
#if 1 // *****
    pe_vardecl->pstmt = pstmt;
#endif
    assert( (pstmt->u.pdecl->u.variable.pvar)->ident );
    assert( (pstmt->u.pdecl->u.variable.pvar)->ptype );

    /* below are moved to tyinf_decl_var() in tychk.c, to make it sharable with other process. */
#if 0 // *****
    ty_curve( (pstmt->u.pdecl->u.variable.pvar)->ptype, pos );
#if 0 // *****
    env_add( pstmt->penv, pstmt->u.pdecl, pos );
#else
    env_add( pstmt->penv, (pstmt->u.pdecl)->u.variable.pvar, pos );
#endif
    assert( pstmt->penv );
    assert( env_lkup( pstmt->penv, (pstmt->u.pdecl->u.variable.pvar)->ident ) );
#endif
    
    pty_declvar = tyinf_decl_var( &tychk_res, &psubst, &pstmt->penv,
				  (pstmt->u.pdecl)->u.variable.pvar, pos );
    assert( psubst );
    assert( pstmt->penv );
    if( pty_declvar ) {
      if( tychk_res.reason != TYCON_WELLTYPED ) {
	ERRMSG_TYCON_MISMATCH( &tychk_res, COMP_ERROR_FATAL, pos, NOAUXMSG_TYCON_MISMATCH );
      }
      reveal_env( pstmt->penv );
#if 1 // for use of temporal debugging.
      {
	const char *var_id = "a";
	SYM_ENTITY_PTR psym = NULL;
	TYPE_ENV_PTR pev = pstmt->penv;
	BOOL found = FALSE;
	while( pev ) {
	  TYENV_ELEM_PTR pe = pev->pmappings;
	  while( pe ) {
	    if( strcmp( pe->u.var.v.ident, var_id ) == 0 ) {
	      found = TRUE;
	      break;
	    }
	    pe = pe->pnext;
	  }
	  if( !found )
	    pev = pev->uplink;
	  else
	    break;
	}
	if( found ) {
	  psym = find_symbol( var_id );
	  if( psym ) {
	    assert( TRUE );
	  }
	}
      }
#endif
    }
  } else
    ath_abort( pos, ABORT_MEMLACK );
  return pty_declvar;
}
#endif

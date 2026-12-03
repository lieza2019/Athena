#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "athena.h"

DECLARATIONS declarations;

void err_redef ( DECLARATION_PTR pdecl, SRC_POS_C pos ) {    
  SRCPOS_T row = -1;
  SRCPOS_T col = -1;
  assert( pdecl );
  
  switch( pdecl->kind ) {
  case DECL_PROC:
    assert( pdecl->u.procedure.pproc );
    assert( (pdecl->u.procedure.pproc)->pos.row > 0 );
    assert( (pdecl->u.procedure.pproc)->pos.col > 0 );
    row = (pdecl->u.procedure.pproc)->pos.row;
    col = (pdecl->u.procedure.pproc)->pos.col;
    break;
  case DECL_VAR:
    assert( pdecl->u.variable.pvar );
    assert( (pdecl->u.variable.pvar)->pos.row > 0 );
    assert( (pdecl->u.variable.pvar)->pos.col > 0 );
    row = (pdecl->u.variable.pvar)->pos.row;
    col = (pdecl->u.variable.pvar)->pos.col;
    break;
  case END_OF_DECL_KIND:
    /* fall thru. */
  default:
    assert( FALSE );
  }
  printf( "(%d, %d): symbol %s redefinition previous at (%d, %d).\n", pos.row, pos.col,
	  pdecl->ident, row, col );
}

void err_nodef ( const char *ident, SRC_POS_C pos ) {
  assert( ident );
  assert( pos.row > 0 );
  assert( pos.col > 0 );
  printf( "(%d, %d): symbol %s has no definition.\n", pos.row, pos.col, ident );
}

static struct {
  struct {
    VAR_ATTRIB_PTR pavail;
    VAR_ATTRIB_PTR palive;
  } var;
} varattr_alloc_manage;
VAR_ATTRIB_PTR alloc_var_attr ( SRC_POS_C pos ) {
  VAR_ATTRIB_PTR pattr = NULL;
  
  pattr = (VAR_ATTRIB_PTR)alloc_node( (ALLOC_NODE_LINKS_PTR *)&varattr_alloc_manage.var.pavail,
				      (ALLOC_NODE_LINKS_PTR *)&varattr_alloc_manage.var.palive,
				      sizeof(VAR_ATTRIB), NUM_VARATTR_VAR_PAR_ALLOC, pos );
  return pattr;
}

void free_var_addr ( VAR_ATTRIB_PTR pvattr ) {
  if( pvattr ) {
    free_node ( (ALLOC_NODE_LINKS_PTR *)&varattr_alloc_manage.var.pavail,
		(ALLOC_NODE_LINKS_PTR *)&varattr_alloc_manage.var.palive,
		(ALLOC_NODE_LINKS_PTR)pvattr );
  }
}

#if 0 // *****
BOOL decl_var ( DECLARATION_PTR *ppdecl, VAR_ATTRIB_PTR pvar_attr, SRC_POS_C pos ) {
  BOOL redef = FALSE;
  SYMTBL_ENTRY_PTR psym = NULL;
  assert( ppdecl );
  assert( pvar_attr ); 
  assert( pvar_attr->ptype );
  
  *ppdecl = NULL;
  psym = new_memarea( sizeof(SYMTBL_ENTRY) );
  if( psym ) {
    psym->ident = pvar_attr->ident;
    psym->entity.kind = SYM_DECL;
    psym->entity.u.decl.pos = pos;
    psym->entity.u.decl.ident = pvar_attr->ident;
    psym->entity.u.decl.kind = DECL_VAR;
    psym->entity.u.decl.u.variable.pvar = pvar_attr;
    psym->passoc = NULL;
    psym->pnext = NULL;
    {
      SYMTBL_ENTRY_PTR ps = NULL;
      ps = reg_symbol( psym );
      assert( ps );
      assert( strcmp( ps->ident, pvar_attr->ident ) == 0 );
      if( ps == psym ) {
	assert( ps->entity.kind == SYM_DECL );
	assert( ps->entity.u.decl.kind == DECL_VAR );
	assert( CMP_SRCPOS( ps->entity.u.decl.pos, pvar_attr->pos ) );
      } else {
	redef = TRUE;
	// and release unused psym, here.
      }
      *ppdecl = &ps->entity.u.decl;
    }
  } else
    ath_abort( pos, ABORT_MEMLACK );
  assert( *ppdecl );
  assert( strcmp( (*ppdecl)->ident, pvar_attr->ident ) == 0 );
  return redef;
}
#else
DECLARATION_PTR decl_var ( DECLARATION_PTR *ppdecl, VAR_ATTRIB_PTR pvar_attr, SRC_POS_C pos ) {
  DECLARATION_PTR pd_reg = NULL;
  SYMTBL_ENTRY_PTR psym = NULL;
  assert( ppdecl );
  assert( pvar_attr ); 
  assert( pvar_attr->ptype );
  
  *ppdecl = NULL;
  psym = new_memarea( sizeof(SYMTBL_ENTRY) );
  if( psym ) {
    psym->ident = pvar_attr->ident;
    psym->entity.kind = SYM_DECL;
    psym->entity.u.decl.pos = pos;
    psym->entity.u.decl.ident = pvar_attr->ident;
    psym->entity.u.decl.kind = DECL_VAR;
    psym->entity.u.decl.u.variable.pvar = pvar_attr;
    psym->passoc = NULL;
    psym->pnext = NULL;
    {
      SYMTBL_ENTRY_PTR ps = NULL;
      ps = reg_symbol( psym );
      assert( ps );
      assert( strcmp( ps->ident, pvar_attr->ident ) == 0 );
#if 0 // *****
      if( ps == psym ) {
	assert( ps->entity.kind == SYM_DECL );
	assert( ps->entity.u.decl.kind == DECL_VAR );
	assert( CMP_SRCPOS( ps->entity.u.decl.pos, pvar_attr->pos ) );
      }
#else
      assert( (ps == psym) ? ((ps->entity.kind == SYM_DECL) &&
			      (ps->entity.u.decl.kind == DECL_VAR) &&
			      CMP_SRCPOS(ps->entity.u.decl.pos, pvar_attr->pos))
	      : TRUE );
#endif
      *ppdecl = &ps->entity.u.decl;
    }
    pd_reg = &psym->entity.u.decl;
  } else
    ath_abort( pos, ABORT_MEMLACK );
  assert( *ppdecl );
  assert( strcmp( (*ppdecl)->ident, pvar_attr->ident ) == 0 );
  return pd_reg;
}
#endif

static struct {
  struct {
    PROC_ATTRIB_PTR pavail;
    PROC_ATTRIB_PTR palive;
  } proc;
} procattr_alloc_manage;
PROC_ATTRIB_PTR alloc_proc_attr ( SRC_POS_C pos ) {
  PROC_ATTRIB_PTR pattr = NULL;
  pattr = (PROC_ATTRIB_PTR)alloc_node( (ALLOC_NODE_LINKS_PTR *)&procattr_alloc_manage.proc.pavail,
				       (ALLOC_NODE_LINKS_PTR *)&procattr_alloc_manage.proc.palive,
				       sizeof(PROC_ATTRIB), NUM_PROCATTR_VAR_PAR_ALLOC, pos );
  return pattr;
}

static struct {
  struct {
    DECLARATION_PTR pavail;
    DECLARATION_PTR palive;
  } decl;
} declattr_alloc_manage;
DECLARATION_PTR alloc_decl_attr ( SRC_POS_C pos ) {
  DECLARATION_PTR pattr = NULL;
  pattr = (DECLARATION_PTR)alloc_node( (ALLOC_NODE_LINKS_PTR *)&declattr_alloc_manage.decl.pavail,
				       (ALLOC_NODE_LINKS_PTR *)&declattr_alloc_manage.decl.palive,
				       sizeof(DECLARATION), NUM_DECLATTR_PAR_ALLOC, pos );
  return pattr;
}

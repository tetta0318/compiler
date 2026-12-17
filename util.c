#include "csua.h"
#include <stdio.h>
#include <string.h>

static CS_Compiler *current_compiler = NULL;

void cs_set_current_compiler(CS_Compiler *compiler) {
  current_compiler = compiler;
}

CS_Compiler *cs_get_current_compiler() { return current_compiler; }

DeclarationList *cs_chain_declaration_list(DeclarationList *dlist, Declaration *decl){
  DeclarationList *d = dlist;
  DeclarationList *list = cs_create_declaration_list(decl);
  if(!d)
    return list;
  while(d->next)
    d = d->next;
  d->next = list;
  return d;
}

static Declaration* search_decls_from_list(DeclarationList *dlist, const char *name) {
  for(; dlist; dlist = dlist->next) {
    if(!strcmp(dlist->decl->name, name)) {
      return dlist->decl;
    }
  }
  return NULL;
}

Declaration* cs_search_decl_in_block() {
  return NULL;
}

Declaration *cs_search_decl_grobal(const char *name) {
  CS_Compiler *compiler = cs_get_current_compiler();
  return search_decls_from_list(compiler->decl_list, name);
}

FunctionDeclaration *cs_search_function(const char *name) {
  CS_Compiler *compiler = cs_get_current_compiler();
  for(FunctionDeclarationList *f = compiler->func_list; f; f = f->next) {
    if(!strcmp(f->func->name, name)) {
      return f->func;
    }
  }
  return NULL;
}

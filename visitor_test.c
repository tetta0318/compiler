#include "csua.h"
#include <stdio.h>
#include <stdlib.h>

#include "MEM_module/MEM.h"
#include "visitor.h"

int main() {
  FILE *fin = fopen("tests/prog1.cs", "r");
  CS_Compiler *compiler = CS_create_compiler();
  CS_compile(compiler, fin);

  printf("-------------------\n");

  Visitor *visitor = create_treeview_visitor();
  MeanVisitor *mvisitor = create_mean_visitor();
  for (StatementList *l = compiler->stmt_list; l; l = l->next){
    traverse_stmt(l->stmt, visitor);
    traverse_stmt(l->stmt, (Visitor*)mvisitor);
  }

  show_mean_error(mvisitor);

  delete_visitor(visitor);
  delete_visitor((Visitor*)mvisitor);
  delete_storage();
  MEM_dump_memory();

  return 0;
}

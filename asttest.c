#include "csua.h"
#include <stdio.h>
#include <stdlib.h>

#include "MEM_module/MEM.h"

int main() {
  FILE *fin = fopen("tests/prog1.cs", "r");
  CS_Compiler *compiler = CS_create_compiler();
  CS_compile(compiler, fin);

  printf("-------------------\n");
  StatementList *stmt_list = compiler->stmt_list;
  ExpressionList *expr_list = compiler->expr_list;
  
  while(stmt_list) {
    printf("type = %d\n", stmt_list->stmt->type);
    stmt_list = stmt_list->next;
  }

  while (expr_list) {
    printf("kind = %d\n", expr_list->expression->kind);
    expr_list = expr_list->next;
  }

  fclose(fin);
  CS_delete_compiler(compiler);
  MEM_dump_memory();
  return 0;
}

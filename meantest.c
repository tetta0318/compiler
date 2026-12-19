#include "MEM_module/MEM.h"
#include "csua.h"
#include "visitor.h"
#include <stdio.h>
#include <stdlib.h>

// 意味解析をして、エラーがあれば表示、なければキャスト挿入後の木を表示する
int main(int argc, char *argv[]) {
  if (argc != 2) {
    printf("Usage: ./meant tests/filename.cs\n");
    return 1;
  }
  FILE *fin = fopen(argv[1], "r");
  if (fin == NULL) {
    printf("Cannot find file %s\n", argv[1]);
    return 1;
  }

  CS_Compiler *compiler = CS_create_compiler();
  CS_compile(compiler, fin);

  Visitor *visitor = create_treeview_visitor();
  MeanVisitor *mvisitor = create_mean_visitor();

  for (StatementList *l = compiler->stmt_list; l; l = l->next)
    traverse_stmt(l->stmt, (Visitor *)mvisitor);

  fprintf(stderr, "-------------------\n");
  int has_error = (mvisitor->check_log != NULL);
  if (has_error) {
    show_mean_error(mvisitor);
  } else {
    for (StatementList *l = compiler->stmt_list; l; l = l->next)
      traverse_stmt(l->stmt, visitor);
  }

  fclose(fin);
  delete_visitor(visitor);
  delete_visitor((Visitor *)mvisitor);
  CS_delete_compiler(compiler);
  MEM_dump_memory();
  return has_error;
}

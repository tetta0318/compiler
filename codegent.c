#include "MEM_module/MEM.h"
#include "csua.h"
#include "svm/svm.h"
#include "visitor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void copy_declaration(CS_Compiler* compiler, CS_Executable* exec) {
  DeclarationList* decl_list = compiler->decl_list;
  int size;

  for(size = 0; decl_list; decl_list = decl_list->next, ++size)
    ;

  CS_Variable* variables = (CS_Variable *)MEM_malloc(sizeof(CS_Variable) * size);
  decl_list = compiler->decl_list;
  for(int i = 0; i < size; decl_list = decl_list->next, i++) {
    variables[i].name = MEM_strdup(decl_list->decl->name);
    TypeSpecifier* type = MEM_malloc(sizeof(TypeSpecifier));
    type->basic_type = decl_list->decl->type->basic_type;
    variables[i].type = type;
    decl_list->decl->index = i;
  }
  exec->global_variable = variables;
  exec->global_variable_count = size;
}

static void write_char(char c, FILE* fp) {
  fwrite(&c, 1, 1, fp);
}
static void write_reverse(const void* pv, size_t size, FILE *fp) {
  char* p = (char *)pv;

  for(int i = size - 1; i >= 0; --i) {
    write_char(p[i], fp);
  }
}

static void read_reverse(void* pv, size_t size, FILE *fp) {
  uint8_t* p = (uint8_t *)pv;

  for(int i = size - 1; i >= 0; --i) {
    if(fread(&p[i], 1, 1, fp) != 1) {
      fprintf(stderr, "unexpected end of file in read_reverse\n");
      exit(1);
    }
  }
}

static void write_int(const uint32_t v, FILE* fp) {
  write_reverse(&v, sizeof(uint32_t), fp);
}
static void write_double(const double dv, FILE *fp) {
  write_reverse(&dv, sizeof(double), fp);
}
static void write_bytes(uint8_t *p, int len, FILE *fp) {
  fwrite(p, 1, len, fp);
}

static int count_stack_size(uint8_t *code, size_t len) {
  int st_size = 0;
  for (int i = 0; i < len; i++) {
    OpcodeInfo* oinfo = &svm_opcode_info[code[i]];
    if (oinfo->s_size > 0) {
      st_size += oinfo->s_size;
    }
    for(int j = 0; j < strlen(oinfo->parameter); j++) {
      switch(oinfo->parameter[j]) {
        case 'i': {
          i += 2;
          break;
        }
        default: {
          fprintf(stderr, "unknown parameter [%c] in disassemble\n", oinfo->parameter[j]);
          exit(1);
        }
      }
    }
  }
  return st_size;
}

static void serialize(CS_Executable *exec) {
  FILE *fp;

  if((fp = fopen("a.csb", "wb")) == NULL){
    fprintf(stderr, "Error\n");
    exit(1);
  }

  write_char('C', fp);
  write_char('A', fp);
  write_char('P', fp);
  write_char('H', fp);
  write_char('E', fp);
  write_char('S', fp);
  write_char('U', fp);
  write_char('A', fp);

  write_int(exec->constant_pool_count, fp);
  for (int i = 0; i < exec->constant_pool_count; ++i) {
    switch(exec->constant_pool[i].type) {
      case CS_CONSTANT_INT: {
        write_char(SVM_INT, fp);
        write_int(exec->constant_pool[i].u.c_int, fp);
        break;
      }
      case CS_CONSTANT_DOUBLE: {
        write_char(SVM_DOUBLE, fp);
        write_double(exec->constant_pool[i].u.c_double, fp);
        break;
      }
      default: {
        fprintf(stderr, "undefined constant type\n in disasm");
        exit(1);
      }
    }
  }
  write_int(exec->global_variable_count, fp);
  for(int i = 0; i < exec->global_variable_count; ++i) {
    switch (exec->global_variable[i].type->basic_type) {
      case CS_BOOLEAN_TYPE:
      case CS_INT_TYPE: {
        write_char(SVM_INT, fp);
        break;
      }
      case CS_DOUBLE_TYPE: {
        write_char(SVM_DOUBLE, fp);
        break;
      }
      default: {
        fprintf(stderr, "No such type\n");
        exit(1);
      }
    }
  }
  write_int(exec->code_size, fp);
  write_bytes(exec->code, exec->code_size, fp);
  int stack_size = count_stack_size(exec->code, exec->code_size);
  write_int(stack_size, fp);
  fclose(fp);
}

static CS_Executable* codegenerate(CS_Compiler* compiler) {
  CS_Executable *exec = (CS_Executable *)MEM_malloc(sizeof(CS_Executable));
  memset(exec, 0, sizeof(CS_Executable));
  exec->constant_pool_count = 0;
  exec->constant_pool = NULL;
  exec->global_variable_count = 0;
  exec->global_variable = NULL;
  exec->code_size = 0;
  exec->code = NULL;

  copy_declaration(compiler, exec);
  CodegenVisitor *cvisitor = create_codegen_visitor(compiler, exec);

  StatementList* stmt_list = compiler->stmt_list;
  while(stmt_list) {
    traverse_stmt(stmt_list->stmt, (Visitor *)cvisitor);
    stmt_list = stmt_list->next;
  }

  exec->code_size = cvisitor->pos;
  exec->code = (uint8_t *)MEM_malloc(exec->code_size);

  if(cvisitor->code) {
    memcpy(exec->code, cvisitor->code, exec->code_size);
    MEM_free(cvisitor->code);
  }

  delete_visitor((Visitor *)cvisitor);
  return exec;
}

static void delete_executale(CS_Executable* exec) {
  for(int i = 0; i < exec->global_variable_count; ++i) {
    MEM_free(exec->global_variable[i].name);
    MEM_free(exec->global_variable[i].type);
  }
  MEM_free(exec->global_variable);

  if(exec->constant_pool != NULL) {
    MEM_free(exec->constant_pool);
  }
  if(exec->code != NULL) {
    MEM_free(exec->code);
  }

  MEM_free(exec);
}

static void exec_disasm() {
  FILE *fp;
  int32_t gvariable_count;
  int32_t int_value;
  double double_value;
  uint8_t type;

  if((fp = fopen("a.csb", "r")) == NULL) {
    fprintf(stderr, "実行ファイルがないよ\n");
    exit(1);
  }

  unsigned char header[8];
  fread(header, 1, 8, fp);

  fprintf(stderr, "< Disassemble Start >\n");
  fprintf(stderr, "-- constant pool --\n");
  
  read_reverse(&gvariable_count, sizeof(gvariable_count), fp);
  fprintf(stderr, "pool count = %d\n", gvariable_count);
  for(int i = 0; i < gvariable_count; i++) {
    fread(&type, 1, 1, fp);
    switch (type) {
      case SVM_INT: {
        read_reverse(&int_value, sizeof(int_value), fp);
        fprintf(stderr, "[%d]:%d(int)\n", i, int_value);
        break;
      }
      case SVM_DOUBLE: {
        read_reverse(&double_value, sizeof(double_value), fp);
        fprintf(stderr, "[%d]:%lf(double)\n", i, double_value);
        break;
      }
    }
  }

  fprintf(stderr, "-- Global Variable --\n");

  read_reverse(&gvariable_count, sizeof(gvariable_count), fp);
  fprintf(stderr, "global variable count = %d\n", gvariable_count);
  for(int i = 0; i < gvariable_count; i++) {
    fread(&type, 1, 1, fp);
    switch (type) {
      case SVM_INT: {
        fprintf(stderr, "[%d]:int\n", i);
        break;
      }
      case SVM_DOUBLE: {
        fprintf(stderr, "[%d]:double\n", i);
        break;
      }
    }
  }

  fprintf(stderr, "-- code --\n");

  int32_t code_size;
  read_reverse(&code_size, sizeof(code_size), fp);
  fprintf(stderr, "code size = %d\n", code_size);

  uint8_t *code = (uint8_t *)MEM_malloc(code_size);
  if(fread(code, 1, code_size, fp) != code_size) {
    fprintf(stderr, "unexpected end of file in code\n");
    exit(1);
  }

  for(int i = 0; i < code_size; ++i) {
    if(i % 16 == 0) fprintf(stderr, "\n");
    fprintf(stderr, "%02x ", code[i]);
  }
  fprintf(stderr, "\n\n");

  for(int i = 0; i < code_size; ++i) {
    if(code[i] < SVM_PUSH_INT || code[i] > SVM_POP) {
      fprintf(stderr, "unknown opcode [%02x] in disassemble\n", code[i]);
      exit(1);
    }
    OpcodeInfo *oinfo = &svm_opcode_info[code[i]];
    fprintf(stderr, "%04d: %s", i, oinfo->opname);

    for(int j = 0; j < strlen(oinfo->parameter); ++j) {
      switch(oinfo->parameter[j]) {
        case 'i': {
          if(i + 2 >= code_size) {
            fprintf(stderr, "\noperand is missing in disassemble\n");
            exit(1);
          }
          uint8_t high = code[++i];
          uint8_t low = code[++i];
          fprintf(stderr, " %d", high << 8 | low);
          break;
        }
        default: {
          fprintf(stderr, "unknown parameter [%c] in disassemble\n", oinfo->parameter[j]);
          exit(1);
        }
      }
    }
    fprintf(stderr, "\n");
  }
  MEM_free(code);

  fprintf(stderr, "< Disassenble End >\n");

  fclose(fp);
}

int main(int argc, char **argv) {
  if (argc != 2) {
    printf("Usage: ./meant tests/filename.cs\n");
    return 1;
  }

  FILE *fin = fopen(argv[1], "r");
  if (fin == NULL) {
    printf("Cannnot find file %s\n", argv[1]);
    return 1;
  }

  CS_Compiler *compiler = CS_create_compiler();
  CS_compile(compiler, fin);

  Visitor *visitor = create_treeview_visitor();
  MeanVisitor *mvisitor = create_mean_visitor();

  for (StatementList *l = compiler->stmt_list; l; l = l->next)
    traverse_stmt(l->stmt, (Visitor *)mvisitor);

  fprintf(stderr, "-----------------------\n");
  int has_error = (mvisitor->check_log != NULL);
  if(has_error) {
    show_mean_error(mvisitor);
  } else {
    for (StatementList *l = compiler->stmt_list; l; l = l->next)
      traverse_stmt(l->stmt, visitor);
  }

  if (!has_error) {
    CS_Executable *exec = codegenerate(compiler);
    serialize(exec);
    delete_executale(exec);

    exec_disasm();
  }

  fclose(fin);
  delete_visitor(visitor);
  delete_visitor((Visitor *)mvisitor);
  CS_delete_compiler(compiler);
  MEM_dump_memory();
  return has_error;
}

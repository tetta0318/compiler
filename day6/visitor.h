#ifndef VISITOR_H_
#define VISITOR_H_

#include "csua.h"

typedef struct Visitor_tag Visitor;
typedef struct MeanVisitor_tag MeanVisitor;
typedef struct CodegenVisitor_tag CodegenVisitor;

typedef void (*visit_expr)(Expression *expr, Visitor *visitor);
typedef void (*visit_stmt)(Statement *stmt, Visitor *visitor);

typedef struct MeanCheckLogger_tag {
  char *log_str;
  struct MeanCheckLogger_tag *next;
} MeanCheckLogger;

struct Visitor_tag {
  visit_expr *enter_expr_list;
  visit_expr *leave_expr_list;
  visit_stmt *enter_stmt_list;
  visit_stmt *leave_stmt_list;
  
  visit_expr *notify_expr_list;
};

struct MeanVisitor_tag {
  Visitor visitor;
  CS_Compiler *compiler;
  MeanCheckLogger *check_log;
};

typedef enum {
  VISIT_NORMAL,
  VISIT_NORMAL_ASIGN,
} VisitState;

struct CodegenVisitor_tag {
  Visitor visitor;
  CS_Compiler *compiler;
  CS_Executable *exec;

  VisitState v_state;
  uint16_t assign_depth;

  uint32_t CODE_ALLOC_SIZE;
  uint32_t current_code_size;
  uint32_t pos;
  uint8_t *code;
};

Visitor *create_treeview_visitor();
void delete_visitor(Visitor *visitor);
MeanVisitor *create_mean_visitor();
CodegenVisitor *create_codegen_visitor(CS_Compiler* compiler, CS_Executable* exec);
void show_mean_error(MeanVisitor *visitor);
const char *get_type_name(CS_BasicType type);

void traverse_stmt(Statement *stmt, Visitor *visitor);
void traverse_expr(Expression *expr, Visitor *visitor);
static void traverse_stmt_children(Statement *stmt, Visitor *visitor);
static void traverse_expr_children(Expression *expr, Visitor *visitor);

#endif

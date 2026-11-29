#ifndef VISITOR_H_
#define VISITOR_H_

#include "csua.h"

typedef struct Visitor_tag Visitor;

typedef void (*visit_expr)(Expression *expr, Visitor *visitor);
typedef void (*visit_stmt)(Statement *stmt, Visitor *visitor);

struct Visitor_tag {
  visit_expr *enter_expr_list;
  visit_expr *leave_expr_list;
  visit_stmt *enter_stmt_list;
  visit_stmt *leave_stmt_list;
};

Visitor *create_treeview_visitor();
void delete_visitor(Visitor *visitor);

void traverse_stmt(Statement *stmt, Visitor *visitor);
void traverse_expr(Expression *expr, Visitor *visitor);
static void traverse_stmt_children(Statement *stmt, Visitor *visitor);
static void traverse_expr_children(Expression *expr, Visitor *visitor);

#endif

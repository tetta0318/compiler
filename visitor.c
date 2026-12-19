#include "visitor.h"
#include "MEM_module/MEM.h"
#include "csua.h"
#include <stdio.h>
#include <string.h>

static int indent_counter = 0;

static void print_depth() {
  for (int i = 0; i < indent_counter; i++)
    fprintf(stderr, "  ");
}

static void enter_declstmt(Statement *stmt, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter declstmt name=%s, type=%d\n",
          stmt->u.declaration_s->name, stmt->u.declaration_s->type->basic_type);
  indent_counter++;
}
static void leave_declstmt(Statement *stmt, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave declstmt\n");
}

static void enter_exprstmt(Statement *stmt, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter exprstmt :\n");
  indent_counter++;
}
static void leave_exprstmt(Statement *stmt, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave exprstmt\n");
}

static void enter_identifierexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter identifierexpr : %s\n", expr->u.identifier.name);
  indent_counter++;
}
static void leave_identifierexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave_identifierexpr\n");
}

static void enter_boolexpr(Expression* expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter boolexpr : %d\n", expr->u.boolean_value);
  indent_counter++;
}
static void leave_boolexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave boolexpr\n");
}

static void enter_intexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter intexpr : %d\n", expr->u.int_value);
  indent_counter++;
}
static void leave_intexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave intexpr\n");
}

static void enter_doubleexpr(Expression *expr, Visitor *visitor){
  print_depth();
  fprintf(stderr, "enter doubleexpr : %f\n", expr->u.double_value);
  indent_counter++;
}
static void leave_doubleexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave doubleexpr\n");
}

static void enter_addexpr(Expression* expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter addexpr : +\n");
  indent_counter++;
}
static void leave_addexpr(Expression* expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave addexpr\n");
}

static void enter_subexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter subexpr : -\n");
  indent_counter++;
}
static void leave_subexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave subexpr\n");
}

static void enter_mulexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter mulexpr : *\n");
  indent_counter++;
}
static void leave_mulexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave mulexpr\n");
}

static void enter_divexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter divexpr : /\n");
  indent_counter++;
}
static void leave_divexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave divexpr\n");
}

static void enter_modexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter modexpr : mod\n");
  indent_counter++;
}
static void leave_modexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave modexpr\n");
}

static void enter_gtexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter gtexpr : >\n");
  indent_counter++;
}
static void leave_gtexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave gtexpr\n");
}

static void enter_geexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter geexpr : >=\n");
  indent_counter++;
}
static void leave_geexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave geexpr\n");
}

static void enter_ltexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter ltexpr : <\n");
  indent_counter++;
}
static void leave_ltexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave ltexpr\n");
}

static void enter_leexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter leexpr : <=\n");
  indent_counter++;
}
static void leave_leexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave leexpr\n");
}

static void enter_eqexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter eqexpr : ==\n");
  indent_counter++;
}
static void leave_eqexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave eqexpr\n");
}

static void enter_neexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter neexpr : !=\n");
  indent_counter++;
}
static void leave_neexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave neexpr\n");
}

static void enter_landexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter landexpr : &&\n");
  indent_counter++;
}
static void leave_landexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave landexpr\n");
}

static void enter_lorexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter lorexpr : ||\n");
  indent_counter++;
}
static void leave_lorexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave lorexpr\n");
}

static void enter_incexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter incexpr : ++\n");
  indent_counter++;
}
static void leave_incexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave incexpr\n");
}

static void enter_decexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter decexpr : --\n");
  indent_counter++;
}
static void leave_decexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave decexpr\n");
}

static void enter_minusexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter minusexpr : -\n");
  indent_counter++;
}
static void leave_minusexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave minusexpr\n");
}

static void enter_lognotexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter lognotexpr : !\n");
  indent_counter++;
}
static void leave_lognotexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave lognotexpr\n");
}

static void enter_assignexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter assignexpr : %d\n",
          expr->u.assignment_expression.aope);
  indent_counter++;
}
static void leave_assignexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave assignexpr\n");
}

static void enter_functioncallexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter function call : \n");
  indent_counter++;
}
static void leave_functioncallexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave function call\n");
}

static void enter_castexpr(Expression *expr, Visitor *visitor) {
  print_depth();
  fprintf(stderr, "enter castexpr : %s\n",
          expr->u.cast_expression.ctype == CS_INT_TO_DOUBLE ? "int -> double"
                                                            : "double -> int");
  indent_counter++;
}
static void leave_castexpr(Expression *expr, Visitor *visitor) {
  indent_counter--;
  print_depth();
  fprintf(stderr, "leave castexpr\n");
}

Visitor *create_treeview_visitor() {
  visit_expr *enter_expr_list;
  visit_expr *leave_expr_list;
  visit_stmt *enter_stmt_list;
  visit_stmt *leave_stmt_list;
  visit_expr *notify_expr_list;

  Visitor *visitor = MEM_malloc(sizeof(Visitor));

  enter_expr_list =
      (visit_expr *)MEM_malloc(sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE);
  leave_expr_list =
      (visit_expr *)MEM_malloc(sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE);
  enter_stmt_list = (visit_stmt *)MEM_malloc(sizeof(visit_stmt) *
                                             STATEMENT_TYPE_COUNT_PLUS_ONE);
  leave_stmt_list = (visit_stmt *)MEM_malloc(sizeof(visit_stmt) *
                                             STATEMENT_TYPE_COUNT_PLUS_ONE);
  notify_expr_list = (visit_expr *)MEM_malloc(sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE);
  memset(notify_expr_list, 0, sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE);

  enter_expr_list[IDENTIFIER_EXPRESSION] = enter_identifierexpr;
  leave_expr_list[IDENTIFIER_EXPRESSION] = leave_identifierexpr;
  enter_expr_list[INT_EXPRESSION] = enter_intexpr;
  leave_expr_list[INT_EXPRESSION] = leave_intexpr;
  enter_expr_list[ASSIGN_EXPRESSION] = enter_assignexpr;
  leave_expr_list[ASSIGN_EXPRESSION] = leave_assignexpr;
  enter_expr_list[FUNCTION_CALL_EXPRESSION] = enter_functioncallexpr;
  leave_expr_list[FUNCTION_CALL_EXPRESSION] = leave_functioncallexpr;
  enter_expr_list[BOOLEAN_EXPRESSION] = enter_boolexpr;
  leave_expr_list[BOOLEAN_EXPRESSION] = leave_boolexpr;
  enter_expr_list[DOUBLE_EXPRESSION] = enter_doubleexpr;
  leave_expr_list[DOUBLE_EXPRESSION] = leave_doubleexpr;
  enter_expr_list[ADD_EXPRESSION] = enter_addexpr;
  leave_expr_list[ADD_EXPRESSION] = leave_addexpr;
  enter_expr_list[SUB_EXPRESSION] = enter_subexpr;
  leave_expr_list[SUB_EXPRESSION] = leave_subexpr;
  enter_expr_list[MUL_EXPRESSION] = enter_mulexpr;
  leave_expr_list[MUL_EXPRESSION] = leave_mulexpr;
  enter_expr_list[DIV_EXPRESSION] = enter_divexpr;
  leave_expr_list[DIV_EXPRESSION] = leave_divexpr;
  enter_expr_list[MOD_EXPRESSION] = enter_modexpr;
  leave_expr_list[MOD_EXPRESSION] = leave_modexpr;
  enter_expr_list[GT_EXPRESSION] = enter_gtexpr;
  leave_expr_list[GT_EXPRESSION] = leave_gtexpr;
  enter_expr_list[GE_EXPRESSION] = enter_geexpr;
  leave_expr_list[GE_EXPRESSION] = leave_geexpr;
  enter_expr_list[LT_EXPRESSION] = enter_ltexpr;
  leave_expr_list[LT_EXPRESSION] = leave_ltexpr;
  enter_expr_list[LE_EXPRESSION] = enter_leexpr;
  leave_expr_list[LE_EXPRESSION] = leave_leexpr;
  enter_expr_list[EQ_EXPRESSION] = enter_eqexpr;
  leave_expr_list[EQ_EXPRESSION] = leave_eqexpr;
  enter_expr_list[NE_EXPRESSION] = enter_neexpr;
  leave_expr_list[NE_EXPRESSION] = leave_neexpr;
  enter_expr_list[LOGICAL_AND_EXPRESSION] = enter_landexpr;
  leave_expr_list[LOGICAL_AND_EXPRESSION] = leave_landexpr;
  enter_expr_list[LOGICAL_OR_EXPRESSION] = enter_lorexpr;
  leave_expr_list[LOGICAL_OR_EXPRESSION] = leave_lorexpr;
  enter_expr_list[INCREMENT_EXPRESSION] = enter_incexpr;
  leave_expr_list[INCREMENT_EXPRESSION] = leave_incexpr;
  enter_expr_list[DECREMENT_EXPRESSION] = enter_decexpr;
  leave_expr_list[DECREMENT_EXPRESSION] = leave_decexpr;
  enter_expr_list[MINUS_EXPRESSION] = enter_minusexpr;
  leave_expr_list[MINUS_EXPRESSION] = leave_minusexpr;
  enter_expr_list[LOGICAL_NOT_EXPRESSION] = enter_lognotexpr;
  leave_expr_list[LOGICAL_NOT_EXPRESSION] = leave_lognotexpr;
  enter_expr_list[CAST_EXPRESSION] = enter_castexpr;
  leave_expr_list[CAST_EXPRESSION] = leave_castexpr;

  enter_stmt_list[EXPRESSION_STATEMENT] = enter_exprstmt;
  leave_stmt_list[EXPRESSION_STATEMENT] = leave_exprstmt;
  enter_stmt_list[DECLARATION_STATEMENT] = enter_declstmt;
  leave_stmt_list[DECLARATION_STATEMENT] = leave_declstmt;

  visitor->enter_expr_list = enter_expr_list;
  visitor->leave_expr_list = leave_expr_list;
  visitor->enter_stmt_list = enter_stmt_list;
  visitor->leave_stmt_list = leave_stmt_list;
  visitor->notify_expr_list = notify_expr_list;
  return visitor;
}

void delete_visitor(Visitor *visitor) {
  MEM_free(visitor->enter_expr_list);
  MEM_free(visitor->leave_expr_list);
  MEM_free(visitor->enter_stmt_list);
  MEM_free(visitor->leave_stmt_list);
  MEM_free(visitor->notify_expr_list);
  MEM_free(visitor);
}

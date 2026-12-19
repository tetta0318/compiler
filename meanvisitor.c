#include "MEM_module/MEM.h"
#include "csua.h"
#include "visitor.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define cs_is_int(t) ((t)->basic_type == CS_INT_TYPE)
#define cs_is_double(t) ((t)->basic_type == CS_DOUBLE_TYPE)
#define cs_is_boolean(t) ((t)->basic_type == CS_BOOLEAN_TYPE)
#define cs_same_type(t1, t2) ((t1)->basic_type == (t2)->basic_type)

const char *get_type_name(CS_BasicType type) {
  switch (type) {
  case CS_BOOLEAN_TYPE:
    return "boolean";
  case CS_INT_TYPE:
    return "int";
  case CS_DOUBLE_TYPE:
    return "double";
  default:
    return "untyped";
  }
}

// エラーは見つけ次第終了せず、ここに溜めて最後に show_mean_error でまとめて出す
static void add_check_log(Visitor *visitor, int line, const char *fmt, ...) {
  MeanVisitor *mvisitor = (MeanVisitor *)visitor;
  char message[256];
  int n = snprintf(message, sizeof(message), "%d: ", line);
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(message + n, sizeof(message) - n, fmt, ap);
  va_end(ap);

  MeanCheckLogger *log = (MeanCheckLogger *)cs_malloc(sizeof(MeanCheckLogger));
  log->next = NULL;
  log->log_str = cs_create_identifier(message);

  if (mvisitor->check_log == NULL) {
    mvisitor->check_log = log;
    return;
  }
  MeanCheckLogger *p = mvisitor->check_log;
  while (p->next)
    p = p->next;
  p->next = log;
}

void show_mean_error(MeanVisitor *visitor) {
  for (MeanCheckLogger *p = visitor->check_log; p; p = p->next)
    fprintf(stderr, "%s\n", p->log_str);
}

static Expression *cast_to(CS_BasicType to, Expression *expr) {
  CS_CastType ctype = (to == CS_DOUBLE_TYPE) ? CS_INT_TO_DOUBLE : CS_DOUBLE_TO_INT;
  Expression *cast = cs_create_cast_expression(ctype, expr);
  cast->type = cs_create_type_specifier(to);
  return cast;
}

// 代入・初期化: 右辺を左辺の型に合わせる
static Expression* cast_type(TypeSpecifier* ltype, Expression* expr, Visitor* visitor){
  if (ltype == NULL) {
    add_check_log(visitor, expr->line_number, "Cannot find left hand type");
    return expr;
  }
  if (expr->type == NULL) {
    add_check_log(visitor, expr->line_number, "Cannot find right hand type");
    return expr;
  }

  if (cs_same_type(ltype, expr->type)) {
    return expr;
  } else if (cs_is_int(ltype) && cs_is_double(expr->type)) {
    return cast_to(CS_INT_TYPE, expr);
  } else if (cs_is_double(ltype) && cs_is_int(expr->type)) {
    return cast_to(CS_DOUBLE_TYPE, expr);
  }
  add_check_log(visitor, expr->line_number, "assignment type error %s = %s",
                get_type_name(ltype->basic_type),
                get_type_name(expr->type->basic_type));
  return expr;
}

// 二項演算の左右の型が両方決まっているか
static CS_Boolean has_binary_type(Expression *expr, Visitor *visitor) {
  TypeSpecifier *ltype = expr->u.binary_expression.left->type;
  TypeSpecifier *rtype = expr->u.binary_expression.right->type;
  if (ltype == NULL)
    add_check_log(visitor, expr->line_number, "Cannot find left hand type");
  if (rtype == NULL)
    add_check_log(visitor, expr->line_number, "Cannot find right hand type");
  return (ltype && rtype) ? CS_TRUE : CS_FALSE;
}

static void binary_type_error(Expression *expr, Visitor *visitor, const char *what) {
  add_check_log(visitor, expr->line_number, "%s left:%s, right:%s", what,
                get_type_name(expr->u.binary_expression.left->type->basic_type),
                get_type_name(expr->u.binary_expression.right->type->basic_type));
}

// int と double が混ざっていたら int 側を double にする
static void cast_binary_operand(Expression *expr) {
  BinaryExpression *b = &expr->u.binary_expression;
  if (cs_is_int(b->left->type) && cs_is_double(b->right->type))
    b->left = cast_to(CS_DOUBLE_TYPE, b->left);
  else if (cs_is_double(b->left->type) && cs_is_int(b->right->type))
    b->right = cast_to(CS_DOUBLE_TYPE, b->right);
}

// + - * / %
static void arithmetic_type_check(Expression *expr, Visitor *visitor) {
  BinaryExpression *b = &expr->u.binary_expression;
  if (!has_binary_type(expr, visitor))
    return;
  if (cs_is_boolean(b->left->type) || cs_is_boolean(b->right->type)) {
    binary_type_error(expr, visitor, "type mismatch in arithmetic binary expression");
    return;
  }
  cast_binary_operand(expr);
  expr->type = cs_create_type_specifier(b->left->type->basic_type);
}

// > >= < <= == != : 結果は必ず boolean
static void compare_type_check(Expression *expr, Visitor *visitor, const char *what) {
  BinaryExpression *b = &expr->u.binary_expression;
  if (!has_binary_type(expr, visitor))
    return;
  if (cs_is_boolean(b->left->type) != cs_is_boolean(b->right->type)) {
    binary_type_error(expr, visitor, what);
    return;
  }
  cast_binary_operand(expr);
  expr->type = cs_create_type_specifier(CS_BOOLEAN_TYPE);
}

static void relational_type_check(Expression *expr, Visitor *visitor) {
  compare_type_check(expr, visitor, "type mismatch in relational binary expression");
}

static void equality_type_check(Expression *expr, Visitor *visitor) {
  compare_type_check(expr, visitor, "type mismatch in equality binary expression");
}

// && ||
static void logical_type_check(Expression *expr, Visitor *visitor) {
  BinaryExpression *b = &expr->u.binary_expression;
  if (!has_binary_type(expr, visitor))
    return;
  if (!cs_is_boolean(b->left->type) || !cs_is_boolean(b->right->type)) {
    binary_type_error(expr, visitor, "&& or || accept only boolean");
    return;
  }
  expr->type = cs_create_type_specifier(CS_BOOLEAN_TYPE);
}

// ++ --
static void incdec_type_check(Expression *expr, Visitor *visitor) {
  TypeSpecifier *type = expr->u.inc_dec->type;
  if (type == NULL) {
    add_check_log(visitor, expr->line_number, "Cannot find ++ or -- type");
  } else if (!cs_is_int(type)) {
    add_check_log(visitor, expr->line_number, "Operand is not INT type (%s)",
                  get_type_name(type->basic_type));
  } else {
    expr->type = type;
  }
}

static void enter_boolexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter boolexpr : %d\n", expr->u.boolean_value);
}
static void leave_boolexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave boolexpr\n");
  expr->type = cs_create_type_specifier(CS_BOOLEAN_TYPE);
}

static void enter_intexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter intexpr : %d\n", expr->u.int_value);
}
static void leave_intexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave intexpr\n");
  expr->type = cs_create_type_specifier(CS_INT_TYPE);
}

static void enter_doubleexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter doubleexpr : %f\n", expr->u.double_value);
}
static void leave_doubleexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave doubleexpr\n");
  expr->type = cs_create_type_specifier(CS_DOUBLE_TYPE);
}

static void enter_identexpr(Expression* expr, Visitor* visitor) {
  fprintf(stderr, "enter identifierexpr\n");
}
static void leave_identexpr(Expression* expr, Visitor* visitor) {
  IdentifierExpression* ident = &expr->u.identifier;
  fprintf(stderr, "leave identifierexpr %s\n", ident->name);

  Declaration* decl = cs_search_decl_in_block();
  if(!decl) {
    decl = cs_search_decl_grobal(ident->name);
  }
  if(decl) {
    expr->type = decl->type;
    ident->is_function = CS_FALSE;
    ident->u.declaration = decl;
    return;
  }

  // 変数になければ関数を探す
  FunctionDeclaration* func = cs_search_function(ident->name);
  if(func) {
    expr->type = func->type;
    ident->is_function = CS_TRUE;
    ident->u.function = func;
    return;
  }

  add_check_log(visitor, expr->line_number, "Cannot find identifier %s", ident->name);
}

static void enter_addexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter addexpr : +\n");
}
static void leave_addexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave addexpr\n");
  arithmetic_type_check(expr, visitor);
}

static void enter_subexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter subexpr : -\n");
}
static void leave_subexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave subexpr\n");
  arithmetic_type_check(expr, visitor);
}

static void enter_mulexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter mulexpr : *\n");
}
static void leave_mulexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave mulexpr\n");
  arithmetic_type_check(expr, visitor);
}

static void enter_divexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter divexpr : /\n");
}
static void leave_divexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave divexpr\n");
  arithmetic_type_check(expr, visitor);
}

static void enter_modexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter modexpr : mod\n");
}
static void leave_modexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave modexpr\n");
  arithmetic_type_check(expr, visitor);
}

static void enter_gtexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter gtexpr : >\n");
}
static void leave_gtexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave gtexpr\n");
  relational_type_check(expr, visitor);
}

static void enter_geexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter geexpr : >=\n");
}
static void leave_geexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave geexpr\n");
  relational_type_check(expr, visitor);
}

static void enter_ltexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter ltexpr : <\n");
}
static void leave_ltexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave ltexpr\n");
  relational_type_check(expr, visitor);
}

static void enter_leexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter leexpr : <=\n");
}
static void leave_leexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave leexpr\n");
  relational_type_check(expr, visitor);
}

static void enter_eqexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter eqexpr : ==\n");
}
static void leave_eqexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave eqexpr\n");
  equality_type_check(expr, visitor);
}

static void enter_neexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter neexpr : !=\n");
}
static void leave_neexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave neexpr\n");
  equality_type_check(expr, visitor);
}

static void enter_landexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter landexpr : &&\n");
}
static void leave_landexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave landexpr\n");
  logical_type_check(expr, visitor);
}

static void enter_lorexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter lorexpr : ||\n");
}
static void leave_lorexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave lorexpr\n");
  logical_type_check(expr, visitor);
}

static void enter_incexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter incexpr : ++\n");
}
static void leave_incexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave incexpr\n");
  incdec_type_check(expr, visitor);
}

static void enter_decexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter decexpr : --\n");
}
static void leave_decexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave decexpr\n");
  incdec_type_check(expr, visitor);
}

static void enter_minusexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter minusexpr : -\n");
}
static void leave_minusexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave minusexpr\n");
  TypeSpecifier *type = expr->u.minus_expression->type;
  if (type == NULL) {
    add_check_log(visitor, expr->line_number, "Cannot find - type");
  } else if (cs_is_boolean(type)) {
    add_check_log(visitor, expr->line_number, "Operand is not INT or DOUBLE type (%s)",
                  get_type_name(type->basic_type));
  } else {
    expr->type = type;
  }
}

static void enter_lognotexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter lognotexpr : !\n");
}
static void leave_lognotexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave lognotexpr\n");
  TypeSpecifier *type = expr->u.logical_not_expression->type;
  if (type == NULL) {
    add_check_log(visitor, expr->line_number, "Cannot find ! type");
  } else if (!cs_is_boolean(type)) {
    add_check_log(visitor, expr->line_number, "Operand is not BOOLEAN type (%s)",
                  get_type_name(type->basic_type));
  } else {
    expr->type = type;
  }
}

static void enter_assignexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter assignexpr : %d\n", expr->u.assignment_expression.aope);
}
static void leave_assignexpr(Expression* expr, Visitor* visitor) {
  fprintf(stderr, "leave assignexpr\n");
  Expression* left = expr->u.assignment_expression.left;
  Expression* right = expr->u.assignment_expression.right;

  expr->u.assignment_expression.right = cast_type(left->type, right, visitor);
  expr->type = left->type;
}

static void enter_functioncallexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter function call :\n");
}
static void leave_functioncallexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave function call\n");
  expr->type = expr->u.function_call_expression.function->type;
}

static void enter_castexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "enter castexpr\n");
}
static void leave_castexpr(Expression *expr, Visitor *visitor) {
  fprintf(stderr, "leave castexpr\n");
}

static void enter_exprstmt(Statement *stmt, Visitor *visitor) {
  fprintf(stderr, "enter exprstmt :\n");
}
static void leave_exprstmt(Statement *stmt, Visitor *visitor) {
  fprintf(stderr, "leave exprstmt\n");
}

static void enter_declstmt(Statement* stmt, Visitor* visitor){
  CS_Compiler *compiler = ((MeanVisitor *)visitor)->compiler;
  compiler->decl_list = cs_chain_declaration(compiler->decl_list, stmt->u.declaration_s);
  fprintf(stderr, "enter declstmt\n");
}
static void leave_declstmt(Statement* stmt, Visitor* visitor) {
  fprintf(stderr, "leave declstmt\n");
  Declaration* decl = stmt->u.declaration_s;
  if (decl->initializer != NULL)
    decl->initializer = cast_type(decl->type, decl->initializer, visitor);
}

MeanVisitor* create_mean_visitor() {
  visit_expr* enter_expr_list;
  visit_expr* leave_expr_list;
  visit_stmt* enter_stmt_list;
  visit_stmt* leave_stmt_list;

  visit_expr *notify_expr_list;

  MeanVisitor* visitor = MEM_malloc(sizeof(MeanVisitor));
  visitor->check_log = NULL;
  visitor->compiler = cs_get_current_compiler();
  if (visitor->compiler == NULL) {
    fprintf(stderr, "Compile is NULL\n");
    exit(1);
  }

  size_t expr_size = sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE;
  size_t stmt_size = sizeof(visit_stmt) * STATEMENT_TYPE_COUNT_PLUS_ONE;
  size_t notify_size = sizeof(visit_expr) * EXPRESSION_KIND_PLUS_ONE;
  // 未登録の種類を traversor の NULL チェックで検出できるように 0 で埋める
  enter_expr_list = (visit_expr *)memset(MEM_malloc(expr_size), 0, expr_size);
  leave_expr_list = (visit_expr *)memset(MEM_malloc(expr_size), 0, expr_size);
  enter_stmt_list = (visit_stmt *)memset(MEM_malloc(stmt_size), 0, stmt_size);
  leave_stmt_list = (visit_stmt *)memset(MEM_malloc(stmt_size), 0, stmt_size);
  notify_expr_list = (visit_expr *)memset(MEM_malloc(expr_size), 0, notify_size);

  enter_expr_list[BOOLEAN_EXPRESSION] = enter_boolexpr;
  leave_expr_list[BOOLEAN_EXPRESSION] = leave_boolexpr;
  enter_expr_list[INT_EXPRESSION] = enter_intexpr;
  leave_expr_list[INT_EXPRESSION] = leave_intexpr;
  enter_expr_list[DOUBLE_EXPRESSION] = enter_doubleexpr;
  leave_expr_list[DOUBLE_EXPRESSION] = leave_doubleexpr;
  enter_expr_list[IDENTIFIER_EXPRESSION] = enter_identexpr;
  leave_expr_list[IDENTIFIER_EXPRESSION] = leave_identexpr;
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
  enter_expr_list[ASSIGN_EXPRESSION] = enter_assignexpr;
  leave_expr_list[ASSIGN_EXPRESSION] = leave_assignexpr;
  enter_expr_list[FUNCTION_CALL_EXPRESSION] = enter_functioncallexpr;
  leave_expr_list[FUNCTION_CALL_EXPRESSION] = leave_functioncallexpr;
  enter_expr_list[CAST_EXPRESSION] = enter_castexpr;
  leave_expr_list[CAST_EXPRESSION] = leave_castexpr;

  enter_stmt_list[EXPRESSION_STATEMENT] = enter_exprstmt;
  leave_stmt_list[EXPRESSION_STATEMENT] = leave_exprstmt;
  enter_stmt_list[DECLARATION_STATEMENT] = enter_declstmt;
  leave_stmt_list[DECLARATION_STATEMENT] = leave_declstmt;

  ((Visitor*) visitor)->enter_expr_list = enter_expr_list;
  ((Visitor*) visitor)->leave_expr_list = leave_expr_list;
  ((Visitor*) visitor)->enter_stmt_list = enter_stmt_list;
  ((Visitor*) visitor)->leave_stmt_list = leave_stmt_list;
  ((Visitor*) visitor)->notify_expr_list = notify_expr_list;

  return visitor;
}




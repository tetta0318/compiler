#include "MEM_module/MEM.h"
#include "csua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MEM_Storage storage;

static void init_storage() {
  if (storage == NULL) {
    CS_Compiler *compiler = cs_get_current_compiler();
    storage = compiler->storage;
  }
}

void *cs_malloc(size_t size) {
  init_storage();
  return MEM_storage_malloc(storage, size);
}

void delete_storage() {
  if (storage != NULL) {
    MEM_dispose(storage);
  }
}

Statement *cs_create_expression_statement(Expression *expr) {
  Statement *stmt = (Statement *)MEM_storage_malloc(storage, sizeof(Statement));
  stmt->type = EXPRESSION_STATEMENT; stmt->u.expression_s = expr;
  stmt->line_number = cs_get_current_compiler()->current_line;
  return stmt;
}

Statement *cs_create_declaration_statement(CS_BasicType etype,
                                                  Expression *identifier_expr,
                                                  Expression *expr) {
  Declaration *declaration = MEM_storage_malloc(storage, sizeof(Declaration));
  declaration->name = identifier_expr->u.identifier.name;
  declaration->type = cs_create_type_specifier(etype);
  declaration->initializer = NULL;
  declaration->index = 0;
  if (expr)
    declaration->initializer = expr;

  Statement *stmt = (Statement *)MEM_storage_malloc(storage, sizeof(Statement));
  stmt->type = DECLARATION_STATEMENT;
  stmt->u.declaration_s = declaration;
  stmt->line_number = cs_get_current_compiler()->current_line;

  return stmt;
}

static Expression *cs_create_expression(ExpressionKind ekind) {
  init_storage();
  Expression *expr =
      (Expression *)MEM_storage_malloc(storage, sizeof(Expression));
  expr->kind = ekind;
  expr->type = NULL; // 型は意味解析で決まる
  expr->line_number = cs_get_current_compiler()->current_line;
  return expr;
}

Expression *cs_create_double_expression(double v) {
  Expression *expr = cs_create_expression(DOUBLE_EXPRESSION);
  expr->u.double_value = v;
  return expr;
}

Expression *cs_create_int_expression(int val) {
  Expression *expression = cs_create_expression(INT_EXPRESSION);
  expression->u.int_value = val;
  return expression;
}

Expression *cs_create_identifier_expression(char *name) {
  Expression *expr = cs_create_expression(IDENTIFIER_EXPRESSION);
  expr->u.identifier.name = name;
  expr->u.identifier.is_function = CS_FALSE;
  expr->u.identifier.u.declaration = NULL;
  return expr;
}

Expression *cs_create_inc_dec_expression(Expression *id_expr,
                                         ExpressionKind inc_dec) {
  Expression *expr = cs_create_expression(inc_dec);
  expr->u.inc_dec = id_expr;
  return expr;
}

// args is argument not yet
Expression *cs_create_function_call_expression(Expression *function,
                                               void *args) {
  Expression *expr = cs_create_expression(FUNCTION_CALL_EXPRESSION);
  expr->u.function_call_expression.function = function;
  return expr;
}

Expression *cs_create_minus_expression(Expression *operand) {
  Expression *expr = cs_create_expression(MINUS_EXPRESSION);
  expr->u.minus_expression = operand;
  return expr;
}

Expression *cs_create_logical_not_expression(Expression *operand) {
  Expression *expr = cs_create_expression(LOGICAL_NOT_EXPRESSION);
  expr->u.logical_not_expression = operand;
  return expr;
}

Expression *cs_create_boolean_expression(CS_Boolean boolean_value) {
  Expression *expression = cs_create_expression(BOOLEAN_EXPRESSION);
  expression->u.boolean_value = boolean_value;
  return expression;
}

Expression *cs_create_binaly_expression(ExpressionKind kind, Expression *left,
                                        Expression *right) {
  Expression *expr = cs_create_expression(kind);
  expr->u.binary_expression.left = left;
  expr->u.binary_expression.right = right;
  return expr;
}

Expression *cs_create_assignment_expression(Expression *left,
                                            AssignmentOperator aope,
                                            Expression *operand) {
  Expression *expr = cs_create_expression(ASSIGN_EXPRESSION);
  expr->u.assignment_expression.aope = aope;
  expr->u.assignment_expression.left = left;
  expr->u.assignment_expression.right = operand;
  return expr;
}

Expression *cs_create_cast_expression(CS_CastType type, Expression* cast_expr) {
  Expression *expr = cs_create_expression(CAST_EXPRESSION);
  expr->u.cast_expression.ctype = type;
  expr->u.cast_expression.expr = cast_expr;
  expr->line_number = cast_expr->line_number;
  return expr;
}

TypeSpecifier *cs_create_type_specifier(CS_BasicType type){
  TypeSpecifier* ts = (TypeSpecifier *)cs_malloc(sizeof(TypeSpecifier));
  ts->basic_type = type;

  return ts;
}

char *cs_create_identifier(const char *str) {
  char *new_char;
  new_char = (char *)MEM_storage_malloc(storage, strlen(str) + 1);
  strcpy(new_char, str);
  return new_char;
}

StatementList *cs_chain_statement_list(StatementList *list, Statement *stmt) {
  StatementList *p = list;
  StatementList *nlist =
      (StatementList *)MEM_storage_malloc(storage, sizeof(StatementList));
  nlist->next = NULL;
  nlist->stmt = stmt;
  if (p != NULL) {
    while (p->next)
      p = p->next;
    p->next = nlist;
    return list;
  }
  return nlist;
}

DeclarationList *cs_chain_declaration(DeclarationList *list, Declaration *decl){
  DeclarationList *d = list;
  DeclarationList *dlist = (DeclarationList *)MEM_storage_malloc(storage, sizeof(DeclarationList));
  dlist->next = NULL;
  dlist->decl = decl;
  if (d != NULL){
    while (d->next)
      d = d->next;
    d->next = dlist;
    return list;
  }
  return dlist;
}

ExpressionList *cs_chain_expression_list(ExpressionList *list,
                                         Expression *expr) {
  ExpressionList *p = list;
  ExpressionList *nlist =
      (ExpressionList *)MEM_storage_malloc(storage, sizeof(ExpressionList));
  nlist->next = NULL;
  nlist->expression = expr;
  if (p != NULL) {
    while (p->next)
      p = p->next;
    p->next = nlist;
    return list;
  }
  return nlist;
}

DeclarationList *cs_create_declaration_list(Declaration *decl){
  DeclarationList *dlist = (DeclarationList *)MEM_storage_malloc(storage, sizeof(DeclarationList));
  dlist->decl = decl;
  dlist->next = NULL;

  return dlist;
}

FunctionDeclaration *cs_create_function_declaration(CS_BasicType type, char *name) {
  FunctionDeclaration *func = (FunctionDeclaration *)cs_malloc(sizeof(FunctionDeclaration));
  func->name = name;
  func->type = cs_create_type_specifier(type);
  func->index = 0;

  return func;
}

FunctionDeclarationList *cs_chain_function_declaration(FunctionDeclarationList *list,
                                                       FunctionDeclaration *func) {
  FunctionDeclarationList *f = list;
  FunctionDeclarationList *flist =
      (FunctionDeclarationList *)cs_malloc(sizeof(FunctionDeclarationList));
  flist->next = NULL;
  flist->func = func;
  if (f != NULL) {
    while (f->next)
      f = f->next;
    f->next = flist;
    return list;
  }
  return flist;
}

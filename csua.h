#ifndef CSUA_H_
#define CSUA_H_

#include "MEM_module/MEM.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct Expression_tag Expression;
typedef struct CS_Compiler_tag CS_Compiler;
typedef struct TypeSpecifier_tag TypeSpecifier;
typedef struct Statement_tag Statement;
typedef struct Declaration_tag Declaration;
typedef struct FunctionDeclaration_tag FunctionDeclaration;

typedef enum { CS_FALSE = 0, CS_TRUE = 1 } CS_Boolean;
typedef enum {
  EXPRESSION_STATEMENT = 1,
  DECLARATION_STATEMENT,
  STATEMENT_TYPE_COUNT_PLUS_ONE
} StatementType;

typedef enum {
  CS_INT_TO_DOUBLE = 1,
  CS_DOUBLE_TO_INT,
} CS_CastType;

typedef enum {
  CS_BOOLEAN_TYPE,
  CS_INT_TYPE,
  CS_DOUBLE_TYPE,
  CS_BASIC_TYPE_PLUS_ONE,
} CS_BasicType;

struct TypeSpecifier_tag {
  CS_BasicType basic_type;
};

typedef enum {
  BOOLEAN_EXPRESSION = 1,
  DOUBLE_EXPRESSION,        // 2
  INT_EXPRESSION,           // 3
  IDENTIFIER_EXPRESSION,    // 4
  INCREMENT_EXPRESSION,     // 5
  DECREMENT_EXPRESSION,     // 6
  FUNCTION_CALL_EXPRESSION, // 7
  MINUS_EXPRESSION,         // 8
  LOGICAL_NOT_EXPRESSION,   // 9
  MUL_EXPRESSION,           // 10
  DIV_EXPRESSION,
  MOD_EXPRESSION,
  ADD_EXPRESSION,
  SUB_EXPRESSION,
  GT_EXPRESSION,
  GE_EXPRESSION,
  LT_EXPRESSION,
  LE_EXPRESSION,
  EQ_EXPRESSION,
  NE_EXPRESSION,
  LOGICAL_AND_EXPRESSION,
  LOGICAL_OR_EXPRESSION,
  ASSIGN_EXPRESSION,
  CAST_EXPRESSION,
  EXPRESSION_KIND_PLUS_ONE
} ExpressionKind;

typedef struct {
  char *name;
  TypeSpecifier *type;
} CS_Variable;

typedef enum {
  CS_CONSTANT_INT,
  CS_CONSTANT_DOUBLE,
} CS_ConstantType;

// 定数を入れとくプール
typedef struct {
  CS_ConstantType type;
  union {
    int c_int;
    double c_double;
  }u;
} CS_ConstantPool;

// シリアライズに必要な情報を格納する構造体
typedef struct {
  uint32_t constant_pool_count; //定数の数, コンパイル実行時に確定
  CS_ConstantPool *constant_pool; //定数を格納する領域
  uint32_t global_variable_count; //定数の数, 意味解析実行後に確定
  CS_Variable *global_variable; // 定数の情報を格納, コンパイルするだけなら不要
  uint32_t code_size; //バイトコードのサイズ, コンパイル実行後に確定
  uint8_t *code; //バイトコードの実態
} CS_Executable;

typedef struct {
  CS_CastType ctype;
  Expression* expr;
} CastExpression;

typedef struct {
  Expression *function;
} FunctionCallExpression;

typedef struct StatementList_tag {
  Statement *stmt;
  struct StatementList_tag *next;
} StatementList;

typedef struct {
  char *name;
  CS_Boolean is_function;
  union {
    Declaration *declaration;
    FunctionDeclaration *function;
  } u;
} IdentifierExpression;

typedef struct {
  Expression *left;
  Expression *right;
} BinaryExpression;

typedef enum {
  CS_ASSIGN = 1,
  CS_ADD_ASSIGN,
  CS_SUB_ASSIGN,
  CS_MUL_ASSIGN,
  CS_DIV_ASSIGN,
  CS_MOD_ASSIGN,
  CS_ASSIGN_PLUS_ONE
} AssignmentOperator;

typedef struct {
  AssignmentOperator aope;
  Expression *left;
  Expression *right;
} AssignmentExpression;

typedef struct ExpressionList_tag {
  Expression *expression;
  struct ExpressionList_tag *next;
} ExpressionList;

struct Declaration_tag {
  char *name;
  TypeSpecifier *type;
  Expression *initializer;
  int index;
};

struct FunctionDeclaration_tag {
  char *name;
  TypeSpecifier *type;
  int index;
};

typedef struct DeclarationList_tag {
  Declaration *decl;
  struct DeclarationList_tag *next;
} DeclarationList;

typedef struct FunctionDeclarationList_tag {
  FunctionDeclaration *func;
  struct FunctionDeclarationList_tag *next;
} FunctionDeclarationList;

struct CS_Compiler_tag {
  MEM_Storage storage;
  ExpressionList *expr_list;
  StatementList *stmt_list;
  DeclarationList *decl_list;
  FunctionDeclarationList *func_list;
  int current_line;
};

struct Expression_tag {
  ExpressionKind kind;
  TypeSpecifier *type;
  int line_number;
  union {
    double double_value;
    int int_value;
    CS_Boolean boolean_value;
    IdentifierExpression identifier;
    Expression *inc_dec;
    FunctionCallExpression function_call_expression;
    Expression *minus_expression;
    Expression *logical_not_expression;
    BinaryExpression binary_expression;
    AssignmentExpression assignment_expression;
    CastExpression cast_expression;
  } u;
};

struct Statement_tag {
  StatementType type;
  int line_number;
  union {
    Expression *expression_s;
    Declaration *declaration_s;
  } u;
};

/* create.c */
void delete_storage();
void *cs_malloc(size_t size);
Expression *cs_create_double_expression(double v);
Expression *cs_create_int_expression(int val);
Expression *cs_create_identifier_expression(char *name);
Expression *cs_create_inc_dec_expression(Expression *id_expr, ExpressionKind inc_dec);
Expression *cs_create_function_call_expression(Expression *function,
                                               void *args);
Expression *cs_create_minus_expression(Expression *operand);
Expression *cs_create_logical_not_expression(Expression *operand);
Expression *cs_create_boolean_expression(CS_Boolean boolean_value);
Expression *cs_create_binaly_expression(ExpressionKind kind, Expression *left,
                                        Expression *right);
Expression *cs_create_assignment_expression(Expression *left,
                                            AssignmentOperator aope,
                                            Expression *operand);
Expression *cs_create_cast_expression(CS_CastType type, Expression* cast_expr);
Statement *cs_create_expression_statement(Expression *expr);
TypeSpecifier *cs_create_type_specifier(CS_BasicType type);
Statement *cs_create_declaration_statement(CS_BasicType etype, Expression *identifier, Expression *expr);
char *cs_create_identifier(const char *str);
StatementList *cs_chain_statement_list(StatementList *list, Statement *stmt);
DeclarationList *cs_chain_declaration(DeclarationList *list, Declaration *decl);
ExpressionList *cs_chain_expression_list(ExpressionList *list,
                                         Expression *expr);
DeclarationList *cs_create_declaration_list(Declaration *decl);
FunctionDeclaration *cs_create_function_declaration(CS_BasicType type, char *name);
FunctionDeclarationList *cs_chain_function_declaration(FunctionDeclarationList *list,
                                                       FunctionDeclaration *func);

// interface.c
CS_Compiler *CS_create_compiler();
void CS_delete_compiler(CS_Compiler *compiler);
void CS_compile(CS_Compiler *compiler, FILE *fin);

// util.c
void cs_set_current_compiler(CS_Compiler *compiler);
CS_Compiler *cs_get_current_compiler();
DeclarationList *cs_chain_declaration_list(DeclarationList *dlist, Declaration *decl);
Declaration* cs_search_decl_in_block();
Declaration *cs_search_decl_grobal(const char *name);
FunctionDeclaration *cs_search_function(const char *name);
#endif

#ifndef SVM_H_
#define SVM_H_

#include <stdlib.h>
#include <stdint.h>

typedef struct SVM_VirtualMachine_tag SVM_VirtualMachine;

typedef enum {
  SVM_PUSH_INT = 1,
  SVM_PUSH_DOUBLE,
  SVM_PUSH_STACK_INT,
  SVM_PUSH_STACK_DOUBLE,
  SVM_POP_STACK_INT,
  SVM_POP_STACK_DOUBLE,
  SVM_PUSH_STATIC_INT,
  SVM_PUSH_STATIC_DOUBLE,
  SVM_POP_STATIC_INT,
  SVM_POP_STATIC_DOUBLE,
  SVM_ADD_INT,
  SVM_ADD_DOUBLE,
  SVM_SUB_INT,
  SVM_SUB_DOUBLE,
  SVM_MUL_INT,
  SVM_MUL_DOUBLE,
  SVM_DIV_INT,
  SVM_DIV_DOUBLE,
  SVM_MOD_INT,
  SVM_MOD_DOUBLE,
  SVM_GT_INT,
  SVM_GT_DOUBLE,
  SVM_GE_INT,
  SVM_GE_DOUBLE,
  SVM_LT_INT,
  SVM_LT_DOUBLE,
  SVM_LE_INT,
  SVM_LE_DOUBLE,
  SVM_EQ_INT,
  SVM_EQ_DOUBLE,
  SVM_NE_INT,
  SVM_NE_DOUBLE,
  SVM_LOGICAL_AND,
  SVM_LOGICAL_OR,
  SVM_INCREMENT,
  SVM_DECREMENT,
  SVM_MINUS_INT,
  SVM_MINUS_DOUBLE,
  SVM_LOGICAL_NOT,
  SVM_CAST_INT_TO_DOUBLE,
  SVM_CAST_DOUBLE_TO_INT,
  SVM_POP
}Opcode;

typedef struct {
  char *opname;
  char *parameter;
  int8_t s_size;
} OpcodeInfo;

typedef enum {
  SVM_INT = 1,
  SVM_DOUBLE
} SVM_ConstantType;

typedef struct {
  SVM_ConstantType type;
  union {
    int c_int;
    double c_double;
  } u;
} SVM_Constant;

typedef union {
  int ival;
  double dval;
} SVM_Value;

typedef enum {
  NATIVE_FUNCTION,
  CSUA_FUNCTION
} FunctionType;

typedef SVM_Value (*SVM_NativeFunction)(SVM_VirtualMachine* svm, SVM_Value* values, int arg_count);

typedef struct {
  FunctionType f_type;
  char *name;
  int arg_count;
  union {
  SVM_NativeFunction n_func;
}u;
} SVM_Function;

struct SVM_VirtualMachine_tag {
  uint32_t constant_pool_count; //定義のかず
  SVM_Constant *constant_pool; //定数
  uint32_t global_variable_count; //グローバル変数のかず
  SVM_Value *global_variables; //グローバル変数の型情報
  uint8_t *global_variable_types; //グローバル変数の型情報
  uint32_t code_size;
  uint8_t *code;
  uint32_t function_count;
  SVM_Function *functions;
  uint32_t stack_size;
  uint8_t *stack_value_type;
  SVM_Value *stack;
  uint32_t pc;
  uint32_t sp;
};

extern OpcodeInfo svm_opcode_info[];

#endif

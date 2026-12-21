#include "svm.h"
#include "../MEM_module/MEM.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CODE_BUFFER_SIZE 16384

static uint8_t code_buf[CODE_BUFFER_SIZE];

static int load_file_to_buf(FILE *fp) {
  int idx = 0;
  while(idx < CODE_BUFFER_SIZE) {
    if(!fread(&code_buf[idx], 1, 1, fp))
      break;
    idx++;
  }

  if(ferror(fp))
    return 1;

  return 0;  
}

static void parse_header(uint8_t **pos) {
  for (int i = 0; i < 8; i++) {
#ifdef DEBUG
    fprintf(stderr, "%c ", (char)(**pos));
#endif
    (*pos)++;
    }
#ifdef DEBUG
  fprintf(stderr, "\n");
#endif
}

static int read_int(uint8_t **pos) {
  uint8_t v1 = **pos;
  (*pos)++;
  uint8_t v2 = **pos;
  (*pos)++;
  uint8_t v3 = **pos;
  (*pos)++;
  uint8_t v4 = **pos;
  (*pos)++;
  int v = (int)(v1 << 24 | v2 << 16 | v3 << 8 | v4);
  return v;
}

static double read_double(uint8_t **pos) {
  uint8_t v1 = **pos;
  (*pos)++;
  uint8_t v2 = **pos;
  (*pos)++;
  uint8_t v3 = **pos;
  (*pos)++;
  uint8_t v4 = **pos;
  (*pos)++;
  uint8_t v5 = **pos;
  (*pos)++;
  uint8_t v6 = **pos;
  (*pos)++;
  uint8_t v7 = **pos;
  (*pos)++;
  uint8_t v8 = **pos;
  (*pos)++;
  long dv = (long)((long)v1<<56 | (long)v2<<48 | (long)v3<<40 | (long)v4<<32 | 
    (long)v5<<24 | (long)v6<<16 | (long)v7<<8 | v8);

  double *pvl = (double *)&dv;
  return *pvl;
}

static uint8_t read_byte(uint8_t **pos) {
  uint8_t v = **pos;
  (*pos)++;
  return v;
}

static uint8_t fetch(SVM_VirtualMachine* svm) {
  return svm->code[svm->pc++];
}

static uint16_t fetch2(SVM_VirtualMachine* svm) {
  uint8_t v1 = fetch(svm);
  return (v1 << 8) | fetch(svm);
}

static SVM_Constant* read_static(SVM_VirtualMachine* svm, uint16_t idx) {
  return &svm->constant_pool[idx];
}

static int read_static_int(SVM_VirtualMachine* svm, uint16_t idx) {
  return read_static(svm, idx)->u.c_int;
}

static int read_static_double(SVM_VirtualMachine* svm, uint16_t idx) {
  return read_static(svm, idx)->u.c_double;
}

static void push_i(SVM_VirtualMachine* svm, int iv) {
  svm->stack[svm->sp].ival = iv;
  svm->stack_value_type[svm->sp] = SVM_INT;
  svm->sp++;
}

static void push_d(SVM_VirtualMachine* svm, double dv) {
  svm->stack[svm->sp].dval = dv;
  svm->stack_value_type[svm->sp] = SVM_DOUBLE;
  svm->sp++;
}

static int pop_i(SVM_VirtualMachine *svm) {
  --svm->sp;
  return svm->stack[svm->sp].ival;
}

static void write_i(SVM_Value* head, uint32_t offset, uint32_t idx, int iv) {
  head[offset+idx].ival = iv;
}

static int read_i(SVM_Value *head, uint32_t offset, uint32_t idx) {
  return head[offset+idx].ival;
}

static void write_global_i(SVM_VirtualMachine* svm, uint32_t idx, int iv) {
  write_i(svm->global_variables, 0, idx, iv);
}

static int read_global_i(SVM_VirtualMachine *svm, uint32_t idx) {
  return read_i(svm->global_variables, 0, idx);
}

static void parse(SVM_VirtualMachine *svm) {
  uint8_t *pos = code_buf;
  parse_header(&pos);
  svm->constant_pool_count = read_int(&pos);
  svm->constant_pool = (SVM_Constant *)MEM_malloc(sizeof(SVM_Constant) * svm->constant_pool_count);

  uint8_t type;
  for(int i = 0; i < svm->constant_pool_count; ++i) {
    switch(type = read_byte(&pos)) {
      case SVM_INT: {
        int v = read_int(&pos);
        svm->constant_pool[i].type = SVM_INT;
        svm->constant_pool[i].u.c_int = v;
        break;
      }
      case SVM_DOUBLE: {
        double dv = read_double(&pos);
        svm->constant_pool[i].type = SVM_DOUBLE;
        svm->constant_pool[i].u.c_double = dv;
        break;
      }
      default: {
        fprintf(stderr, "undefined constant type\n in parse");
        exit(1);
      }
    }
  }

  svm->global_variable_count = read_int(&pos);
  svm->global_variables = (SVM_Value *)MEM_malloc(sizeof(SVM_Value) * svm->global_variable_count);
  svm->global_variable_types = (uint8_t *)MEM_malloc(sizeof(uint8_t) * svm->global_variable_count);
  for (int i = 0; i < svm->global_variable_count; ++i)
    svm->global_variable_types[i] = read_byte(&pos);

  svm->code_size = read_int(&pos);
  svm->code = (uint8_t *)MEM_malloc(svm->code_size);
  memcpy(svm->code, pos, svm->code_size);
  pos += svm->code_size;
  svm->stack_size = read_int(&pos);

//#ifdef DEBUG
  fprintf(stderr, "constant_pool_count = %d\n", svm->constant_pool_count);
  fprintf(stderr, "global_variable_count = %d\n", svm->global_variable_count);
  for(int i = 0; i < svm->global_variable_count; i++) {
    switch(svm->global_variable_types[i]) {
      case SVM_INT: {
        fprintf(stderr, "INT\n");
        break;
      }
      case SVM_DOUBLE: {
        fprintf(stderr, "DOUBLE\n");
        break;
      }
    }
  }
  fprintf(stderr, "code_size = %d\n", svm->code_size);
  fprintf(stderr, "stack_size = %d\n", svm->stack_size);
//#endif
}

static void init_svm(SVM_VirtualMachine* svm) {
  svm->stack = (SVM_Value *)MEM_malloc(sizeof(SVM_Value) * svm->stack_size);
  svm->stack_value_type = (uint8_t *)MEM_malloc(sizeof(uint8_t) * svm->stack_size);
  svm->pc = 0;
  svm->sp = 0;

  for(int i = 0; i < svm->global_variable_count; ++i) {
    switch(svm->global_variable_types[i]){
      case SVM_INT: {
        svm->global_variables[i].ival = 0;
        break;
      }
      case SVM_DOUBLE: {
        svm->global_variables[i].dval = 0.0;
        break;
      }
      default: {
        fprintf(stderr, "no such svm type\n");
        exit(1);
      }
    }
  }
}

static void delete_svm(SVM_VirtualMachine* svm) {
  MEM_free(svm->constant_pool);
  MEM_free(svm->global_variables);
  MEM_free(svm->functions);
  MEM_free(svm->stack);
  MEM_free(svm);
}

static void show_status(SVM_VirtualMachine *svm) {
  fprintf(stderr, "--- global variable ---\n");
  for(int i = 0; i < svm->global_variable_count; i++) {
    switch (svm->global_variable_types[i]) {
      case SVM_INT: {
        fprintf(stderr, "[%d:svm_int] = %d\n", i, svm->global_variables[i].ival);
        break;
      }
      case SVM_DOUBLE: {
        fprintf(stderr, "[%d:svm_double] = %lf\n", i, svm->global_variables[i].dval);
        break;
      }
      default: {
        fprintf(stderr, "no such svm type\n");
        exit(1);
      }
    }
  }

  fprintf(stderr, "--- stack ---\n");
  for (int i = (svm->sp - 1); i >= 0; --i) {
    switch(svm->stack_value_type[i]) {
      case SVM_INT: {
        printf("[%d:svm_int] = %d\n", i, svm->stack[i].ival);
        break;
      }
      case SVM_DOUBLE: {
        printf("[%d:svm_dbl] = %lf\n", i, svm->stack[i].dval);
        break;
      }
      default: {
        fprintf(stderr, "no such svm type\n");
        exit(1);
      }
    }
  }

}

static void svm_run(SVM_VirtualMachine* svm) {
  //bool running = true;
  int running = 1;

  uint8_t op = 0;
  while(running) {
    switch (op = fetch(svm)) {
      case SVM_PUSH_INT: {
        uint16_t s_idx = fetch2(svm);
        int v = read_static_int(svm, s_idx);
        push_i(svm, v);
        break;
      }

      case SVM_PUSH_DOUBLE: {
        uint16_t s_idx = fetch2(svm);
        double dv = read_static_double(svm, s_idx);
        push_dv(svm, dv);
        break;

      }
      case SVM_POP_STATIC_INT: {
        uint16_t s_idx = fetch2(svm);
        int iv = pop_i(svm);
        write_global_i(svm, s_idx, iv);
        push_i(svm, iv);
        break;
      }
      case SVM_PUSH_STATIC_INT: {
        uint16_t s_idx = fetch2(svm);
        int iv = read_global_i(svm, s_idx);
        push_i(svm, iv);
        break;
      }
      case SVM_ADD_INT: {
        int iv1 = pop_i(svm);
        int iv2 = pop_i(svm);
        push_i(svm, (iv1+iv2));
        break;
      }
      /*
      case SVM_PUSH_FUNCTION: {
        uint16_t idx = fetch2(svm);
        push_i(svm, idx);
        break;
      }
      case SVM_INVOKE: {
        uint16_t f_idx = pop_i(svm);
        switch(svm->functions[f_idx].f_type) {
          case NATIVE_FUNCTION: {
            SVM_Value val = svm->functions[f_idx].u.n_func(svm, &svm->stack[svm->sp], svm->functions[f_idx].arg_count);
            svm->sp -= svm->functinos[f_idx].arg_count;
            svm->stack[svm->sp++] = val;
            break;
          }
          default: {
            fprintf(stderr, "no such function type in invoke\n");
            exit(1);
          }
        }
        break;
      }
      */
      case SVM_POP: {
        pop_i(svm);
        break;
      }
      default: {
        fprintf(stderr, "unknown opcode: %02x in svm_run\n", op);
        show_status(svm);
        exit(1);
      }
    }
    running = svm->pc < svm->code_size;
  }
  show_status(svm);
}

int main(int argc, char **argv) {
  if(argc != 2) {
    fprintf(stderr, "Usage: ./svm a.csb");
    exit(1);
  }

  FILE *fp = fopen(argv[1], "rb");
  if(!fp) {
    fprintf(stderr, "Cannot find %s\n", argv[1]);
    exit(1);
  }

  if(load_file_to_buf(fp)) {
    fprintf(stderr, "load_file_to_buf failure\n");
    exit(1);
  }

  SVM_VirtualMachine *svm = (SVM_VirtualMachine *)MEM_malloc(sizeof(SVM_VirtualMachine));
  if(!svm) {
    fprintf(stderr, "malloc failure\n");
    exit(1);
  }

  parse(svm);
  init_svm(svm);
  svm_run(svm);

  delete_svm(svm);
}

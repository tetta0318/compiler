#include "MEM.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MEM_module *head = NULL;

void *MEM_malloc(size_t size) {
  MEM_module *module;

  module = (MEM_module *)malloc(sizeof(MEM_module));
  if (!module) {
    printf("malloc failure in memory.c:12\n");
    return NULL;
  }

  module->ptr = (void *)malloc(size);
  if (!module->ptr) {
    printf("malloc failure\n");
    free(module);
    return NULL;
  }
  module->buf_size = size;
  module->next = head;
  head = module;

  return module->ptr;
}

/* size は「新しい合計サイズ」(標準の realloc と同じ意味) */
void *MEM_realloc(void *ptr, size_t size) {
  MEM_module *entry;
  void *new_ptr;

  /* realloc(NULL, size) は malloc(size) と同じ */
  if (ptr == NULL)
    return MEM_malloc(size);

  entry = find_module(ptr);
  if (!entry)
    return NULL;

  /* 戻り値を受け取る: ブロックが移動することがある */
  new_ptr = realloc(entry->ptr, size);
  if (!new_ptr) {
    printf("realloc failure in memory.c\n");
    return NULL; /* 元のブロックは有効なまま */
  }

  /* 管理情報を新しいブロックに合わせる */
  entry->ptr = new_ptr;
  entry->buf_size = size;

  return new_ptr;
}

void MEM_free(void *ptr) {
  MEM_module *entry = head;
  MEM_module *prev = NULL;

  for (; entry; entry = entry->next) {
    if (entry->ptr == ptr)
      break;
    prev = entry;
  }

  if (!entry)
    return;

  if (prev == NULL)
    head = entry->next;
  else
    prev->next = entry->next;

  free(entry->ptr);
  free(entry);
}

/* 文字列を MEM_malloc で確保した領域に複製する (MEM_free で解放) */
char *MEM_strdup(const char *str) {
  size_t size;
  char *ptr;

  if (str == NULL)
    return NULL;

  size = strlen(str) + 1; /* 終端の '\0' 分 */
  ptr = (char *)MEM_malloc(size);
  if (!ptr)
    return NULL;

  memcpy(ptr, str, size);
  return ptr;
}

void MEM_dump_memory() {
  MEM_module *entry = head;

  if (!entry) {
    printf("no allocated memory\n");
    return;
  }

  while (entry) {
    unsigned char *buf = entry->ptr;

    printf("-------------------------\n");
    printf("size %zu, head:%p\n", entry->buf_size, entry->ptr);
    printf("-------------------------\n");
    for (int i = 0; i < entry->buf_size; i++) {
      printf("%02x ", (unsigned int)buf[i]);
      if ((i + 1) % 16 == 0)
        printf("\n");
    }

    printf("\n");
    entry = entry->next;
  }

  return;
}

MEM_module *find_module(void *ptr) {
  MEM_module *entry;

  for (entry = head; entry; entry = entry->next) {
    if (entry->ptr == ptr)
      return entry;
  }

  printf("module not found\n");
  return NULL;
}

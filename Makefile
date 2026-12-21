CC      = gcc
CFLAGS  = -g -Wall
YACC    = bison --yacc -dv
GPERF   = gperf -tT -L ANSI-C

# make DEBUG=1 で -DDEBUG を付けてビルドする
# (切り替えたときは make clean してからビルドし直す)
ifeq ($(DEBUG),1)
CFLAGS += -DDEBUG
endif

MEMORY  = MEM_module/memory.o MEM_module/storage.o
SVM     = svm/opcode.o
OBJS    = y.tab.o yylex.o id1.o create.o visitor.o meanvisitor.o codegenvisitor.o traversor.o util.o interface.o $(SVM)

TARGETS = prst astt treet visitort meant memtest codegent svm/svm

all: $(TARGETS)

prst: parsetest.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

astt: asttest.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

treet: treetest.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

visitort: visitor_test.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

meant: meantest.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

codegent: codegent.o $(OBJS) $(MEMORY)
	$(CC) -o $@ $^

memtest: MEM_module/memtest.o $(MEMORY)
	$(CC) -o $@ $^

svm/svm: svm/svm.o $(SVM) $(MEMORY)
	$(CC) -o $@ $^

y.tab.c y.tab.h: grammer.y
	$(YACC) grammer.y

id1.c: id1.key
	$(GPERF) $< > $@

# サブディレクトリの .c も同じ場所に .o を作る
%.o: %.c
	$(CC) -c $(CFLAGS) -o $@ $<

# ヘッダ依存 (csua.h は MEM.h を、visitor.h は csua.h を include している)
MEM_H     = MEM_module/MEM.h
CSUA_H    = csua.h $(MEM_H)
VISITOR_H = visitor.h $(CSUA_H)

y.tab.o:          $(CSUA_H)
yylex.o:          yylex.h id1.h y.tab.h $(CSUA_H)
id1.o:            id1.h
create.o:         $(CSUA_H)
interface.o:      $(CSUA_H)
util.o:           $(CSUA_H)
visitor.o:        $(VISITOR_H)
meanvisitor.o:    $(VISITOR_H)
traversor.o:      $(VISITOR_H)
codegenvisitor.o: $(VISITOR_H) svm/svm.h
asttest.o:        $(CSUA_H)
treetest.o:       $(VISITOR_H)
visitor_test.o:   $(VISITOR_H)
meantest.o:       $(VISITOR_H)
codegent.o:       $(VISITOR_H) svm/svm.h
svm/opcode.o:     svm/svm.h
svm/svm.o:        svm/svm.h $(MEM_H)
MEM_module/memtest.o $(MEMORY): $(MEM_H)

clean:
	rm -f $(TARGETS) *.o MEM_module/*.o svm/*.o y.tab.c y.tab.h y.output

.PHONY: all clean

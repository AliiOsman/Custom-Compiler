CC      := gcc
CFLAGS  := -Wall -Wextra -Isrc

SRCS    := src/lexer.c src/parser.c src/symbols.c src/compiler.c
OBJS    := $(patsubst src/%.c,build/%.o,$(SRCS))

.PHONY: all lexer parser symbols codegen clean

all: lexer parser symbols codegen

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

lexer: build/lexer.o graders/lexer/LexerGrader.c
	$(CC) $(CFLAGS) -DTEST $^ -o build/lexer_grader

parser: build/lexer.o build/parser.o build/symbols.o graders/parser/ParserGrader.c
	$(CC) $(CFLAGS) -DTEST -Wno-missing-field-initializers -Wno-unused-parameter $^ -o build/parser_grader

symbols: build/lexer.o build/parser.o build/symbols.o build/compiler.o graders/symbols/SymbolGrader.c
	$(CC) $(CFLAGS) -DTEST -DTEST_COMPILER -Wno-missing-field-initializers -Wno-unused-parameter $^ -o build/symbols_grader

codegen: $(OBJS) graders/codegen/CodeGrader.c
	$(CC) $(CFLAGS) -DTEST $^ -o build/codegen_grader

clean:
	rm -rf build
src = $(wildcard src/*.c)
obj = $(patsubst src/%.c,bin/%.o,$(src))

CC = gcc
CFLAGS = -std=c17 -g -pedantic -Wall -Wextra -Werror \
	-Dfread=BANNED_fread \
	-Dfwrite=BANNED_fwrite \
	-Dfscanf=BANNED_fscanf \
	-Dfprintf=BANNED_fprintf \
	-Dfopen=BANNED_fopen \
	-Dfclose=BANNED_fclose \
	-Dsscanf=BANNED_sscanf \
	-Dsprintf=BANNED_sprintf \
	-Dsnprintf=BANNED_snprintf \
	-Dscanf=BANNED_scanf \
	-Dgets=BANNED_gets \
	-Dputs=BANNED_puts \
	-Dputchar=BANNED_putchar \
	-Dgetchar=BANNED_getchar \
	-Dfgetc=BANNED_fgetc \
	-Dfputc=BANNED_fputc \
	-Dfgets=BANNED_fgets \
	-Dfputs=BANNED_fputs

PFLAGS =
ifeq ($(shell uname -s),Linux)
	PFLAGS = -lnsl
endif

LDFLAGS = $(PFLAGS)

all: clean server

server: $(obj)
	@($(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS))

run: server
	@(echo "--- Build complete ---")
	@(./server 9545)

task-run: clean server
	@(echo "*--------------* build complete *--------------*")
	@(./server 9545)
	@(echo "")
	@(exec /opt/homebrew/bin/zsh && cd ~/tufts_dev/cs_112/cs112_a3)

rebuild-cc: clean
	@(echo "*--------* rebuilding compile_commands *-------*")
	@(bear --output bin/compile_commands.json -- make server)


# Compile src/foo.c into build/foo.o (ensure bin/ exists first)
bin/%.o: src/%.c | bin
	@($(CC) $(CFLAGS) -c -o $@ $<)

# Create the output directory
bin:
	@(mkdir -p $@)

.PHONY: clean run task-run
clean:
	@(rm -rf bin/*.o server)
	@(echo "* project cleaned *")

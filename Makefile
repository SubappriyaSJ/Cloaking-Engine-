CC      = gcc
CFLAGS  = -Wall -Wextra -g -Iinclude
LDFLAGS = -ldl

APP_SRC = src/main.c src/proc.c src/cloak_core.c src/auth.c src/persist.c src/logger.c src/ui.c
APP_OUT = cloak_engine
LIB_SRC = lib/cloak_hook.c
LIB_OUT = lib/cloak_hook.so

.PHONY: all app lib clean

all: app lib

app:
        $(CC) $(CFLAGS) -o $(APP_OUT) $(APP_SRC) $(LDFLAGS)

lib:
        $(CC) $(CFLAGS) -shared -fPIC -o $(LIB_OUT) $(LIB_SRC) $(LDFLAGS)

clean:
        rm -f $(APP_OUT) $(LIB_OUT)




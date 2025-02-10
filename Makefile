TARGET_EXEC	:= flucky-luke

CC		:= gcc -g
SRCS		:= $(wildcard *.c)
HEADERS		:= $(wildcard *.h)
OBJS		:= $(SRCS:.c=.o)
LDFLAGS		:= -lreadline
XCB_LDFLAGS	:= $(shell pkg-config --libs xcb)
XCB_CFLAGS	:= $(shell pkg-config --cflags xcb)
CFLAGS		:= -std=c23 -D_DEFAULT_SOURCE $(XCB_CFLAGS)

all:		$(TARGET_EXEC)

clean:
		rm -f *.o $(TARGET_EXEC)

compile_commands.json:	clean
		compiledb make all

$(TARGET_EXEC):	$(OBJS) $(HEADERS)
		$(CC) $(OBJS) $(XCB_LDFLAGS) $(LDFLAGS) -o $@

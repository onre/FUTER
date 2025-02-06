TARGET_EXEC	:= flucky-luke

CC		:= gcc -g
SRCS		:= $(wildcard *.[ch])
OBJS		:= $(SRCS:.c=.o)
XCB_LDFLAGS	:= $(shell pkg-config --libs xcb)
CFLAGS		:= $(shell pkg-config --cflags xcb)

all:		$(TARGET_EXEC)

clean:
		rm -f *.o $(TARGET_EXEC)	

$(TARGET_EXEC):	$(OBJS)
		$(CC) $(OBJS) $(XCB_LDFLAGS) $(LDFLAGS) -o $@

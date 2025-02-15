TARGET_EXEC	:= u

CC		:= gcc -g
SRCS		:= hpgl.c main.c mem.c serial.c scaler.c ubject.c u.c uhast.c x11.c $(wildcard utterance/*.c)
HEADERS		:= $(wildcard *.h) $(wildcard utterance/*.h) uvers.h
OBJS		:= $(SRCS:.c=.o)
LDFLAGS		:= -lreadline -lhistory
XCB_LDFLAGS	:= $(shell pkg-config --libs xcb)
XCB_CFLAGS	:= $(shell pkg-config --cflags xcb)
CFLAGS		:= -std=c23 -D_DEFAULT_SOURCE $(XCB_CFLAGS)

UHASTER_OBJS	:= uhaster.o uhast.o mem.o

.PHONY:		uvers.h clean

all:		$(TARGET_EXEC)
u.o:		uvers.h

uhaster:	$(UHASTER_OBJS)
		$(CC) $(UHASTER_OBJS) -o $@

uvers.h:
		sed s,@@UVERS@@,$$( echo $$(( $$(date +%s) - 1738662709 ))),g \
		< $@.in > $@

clean:
		rm -f *.o $(TARGET_EXEC)

compile_commands.json:	clean
		compiledb make all

$(TARGET_EXEC):	$(OBJS) $(HEADERS) uvers.h
		$(CC) $(OBJS) $(XCB_LDFLAGS) $(LDFLAGS) -o $@

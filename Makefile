TARGET_EXEC	:= u

CC		:= gcc -g
LDFLAGS		:= -lreadline -lhistory
XCB_LDFLAGS	:= $(shell pkg-config --libs xcb xcb-aux)
XCB_CFLAGS	:= $(shell pkg-config --cflags xcb)
CFLAGS		:= -std=c23 -D_DEFAULT_SOURCE $(XCB_CFLAGS)

SRCS		:= hpgl.c main.c mem.c serial.c scaler.c ubject.c u.c uhast.c x11.c $(wildcard utterance/*.c)
HEADERS		:= $(wildcard *.h) $(wildcard utterance/*.h) uvers.h
OBJS		:= $(SRCS:.c=.o)

UHASTER_OBJS	:= uhaster.o uhast.o mem.o
HERSHEY_OBJS	:= hershey.o x11.o scaler.o

FUTER_SRCS	:= $(wildcard futer/*.c)
FUTER_HEADERS	:= $(wildcard futer/*.h)
FUTER_OBJS	:= $(FUTER_SRCS:.c=.o)

.PHONY:		uvers.h clean wc

all:		$(TARGET_EXEC)

libfuter.a:	$(FUTER_OBJS) $(FUTER_HEADERS)
		ar rcs $@ $(FUTER_OBJS)

futertest:	libfuter.a futertest.o
		$(CC) futertest.o libfuter.a $(XCB_LDFLAGS) $(LDFLAGS) -o $@

u.o:		uvers.h

uhaster:	$(UHASTER_OBJS)
		$(CC) $(UHASTER_OBJS) -o $@

hersheytest:	$(HERSHEY_OBJS) hersheytest.o
		$(CC) $(HERSHEY_OBJS) hersheytest.o \
		$(XCB_LDFLAGS) $(LDFLAGS) -o $@

hersheyinfo:	$(HERSHEY_OBJS) hersheyinfo.o
		$(CC) $(HERSHEY_OBJS) hersheyinfo.o \
		$(LDFLAGS) -o $@

ITH		:= futer/util/indextoheader
ITH_OBJS	:= $(ITH).o

HERSHEY_DATADIR	:= futer/data

futer/util/indextoheader:	$(ITH_OBJS)
		$(CC) $(ITH_OBJS) $(LDFLAGS) -o $@

futer/hershey_index.h:	$(ITH)
		$(ITH) < $(HERSHEY_DATADIR)/hersheyindex.txt > $@

uvers.h:
		sed s,@@UVERS@@,$$( echo $$(( $$(date +%s) - 1738662709 ))),g \
		< $@.in > $@

clean:
		rm -f *.o futer/*.o utterances/*.o libfuter.a $(TARGET_EXEC) core core.*

compile_commands.json:	clean
		compiledb make all

$(TARGET_EXEC):	$(OBJS) $(HEADERS) uvers.h
		$(CC) $(OBJS) $(XCB_LDFLAGS) $(LDFLAGS) -o $@

wc:
		wc -l $$(find * -name \*.c -print -or -name \*.h -print)

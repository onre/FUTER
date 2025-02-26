TARGET_EXEC	:= u

CC		:= gcc -g
TARGET_LDFLAGS	:= -lreadline -lhistory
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

UTIL_DIR	:= futer/util

HERSHEY_DATA_DIR	:= futer/data

# converts hershey character index into a header

ITH_EXEC		:= indextoheader
ITH_OBJS		:= $(UTIL_DIR)/$(ITH_EXEC).o
ITH			:= $(UTIL_DIR)/$(ITH_EXEC)
HERSHEY_INDEX_H		:= futer/hershey_index.h
HEADERS			:= $(HEADERS) $(HERSHEY_INDEX_H)

# same for hershey-to-unicode map 

UMTH_EXEC		:= unicodemaptoheader
UMTH_OBJS		:= $(UTIL_DIR)/$(UMTH_EXEC).o
UMTH			:= $(UTIL_DIR)/$(UMTH_EXEC)
HERSHEY_UCMAP_H		:= futer/hershey_unicode_map.h
HEADERS			:= $(HEADERS) $(HERSHEY_UCMAP_H)

# same for hershey glyph class catalog 

CTH_EXEC		:= classestoheader
CTH_OBJS		:= $(UTIL_DIR)/$(CTH_EXEC).o
CTH			:= $(UTIL_DIR)/$(CTH_EXEC)
HERSHEY_CLASS_H		:= futer/hershey_classes.h
HEADERS			:= $(HEADERS) $(HERSHEY_CLASS_H)

# test and utility targets

OTHER_TARGETS		:= uhaster hersheytest futertest hersheyinfo

# no variable assignments further down, please...

.PHONY:		uvers.h clean wc compile_commands.json

all:		$(TARGET_EXEC) futertest

futer/hershey.o: $(HEADERS)

libfuter.a:	$(FUTER_OBJS) $(FUTER_HEADERS)
		ar rcs $@ $(FUTER_OBJS)

futertest:	libfuter.a futertest.o $(HEADERS)
		$(CC) futertest.o libfuter.a $(XCB_LDFLAGS) $(LDFLAGS) -o $@

u.o:		uvers.h

uvers.h:
		sed s,@@UVERS@@,$$( echo \
		$$(( $$(date +%s) - 1738662709 ))),g \
		< $@.in > $@

uhaster:	$(UHASTER_OBJS)
		$(CC) $(UHASTER_OBJS) -o $@

hersheytest:	$(HERSHEY_OBJS) hersheytest.o
		$(CC) $(HERSHEY_OBJS) hersheytest.o \
		$(XCB_LDFLAGS) $(LDFLAGS) -o $@

hersheyinfo:	$(HERSHEY_OBJS) hersheyinfo.o
		$(CC) $(HERSHEY_OBJS) hersheyinfo.o \
		$(LDFLAGS) -o $@

$(TARGET_EXEC):		$(OBJS) $(HEADERS) uvers.h
		$(CC) $(OBJS) $(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) \
		-o $@

hersheybrowse:	libfuter.a hersheybrowse.o
		$(CC) hersheybrowse.o libfuter.a \
		$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) \
		-o $@

# utilities for generating headers

$(CTH):			$(CTH_OBJS)
			$(CC) $(CTH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_CLASS_H):	$(CTH)
			$(CTH) < \
			$(HERSHEY_DATA_DIR)/hersheyclasses.txt > $@

$(ITH):			$(ITH_OBJS)
			$(CC) $(ITH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_INDEX_H):	$(ITH)
			$(ITH) < \
			$(HERSHEY_DATA_DIR)/hersheyindex.txt > $@

$(UMTH):		$(UMTH_OBJS)
			$(CC) $(UMTH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_UCMAP_H):	$(UMTH)
			$(UMTH) < \
			$(HERSHEY_DATA_DIR)/hersheyunicodemap.csv > $@

# housekeeping targets

compile_commands.json:	clean
			compiledb make all

wc:
			wc -l $$(find * -name \*.c -print \
			-or -name \*.h -print)

clean:
	rm -f *.o futer/*.o utterances/*.o libfuter.a core core.* \
	$(OTHER_TARGETS) $(TARGET_EXEC) \
	$(ITH_OBJS)		$(CTH_OBJS)		$(UMTH_OBJS) \
	$(ITH)			$(CTH)			$(UMTH) \
	$(HERSHEY_CLASS_H)	$(HERSHEY_INDEX_H)	$(HERSHEY_UCMAP_H)

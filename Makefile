TARGET_EXEC	:= hersheybrowse

CC		:= gcc
TARGET_LDFLAGS	:= -lreadline -lhistory -lpthread
XCB_LDFLAGS	:= $(shell pkg-config --libs xcb xcb-aux xcb-image xcb-errors)
XCB_CFLAGS	:= $(shell pkg-config --cflags xcb)
LDFLAGS		:= 
CFLAGS		:= -g -Wall -std=c23 -DDEBUG -D_GNU_SOURCE -D_DEFAULT_SOURCE -I. $(XCB_CFLAGS)

# SRCS		:= hpgl.c main.c mem.c serial.c scaler.c x11.c $(TARGET_EXEC).c

SRCS		:= $(TARGET_EXEC).c

HEADERS		:= mem.h scaler.h serial.h x11.h hpgl.h macros.h flucky-luke.h os.h
OBJS		:= $(SRCS:.c=.o)

HERSHEY_OBJS	:= hershey.o x11.o scaler.o

SANITIZER_CFLAGS	:= -fsanitize=address,undefined 
SANITIZER_LDFLAGS	:= -fsanitize=address,undefined 

# because u can!

U_EXEC			:= u
U_LDFLAGS		:= -lreadline -lhistory
U_SRCS			:= u.c uhast.c ubject.c u_main.c $(wildcard utterance/*.c)
U_OBJS			:= $(U_SRCS:.c=.o)
U_HEADERS		:= u.h uhast.h ubject.h ustat.h utype.h uvers.h $(wildcard utterance/*.h)
U_TESTS			:= $(wildcard utest/*.u)

# uhaster is the u has table test binary

UHASTER_OBJS	:= uhaster.o uhast.o mem.o

# u out

# THIS IS THE FUTER

FUTER			:= libfuter.a

FUTER_SRCS		:= $(wildcard futer/*.c)
FUTER_HEADERS		:= $(wildcard futer/*.h)
FUTER_OBJS		:= $(FUTER_SRCS:.c=.o)

FUTER_DATA_DIR		:= futer/data
FUTER_DEMO_DIR		:= futer/demos
FUTER_TEST_DIR		:= futer/tests

FUTER_DEMO_CFLAGS	:= -I. -Ifuter
FUTER_DEMO_SRCS		:= $(wildcard $(FUTER_DEMO_DIR)/*.c)
FUTER_DEMO_OBJS		:= $(FUTER_DEMO_SRCS:.c=.o)
FUTER_DEMOS		:= $(FUTER_DEMO_SRCS:.c=)

FUTER_TEST_SRCS		:= $(wildcard $(FUTER_TEST_DIR)/*.c)
FUTER_TEST_OBJS		:= $(FUTER_TEST_SRCS:.c=.o)
FUTER_TEST_CFLAGS	:= -I. -Ifuter
FUTER_TESTS		:= $(FUTER_TEST_SRCS:.c=)

FUTILITY_DIR		:= futer/util

LIBFUTER_SONAME		:= libfuter.so.0
LIBFUTER_LDFLAGS	:= -shared -Wl,-soname,$(LIBFUTER_SONAME)

COLORS_TO_H_EXEC	:= colorstoheader
COLORS_TO_H_SRCS	:= $(FUTILITY_DIR)/$(COLORS_TO_H_EXEC).c
COLORS_TO_H_OBJS	:= $(COLORS_TO_H_SRCS:.c=.o)
COLORS_TO_H		:= $(FUTILITY_DIR)/$(COLORS_TO_H_EXEC)

# converts hershey character index into a header

ITH_EXEC		:= indextoheader
ITH_OBJS		:= $(FUTILITY_DIR)/$(ITH_EXEC).o
ITH			:= $(FUTILITY_DIR)/$(ITH_EXEC)
HERSHEY_INDEX_H		:= futer/hershey_index.h
HERSHEY_HEADERS		:= $(HERSHEY_HEADERS) $(HERSHEY_INDEX_H)

# same for hershey-to-unicode map 

UMTH_EXEC		:= unicodemaptoheader
UMTH_OBJS		:= $(FUTILITY_DIR)/$(UMTH_EXEC).o
UMTH			:= $(FUTILITY_DIR)/$(UMTH_EXEC)
HERSHEY_UCMAP_H		:= futer/hershey_unicode_map.h
HERSHEY_HEADERS		:= $(HERSHEY_HEADERS) $(HERSHEY_UCMAP_H)

# same for hershey glyph class catalog 

CTH_EXEC		:= classestoheader
CTH_OBJS		:= $(FUTILITY_DIR)/$(CTH_EXEC).o
CTH			:= $(FUTILITY_DIR)/$(CTH_EXEC)
HERSHEY_CLASS_H		:= futer/hershey_classes.h
HERSHEY_HEADERS		:= $(HERSHEY_HEADERS) $(HERSHEY_CLASS_H)

# test and utility targets

OTHER_TARGETS		:= uhaster hersheytest hersheybrowse

# no variable assignments further down, please...

.PHONY:		uvers.h clean wc compile_commands.json

all:		kerningclub FUTER $(U_EXEC) $(FUTER_DEMOS)
# u could

$(U_EXEC):	$(U_OBJS)
		$(CC) $(U_OBJS) -o $@ $(U_LDFLAGS)

utest:		$(U_EXEC) $(U_TESTS)
		utest/run

u.o:		uvers.h

uvers.h:
		sed s,@@UVERS@@,$$( echo \
		$$(( $$(date +%s) - 1738662709 ))),g \
		< $@.in > $@

uhaster:	$(UHASTER_OBJS)
		$(CC) $(UHASTER_OBJS) -o $@


# FUTER from here on


$(FUTER_OBJS):		futer/futer.h futer/futypes.h futer/fucros.h futer/os.h futer/debug.h

FUTER:		futer
futer:		libfuter.a

futer/xcb.o:		futer/rgbpalette.h
futer/hershey.o:	$(HERSHEY_HEADERS)
futer/print.o:		futer/print.c
			$(CC) $(CFLAGS) -D_FUTER_FUTYPE_MAPS=1 -c -o $@ $<

futer/colorpicker.o:	futer/colorpicker.c
			$(CC) $(CFLAGS) -D_FUTER_PIXEL_MACROS=1 -c -o $@ $<

libfuter.a:	$(FUTER_OBJS) $(FUTER_HEADERS)
		ar rcs $@ $(FUTER_OBJS)

futer/rgbpalette.h:	$(COLORS_TO_H)
		$(COLORS_TO_H) < $(FUTER_DATA_DIR)/colors.txt > $@

$(FUTER_DEMO_DIR)/colorpicker:		$(FUTER_DEMO_DIR)/colorpicker.o libfuter.a
		$(CC) $(FUTER_DEMO_DIR)/colorpicker.o libfuter.a \
		$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) -o $@

$(FUTER_DEMO_DIR)/text:		$(FUTER_DEMO_DIR)/text.o libfuter.a
		$(CC) $(FUTER_DEMO_DIR)/text.o libfuter.a \
		$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) -o $@

$(FUTER_TEST_DIR)/%.o:	$(FUTER_TEST_DIR)/$*.c $(FUTER_SRCS)
	$(CC) $(CFLAGS) $(FUTER_TEST_CFLAGS) -c -o $@ $(FUTER_TEST_DIR)/$*.c

$(FUTER_TEST_DIR)/test_string:	$(FUTER_TEST_DIR)/test_string.o libfuter.a
	$(CC) $(FUTER_TEST_DIR)/test_string.o libfuter.a \
	$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) -o $@

#gcc -shared -Wl,-soname,your_soname \
#    -o library_name file_list library_list
libfuter.so:	$(FUTER_OBJS) $(FUTER_HEADERS)
		$(CC) $(LIBFUTER_LDFLAGS) -o $@ $(FUTER_OBJS) $(XCB_LDFLAGS)

# todo: cleanup

$(TARGET_EXEC):	$(OBJS) $(HEADERS) libfuter.a $(FUTER_HEADERS)
		$(CC) $(OBJS) libfuter.a \
		$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) -o $@

kerningclub.o:	kerningclub.h
kerningclub:	libfuter.a kerningclub.o 
		$(CC) kerningclub.o libfuter.a \
		$(XCB_LDFLAGS) $(TARGET_LDFLAGS) $(LDFLAGS) \
		-o $@

# test:		libfuter.a test.o $(HEADERS)
# 		$(CC) test.o libfuter.a $(XCB_LDFLAGS) $(LDFLAGS) -o $@

# futertest:	libfuter.a futertest.o $(HEADERS)
# 		$(CC) futertest.o libfuter.a $(XCB_LDFLAGS) $(LDFLAGS) -o $@

# hersheytest:	$(HERSHEY_OBJS) hersheytest.o
# 		$(CC) $(HERSHEY_OBJS) hersheytest.o \
# 		$(XCB_LDFLAGS) $(LDFLAGS) -o $@

# hersheyinfo:	$(HERSHEY_OBJS) hersheyinfo.o
# 		$(CC) $(HERSHEY_OBJS) hersheyinfo.o \
# 		$(LDFLAGS) -o $@

# utilities for generating headers

$(COLORS_TO_H):		$(COLORS_TO_H_OBJS)
			$(CC) $(COLORS_TO_H_OBJS) $(LDFLAGS) -o $@

$(CTH):			$(CTH_OBJS) futer/hershey_maps.h
			$(CC) $(CTH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_CLASS_H):	$(CTH)
			$(CTH) < \
			$(FUTER_DATA_DIR)/hersheyclasses.txt > $@

$(ITH):			$(ITH_OBJS)
			$(CC) $(ITH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_INDEX_H):	$(ITH)
			$(ITH) < \
			$(FUTER_DATA_DIR)/hersheyindex.txt > $@

$(UMTH):		$(UMTH_OBJS)
			$(CC) $(UMTH_OBJS) $(LDFLAGS) -o $@

$(HERSHEY_UCMAP_H):	$(UMTH)
			$(UMTH) < \
			$(FUTER_DATA_DIR)/hersheyunicodemap.csv > $@

# housekeeping targets

compile_commands.json:	clean
			@echo \>\> Checking compiledb command location...
			_T=$$(which compiledb) ; test -n "$${_T}" \
			|| exit 254
			compiledb make all

wc:
			wc -l $$(find * -name \*.c -print \
			-or -name \*.h -print)

clean:
	rm -f *.o futer/*.o libfuter.a core core.* \
	$(U_EXEC) $(U_OBJS) \
	$(OTHER_TARGETS) $(TARGET_EXEC) \
	$(ITH_OBJS)		$(CTH_OBJS)		$(UMTH_OBJS) \
	$(ITH)			$(CTH)			$(UMTH) \
	$(COLORS_TO_H)		$(COLORS_TO_H_OBJS)	$(FUTER_TEST_DIR)/*.o \
	$(HERSHEY_CLASS_H)	$(HERSHEY_INDEX_H)	$(HERSHEY_UCMAP_H) \
	$(FUTER_DEMOS)		$(FUTER_DEMO_OBJS)	kerningclub \
	$(FUTER_TEST_DIR)/test_string

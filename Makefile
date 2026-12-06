TARGET = dreamtelnet-bbs.elf
OBJS = src/main.o src/term.o src/session.o src/telnet.o src/draw.o src/net.o \
	src/input.o src/font_cp437.o src/phonebook.o src/bookfmt.o src/ui.o \
	src/sound.o src/osk.o src/vmu_banner.o src/dialup.o
LIBS = -lppp
CFLAGS += -DDREAMTELNET_MODEM

KOS_BUILD_SUBARCHS = pristine

all: rm-elf $(TARGET)

include $(KOS_BASE)/Makefile.rules

rm-elf:
	-rm -f $(TARGET)

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS) $(LIBS)

clean:
	-rm -f $(OBJS) $(TARGET)

.PHONY: all clean rm-elf

MODULE := engines/xentar

MODULE_OBJS = \
	anim.o \
	commonvars.o \
	debugger.o \
	demo.o \
	fight.o \
	font.o \
	fontdata.o \
	format.o \
	gph.o \
	icphost.o \
	icpscript.o \
	input.o \
	map.o \
	mdpc.o \
	menu.o \
	message.o \
	metaengine.o \
	music.o \
	save.o \
	screen.o \
	sound.o \
	status.o \
	text.o \
	textbox.o \
	vol.o \
	walk.o \
	xentar.o

# This module can be built as a plugin
ifeq ($(ENABLE_XENTAR), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o

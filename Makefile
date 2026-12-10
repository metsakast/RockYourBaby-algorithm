include ../shared.mk

SOURCES:=$(wildcard *.c)
CFLAGS+=-Werror
CFLAGS+=-DUSE_GUI
CFLAGS+=-DBOARD

include ../end.mk
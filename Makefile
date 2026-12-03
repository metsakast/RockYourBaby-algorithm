include ../shared.mk

SOURCES:=$(wildcard *.c)
CFLAGS+=-Werror
CFLAGS+=-DUSE_GUI

include ../end.mk
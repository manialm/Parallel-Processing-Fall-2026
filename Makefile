CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11 -pthread
LDFLAGS ?=
LDLIBS  ?= -pthread
TYPST   ?= typst

BUILD   := build
TARGET  := $(BUILD)/hw1
SRCS    := $(wildcard *.c)
OBJS    := $(SRCS:%.c=$(BUILD)/%.o)
DEPS    := $(OBJS:.o=.d)
PDF     := $(BUILD)/main.pdf

.PHONY: all run pdf clean

all: $(TARGET) $(PDF)

$(TARGET): $(OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(PDF): main.typ | $(BUILD)
	$(TYPST) compile $< $@

$(BUILD):
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

pdf: $(PDF)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

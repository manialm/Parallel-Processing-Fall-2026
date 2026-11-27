CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11 -pthread
LDFLAGS ?=
LDLIBS  ?= -pthread
TYPST   ?= typst

BUILD   := build
TARGET  := $(BUILD)/hw1
SRCS    := main.c log.c
OBJS    := $(SRCS:%.c=$(BUILD)/%.o)
DEPS    := $(OBJS:.o=.d)
PDF     := $(BUILD)/main.pdf

.PHONY: all run measure pdf clean

all: $(TARGET) $(PDF)

$(TARGET): $(OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(PDF): main.typ | $(BUILD)
	$(TYPST) compile $< $@

$(BUILD):
	mkdir -p $@

N ?= 16

run: $(TARGET)
	./$(TARGET) $(N)

measure: $(BUILD)/measure
	./$(BUILD)/measure

$(BUILD)/measure: measure.c log.c | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ measure.c log.c $(LDLIBS) -lm

pdf: $(PDF)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

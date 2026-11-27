CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11 -pthread

USE_PAUSE ?= 1
ifeq ($(USE_PAUSE),1)
	CFLAGS += -DUSE_PAUSE
endif

LDFLAGS ?=
LDLIBS  ?= -pthread
TYPST   ?= typst

BUILD   := build
TARGET  := $(BUILD)/hw1
SRCS    := main.c log.c peterson.c tas.c ttas.c ttas_backoff.c ticket.c pthread_lock.c
OBJS    := $(SRCS:%.c=$(BUILD)/%.o)
DEPS    := $(OBJS:.o=.d)
PDF     := $(BUILD)/main.pdf

.PHONY: all run measure fairness_test pdf clean record-serial check-runs

all: $(TARGET) $(PDF)

$(TARGET): $(OBJS) | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

$(PDF): main.typ | $(BUILD)
	$(TYPST) compile $< $@

$(BUILD):
	mkdir -p $@

N ?= 16
F ?= 0.5
LOCK ?= no_lock

run: $(TARGET)
	./$(TARGET) $(N) $(F) $(LOCK)

record-serial:
	python3 check_runs.py --record-serial

check-runs:
	python3 check_runs.py --lock $(LOCK) --N $(N) --F $(F) --runs 3

measure: $(BUILD)/measure
	./$(BUILD)/measure

$(BUILD)/measure: measure.c log.c | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ measure.c log.c $(LDLIBS) -lm

H ?= $(shell nproc)
FAIRNESS_C ?= 64
FAIRNESS_SECONDS ?= 1

fairness_test: $(BUILD)/fairness_test
	@set -e; \
	for lock in tas ttas ttas_backoff ticket pthread_mutex; do \
	  for n in $(H) $$((2 * $(H))); do \
	    ./$(BUILD)/fairness_test $$lock $$n $(FAIRNESS_C) $(FAIRNESS_SECONDS); \
	  done; \
	done

$(BUILD)/fairness_test: fairness_test.c log.c tas.c ttas.c ttas_backoff.c ticket.c pthread_lock.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

pdf: $(PDF)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

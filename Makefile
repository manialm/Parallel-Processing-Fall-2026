CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11 -pthread

USE_PAUSE ?= 1
ifeq ($(USE_PAUSE),1)
	CFLAGS += -DUSE_PAUSE
endif

LDFLAGS ?=
LDLIBS  ?= -pthread
TYPST   ?= typst
TYPST   ?= typst
SCRIPT_DIR := scripts

BUILD   := build
TARGET  := $(BUILD)/hw1
SRCS    := main.c log.c peterson.c tas.c ttas.c ttas_backoff.c ticket.c pthread_lock.c
OBJS    := $(SRCS:%.c=$(BUILD)/%.o)
DEPS    := $(OBJS:.o=.d)
PDF     := $(BUILD)/main.pdf

.PHONY: all run measure fairness_test uncontended_cost pdf clean record-serial check-runs sweep

all: $(TARGET) $(PDF)
.PHONY: plots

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
record-serial:
record-serial:
	python3 $(SCRIPT_DIR)/check_runs.py --record-serial

check-runs:
check-runs:
check-runs:
	python3 $(SCRIPT_DIR)/check_runs.py --lock $(LOCK) --N $(N) --F $(F) --runs 3

sweep:
	set -e; for lock in tas ttas ttas_backoff ticket pthread_mutex; do \
		for n in 1 2 4 8 16 32; do \
			for f in 0.5 0.1; do \
				python3 $(SCRIPT_DIR)/check_runs.py --lock $$lock --N $$n --F $$f --runs 3 --H 16; \
			done; \
		done; \
	done

measure: $(BUILD)/measure
	./$(BUILD)/measure

$(BUILD)/measure: measure.c log.c | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ measure.c log.c $(LDLIBS) -lm

H ?= $(shell nproc)
FAIRNESS_C ?= 64
FAIRNESS_SECONDS ?= 1

fairness_test: $(BUILD)/fairness_test
	python3 $(SCRIPT_DIR)/fairness_sweep.py --binary ./$(BUILD)/fairness_test --h $(H) \
		--c $(FAIRNESS_C) --seconds $(FAIRNESS_SECONDS)

UNCONTENDED_RUNS ?= 3
UNCONTENDED_CSV ?= csv/uncontended_cost.csv

uncontended_cost: $(TARGET)
	python3 $(SCRIPT_DIR)/uncontended_cost.py --binary ./$(TARGET) --runs $(UNCONTENDED_RUNS) \
		--output $(UNCONTENDED_CSV)

$(BUILD)/fairness_test: fairness_test.c log.c tas.c ttas.c ttas_backoff.c ticket.c pthread_lock.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

pdf: $(PDF)

PLOT_H ?= 16

plots:
	python3 $(SCRIPT_DIR)/plot_sweep.py --h $(PLOT_H)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

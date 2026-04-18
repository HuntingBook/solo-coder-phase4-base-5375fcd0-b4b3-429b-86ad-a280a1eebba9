CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -Iinclude -O2
TEST_CFLAGS := $(CFLAGS) -DUNIT_TEST
LDFLAGS :=
TEST_LDFLAGS := -lm

APP := student_mgmt
APP_SRCS := src/main.c src/list.c src/storage.c src/sort.c src/stats.c src/ui.c
TEST_SRCS := tests/test_main.c src/list.c src/storage.c src/sort.c src/stats.c

.PHONY: all run test clean

all: $(APP)

$(APP): $(APP_SRCS)
	$(CC) $(CFLAGS) -o $@ $(APP_SRCS) $(LDFLAGS)

run: $(APP)
	./$(APP)

test:
	$(CC) $(TEST_CFLAGS) -o test_runner $(TEST_SRCS) $(TEST_LDFLAGS)
	./test_runner

clean:
	rm -f $(APP) test_runner

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -O2
TARGET  = caesar
SRC     = src/main.c src/cipher.c

all: $(TARGET)

$(TARGET): $(SRC) src/cipher.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

test: $(TARGET)
	sh tests/run_tests.sh

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all test clean

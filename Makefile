CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Ilib

TARGET = tarsau

SRC = src/main.c \
      src/archive.c \
      src/extract.c \
      src/utils.c \
      src/validation.c

OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
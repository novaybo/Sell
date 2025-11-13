CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -lreadline
TARGET = Sell

Sell: Sell.c
	$(CC) $(CFLAGS) Sell.c -o $(TARGET) $(LDFLAGS)

run: Sell
	sudo ./$(TARGET)

clean:
	rm -f $(TARGET)
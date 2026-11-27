CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2
TARGET = log_analyzer

all: $(TARGET)

$(TARGET): log_analyzer.c
	$(CC) $(CFLAGS) log_analyzer.c -o $(TARGET)

clean:
	$(RM) $(TARGET) $(TARGET).exe analysis_report.txt

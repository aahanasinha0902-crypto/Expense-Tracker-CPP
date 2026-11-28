# Makefile for the Expense Tracker CLI
# Build:  make        Run:  ./expense_tracker        Clean:  make clean
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
TARGET   := expense_tracker
SOURCES  := src/main.cpp src/ExpenseManager.cpp src/Validation.cpp

all: $(TARGET)

$(TARGET): $(SOURCES) src/Colors.h src/Expense.h src/ExpenseManager.h src/Validation.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run clean

CXX      := g++
CC       := gcc
CXXFLAGS := -std=c++17 -Iinclude
CFLAGS   := -Iinclude
LDFLAGS  := -lglfw -lGL

TARGET := app
OBJS   := main.o glad.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

glad.o: glad.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean

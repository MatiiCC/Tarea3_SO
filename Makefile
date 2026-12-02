CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -lpthread
LDFLAGS = -lpthread

SRCS = disco.cpp simulador.cpp main.cpp
OBJS = $(SRCS:.cpp=.o)

TARGET = simulador

all: $(TARGET)

disco.o: disco.cpp disco.h
	$(CXX) $(CXXFLAGS) -c disco.cpp -o disco.o

simulador.o: simulador.cpp simulador.h disco.h
	$(CXX) $(CXXFLAGS) -c simulador.cpp -o simulador.o

main.o: main.cpp simulador.h disco.h
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f *.o $(TARGET)

.PHONY: all clean

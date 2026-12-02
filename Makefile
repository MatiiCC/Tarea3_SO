CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -lpthread
LDFLAGS = -lpthread

SRCS = disco.cpp main.cpp
OBJS = $(SRCS:.cpp=.o)

TARGET = simulador

all: $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f *.o $(TARGET)

.PHONY: all clean

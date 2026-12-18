CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude
SRC      = $(wildcard src/*.cpp)
TARGET   = exam_seating

all: $(TARGET)
$(TARGET): $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)
run: all
	./$(TARGET)
clean:
	rm -f $(TARGET)

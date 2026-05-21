CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -O2

TARGET = minidb
SRC = src/main.cpp src/db.cpp
OBJ = $(SRC:.cpp=.o)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) minidb.db
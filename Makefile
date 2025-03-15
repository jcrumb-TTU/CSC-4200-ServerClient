# Makefile for the Server and Client programs

CXX = g++
CXXFLAGS = -Wall -std=c++11
LDFLAGS = -lssl -lcrypto

# Targets
all: server client

server: Server.o
	$(CXX) -o Server Server.o $(LDFLAGS)

client: Client.o
	$(CXX) -o Client Client.o $(LDFLAGS)

Server.o: Server.cpp
	$(CXX) $(CXXFLAGS) -c Server.cpp

Client.o: Client.cpp
	$(CXX) $(CXXFLAGS) -c Client.cpp

clean:
	rm -f *.o Server Client
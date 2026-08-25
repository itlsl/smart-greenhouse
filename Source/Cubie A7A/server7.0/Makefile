#Makefile SmartHome

OBJ = server.o main.o sqlite.o
CXX = g++
GW = -g -Wall
LP = -lpthread
LQ = -lsqlite3

main: $(OBJ)
	$(CXX) -o $@ $(OBJ) $(GW) $(LP) $(LQ)

server.o: server.cpp server.h
	$(CXX) -c $< $(GW) $(LQ)

sqlite.o: sqlite.cpp sqlite.h
	$(CXX) -c $< $(GW) $(LQ)

main.o: main.cpp server.h
	$(CXX) -c $< $(GW) $(LP)

clean:
	rm -r *.o
	rm main
	rm data.db
	> esp8266.txt
	> esp32soil.txt


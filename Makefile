admin: admin.cpp vendor/httplib.h
	g++ -std=c++17 -O2 -Wall -pthread -o $@ admin.cpp -lsqlite3 -lcrypto -lcrypt

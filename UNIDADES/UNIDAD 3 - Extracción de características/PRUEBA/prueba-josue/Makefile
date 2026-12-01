all:
	g++ Principal.cpp -o vision.bin `pkg-config --cflags --libs opencv5`

run: all
	./vision.bin

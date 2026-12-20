.PHONY: all run clean

all:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j4

run: all
	./build/example

clean:
	rm -rf build

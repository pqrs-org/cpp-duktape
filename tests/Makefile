.PHONY: all clean

all:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j4
	ctest --test-dir build --output-on-failure

clean:
	rm -rf build

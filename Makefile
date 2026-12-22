.PHONY: debug release asan clean

debug:
	cmake -B build/debug -DCMAKE_BUILD_TYPE=Debug
	cmake --build build/debug
	./build/debug/voxel_engine

release:
	cmake -B build/release -DCMAKE_BUILD_TYPE=Release
	cmake --build build/release
	./build/release/voxel_engine

asan:
	cmake -B build/asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-g -fsanitize=address,undefined -fno-omit-frame-pointer"
	cmake --build build/asan
	ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=lsan.supp ./build/asan/voxel_engine 2> asan.txt

clean: 
	rm -r build

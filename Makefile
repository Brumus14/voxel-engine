.PHONY: debug release asan vg perf clean

debug:
	cmake -B build/debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-Wall -Wextra -Wpedantic"
	cmake --build build/debug
	./build/debug/voxel_engine

release:
	cmake -B build/release -DCMAKE_BUILD_TYPE=Release
	cmake --build build/release
	./build/release/voxel_engine

asan:
	cmake -B build/asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
	cmake --build build/asan
	ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=lsan.supp ./build/asan/voxel_engine 2> build/asan/log.txt

vg:
	cmake -B build/vg -DCMAKE_BUILD_TYPE=Debug
	cmake --build build/vg
	valgrind --log-file=build/vg/log.txt --suppressions=vg.supp ./build/vg/voxel_engine

perf:
	cmake -B build/perf -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_FLAGS="-fno-omit-frame-pointer"
	cmake --build build/perf
	perf record -g ./build/perf/voxel_engine

clean: 
	rm -r build

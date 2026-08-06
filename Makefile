BUILD_DIR := build

.PHONY: all configure static shared docs

all: static shared

configure:
	cmake -S . -B $(BUILD_DIR) -DBUILD_TESTING=OFF -DCLIB_BUILD_EXAMPLES=OFF

static: configure
	cmake --build $(BUILD_DIR) --target clib_static

shared: configure
	cmake --build $(BUILD_DIR) --target clib_shared

docs: configure
	doxygen Doxyfile

clean:
	make -C $(BUILD_DIR) clean

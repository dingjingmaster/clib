BUILD_DIR := build
CLIB_VERSION := 0.1.0
GENTOO_OVERLAY := packaging/gentoo
GENTOO_CATEGORY := dev-libs
GENTOO_PN := clib
GENTOO_P := $(GENTOO_PN)-$(CLIB_VERSION)
GENTOO_PKGDIR := $(GENTOO_OVERLAY)/$(GENTOO_CATEGORY)/$(GENTOO_PN)
GENTOO_DISTDIR ?= $(abspath $(GENTOO_OVERLAY)/distfiles)
GENTOO_DISTFILE := $(GENTOO_DISTDIR)/$(GENTOO_P).tar.gz

.PHONY: all configure static shared docs gentoo-dist emerge

all: static shared

configure:
	cmake -S . -B $(BUILD_DIR) -DBUILD_TESTING=OFF -DCLIB_BUILD_EXAMPLES=OFF

static: configure
	cmake --build $(BUILD_DIR) --target clib_static

shared: configure
	cmake --build $(BUILD_DIR) --target clib_shared

docs: configure
	doxygen Doxyfile

gentoo-dist:
	mkdir -p $(GENTOO_DISTDIR)
	git archive --format=tar --prefix=$(GENTOO_P)/ HEAD | gzip -n > $(GENTOO_DISTFILE)

emerge: gentoo-dist
	@if command -v pkgdev >/dev/null 2>&1; then \
		DISTDIR=$(GENTOO_DISTDIR) pkgdev manifest -m $(GENTOO_PKGDIR); \
	elif command -v ebuild >/dev/null 2>&1; then \
		(cd $(GENTOO_PKGDIR) && DISTDIR=$(GENTOO_DISTDIR) ebuild $(GENTOO_P).ebuild manifest); \
	else \
		printf '%s\n' 'pkgdev/ebuild not found; generated distfile only.'; \
	fi
	@printf '%s\n' 'Gentoo package: $(GENTOO_PKGDIR)'
	@printf '%s\n' 'Distfile: $(GENTOO_DISTFILE)'
	@printf '%s\n' 'On Gentoo, add packaging/gentoo as a local overlay, then run: emerge dev-libs/clib'

clean:
	make -C $(BUILD_DIR) clean

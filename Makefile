CC       ?= gcc
VERSION  ?= 1.1.0

PKGS     = sdl3 sdl3-image gio-2.0 libnotify x11

PREFIX    ?= /usr
BINDIR     = $(PREFIX)/bin
APPDIR     = $(PREFIX)/share/applications
ASSETSDIR  = $(PREFIX)/share/sshot

CFLAGS   ?= -O2 -g
CFLAGS   += -std=c99 -Wall -Wextra
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -DSSHOT_VERSION=\"$(VERSION)\" \
            -DSSHOT_ASSET_DIR=\"$(ASSETSDIR)/\" -MMD -MP \
            $(shell pkg-config --cflags $(PKGS))
LDLIBS   += $(shell pkg-config --libs $(PKGS)) -lm

SRC_DIR = src
OBJ_DIR = obj
OUT     = sshot

SOURCES = $(shell find $(SRC_DIR) -name '*.c')
OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SOURCES))
DEPS    = $(OBJECTS:.o=.d)
ASSETS  = $(wildcard $(SRC_DIR)/assets/*)

# ──────────────────────────────────────────────
# Targets
# ──────────────────────────────────────────────

.PHONY: all build run debug clean install uninstall _check_root

all: build

build: $(OUT)

$(OUT): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

## Incremental compilation; -MMD keeps header dependencies in obj/*.d
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

## Strict development build: every warning is an error
debug: CFLAGS = -O0 -g -std=c99 -Wall -Wextra -Wpedantic -Werror
debug: clean build

## Runs from the source tree; assets are found in src/assets
run: build
	./$(OUT)

clean:
	@rm -rf $(OBJ_DIR) $(OUT)
	@echo "Cleaned build artifacts."

-include $(DEPS)

# ──────────────────────────────────────────────
# Install / Uninstall
# DESTDIR is supported for packaging (no root check then).
# ──────────────────────────────────────────────

_check_root:
	@if [ -z "$(DESTDIR)" ] && [ "$$(id -u)" -ne 0 ]; then \
		echo "Error: This target must be run as root.  Use: sudo make install"; \
		exit 1; \
	fi

install: build _check_root
	@echo "Installing sshot..."
	install -Dm755 $(OUT)        $(DESTDIR)$(BINDIR)/$(OUT)
	install -Dm644 sshot.desktop $(DESTDIR)$(APPDIR)/sshot.desktop
	install -d                   $(DESTDIR)$(ASSETSDIR)
	install -m644 $(ASSETS)      $(DESTDIR)$(ASSETSDIR)/
	@if [ -z "$(DESTDIR)" ] && command -v update-desktop-database >/dev/null; then \
		update-desktop-database $(APPDIR); \
	fi
	@echo "Done. sshot installed to $(DESTDIR)$(BINDIR)/$(OUT)"

uninstall: _check_root
	@echo "Uninstalling sshot..."
	rm -f $(DESTDIR)$(BINDIR)/$(OUT)
	rm -f $(DESTDIR)$(APPDIR)/sshot.desktop
	rm -f $(addprefix $(DESTDIR)$(ASSETSDIR)/,$(notdir $(ASSETS)))
	-rmdir $(DESTDIR)$(ASSETSDIR)
	@if [ -z "$(DESTDIR)" ] && command -v update-desktop-database >/dev/null; then \
		update-desktop-database $(APPDIR); \
	fi
	@echo "Done."

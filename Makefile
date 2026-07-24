CXX ?= g++
AR ?= ar

BUILD_DIR ?= build
OBJ_DIR := $(BUILD_DIR)/obj
LIB_DIR := $(BUILD_DIR)/lib
BIN_DIR := $(BUILD_DIR)/bin
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
LIBINSTALL_DIR ?= $(PREFIX)/lib
RUN_DIR ?= /root/users

CPPFLAGS ?=
CXXFLAGS ?= -std=c++23 -Wall -Wextra -Wpedantic -O2 -fPIC
LDFLAGS ?=
LDLIBS ?= -pthread

INCLUDES := -Iinclude

LIB_NAME := libstudent_accounts.so
LIB := $(LIB_DIR)/$(LIB_NAME)

LIB_SRCS := \
	src/csv.cpp \
	src/logging.cpp \
	src/process.cpp \
	src/provision.cpp \
	src/synchronization.cpp \
	src/thread_pool.cpp \
	src/vpn.cpp

TOOL_SRCS := \
	tools/vpn_values.cpp \
	tools/add_users.cpp \
	tools/synchronize_accounts.cpp

LIB_OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/src/%.o,$(LIB_SRCS))
TOOL_BINS := \
	$(BIN_DIR)/vpn_values \
	$(BIN_DIR)/add_users \
	$(BIN_DIR)/synchronize_accounts

.PHONY: all build clean distclean install install-runtime uninstall users require-csv
.SECONDARY: $(LIB_OBJS) $(patsubst tools/%.cpp,$(OBJ_DIR)/tools/%.o,$(TOOL_SRCS))

all: build

build: $(LIB) $(TOOL_BINS)

$(LIB): $(LIB_OBJS) | $(LIB_DIR)
	$(CXX) -shared -o $@ $^ $(LDFLAGS) $(LDLIBS)

$(BIN_DIR)/%: $(OBJ_DIR)/tools/%.o $(LIB) | $(BIN_DIR)
	$(CXX) -o $@ $< -L$(LIB_DIR) -lstudent_accounts -Wl,-rpath,'$(LIBINSTALL_DIR)' -Wl,-rpath,'$$ORIGIN/../lib' $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/src/%.o: src/%.cpp | $(OBJ_DIR)/src
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/tools/%.o: tools/%.cpp | $(OBJ_DIR)/tools
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(LIB_DIR) $(BIN_DIR) $(OBJ_DIR)/src $(OBJ_DIR)/tools:
	mkdir -p $@

require-csv:
	@if [ -z "$(CSV)" ]; then \
		echo "Usage: make users CSV=/path/to/data.csv [OUT_DIR=/path/to/output]"; \
		exit 2; \
	fi

OUT_DIR ?= $(patsubst %/,%,$(dir $(CSV)))

users: all require-csv
	@mkdir -p "$(OUT_DIR)"
	@$(BIN_DIR)/vpn_values "$(CSV)" > "$(OUT_DIR)/person_codes.log"
	@cat "$(OUT_DIR)/person_codes.log"
	@$(BIN_DIR)/add_users "$(CSV)" > "$(OUT_DIR)/local_add.log" 2>&1 || { cat "$(OUT_DIR)/local_add.log"; exit 1; }
	@grep WARN "$(OUT_DIR)/local_add.log" || true
	@$(BIN_DIR)/synchronize_accounts > "$(OUT_DIR)/synchronization.log" 2>&1 || { cat "$(OUT_DIR)/synchronization.log"; exit 1; }
	@cat "$(OUT_DIR)/synchronization.log"

install: build install-runtime
	install -d "$(BINDIR)" "$(LIBINSTALL_DIR)"
	install -m 0755 $(TOOL_BINS) "$(BINDIR)/"
	install -m 0755 "$(LIB)" "$(LIBINSTALL_DIR)/"
	@if [ "$(LIBINSTALL_DIR)" = "/usr/local/lib" ] && command -v ldconfig >/dev/null 2>&1; then ldconfig; fi

install-runtime:
	install -d "$(RUN_DIR)"
	install -m 0644 runtime/root-users/Makefile "$(RUN_DIR)/Makefile"
	install -m 0644 runtime/root-users/gitignore "$(RUN_DIR)/.gitignore"

uninstall:
	rm -f "$(BINDIR)/vpn_values" "$(BINDIR)/add_users" "$(BINDIR)/synchronize_accounts"
	rm -f "$(LIBINSTALL_DIR)/$(LIB_NAME)"
	rm -f "$(RUN_DIR)/Makefile" "$(RUN_DIR)/.gitignore"
	@if [ "$(LIBINSTALL_DIR)" = "/usr/local/lib" ] && command -v ldconfig >/dev/null 2>&1; then ldconfig; fi

clean:
	rm -rf "$(BUILD_DIR)"

distclean: clean
	rm -rf bin

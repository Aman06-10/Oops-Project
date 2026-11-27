CXX := g++
CXX_STD ?= c++17
WARN_FLAGS := -Wall -Wextra -Wpedantic -Werror
CXXFLAGS := -std=$(CXX_STD) $(WARN_FLAGS) -Iinclude -O2
LDFLAGS :=

ifeq ($(DEBUG),1)
	CXXFLAGS := -std=$(CXX_STD) $(WARN_FLAGS) -Iinclude -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined
	LDFLAGS := -fsanitize=address,undefined
	BUILD_DIR := build_make/debug_$(CXX_STD)
else
	BUILD_DIR := build_make/$(CXX_STD)
endif

CORE_SRCS := $(shell find src -name '*.cpp' | sort)
CORE_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/obj/%.o,$(CORE_SRCS))

MAIN_SRC := apps/erl_hub_main.cpp
MAIN_OBJ := $(BUILD_DIR)/obj/apps/erl_hub_main.o
MAIN_BIN := $(BUILD_DIR)/erl_hub

TEST_SRCS := \
	tests/test_unit1_core.cpp \
	tests/test_unit2_memory_operators.cpp \
	tests/test_unit3_polymorphism.cpp \
	tests/test_unit4_streams_stl.cpp

TEST_BINS := $(patsubst tests/%.cpp,$(BUILD_DIR)/%,$(TEST_SRCS))

.PHONY: all debug test clean std11 std14 std17

all: $(MAIN_BIN) $(TEST_BINS)

$(BUILD_DIR)/obj/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/apps/%.o: apps/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/obj/tests/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(MAIN_BIN): $(CORE_OBJS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_OBJS) $(MAIN_OBJ) -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_%: $(CORE_OBJS) $(BUILD_DIR)/obj/tests/test_%.o
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_OBJS) $(BUILD_DIR)/obj/tests/test_$*.o -o $@ $(LDFLAGS)

debug:
	$(MAKE) DEBUG=1 CXX_STD=$(CXX_STD) all test

test: $(TEST_BINS)
	@for bin in $(TEST_BINS); do \
		echo "Running $$bin..."; \
		./$$bin || exit 1; \
	done

std11:
	$(MAKE) CXX_STD=c++11 all test

std14:
	$(MAKE) CXX_STD=c++14 all test

std17:
	$(MAKE) CXX_STD=c++17 all test

clean:
	rm -rf build_make build build_std11 build_std14 build_std17

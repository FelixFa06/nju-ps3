CXX := g++
BUILD := build
CPPFLAGS := -Iinclude
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic
ifeq ($(BUILD),build/debug)
CXXFLAGS += -O0 -g3 -D_GLIBCXX_ASSERTIONS
else
CXXFLAGS += -O2
endif

# 新模块只需放入对应的源码目录，目标文件保留原目录层次。
objects = $(patsubst %.cpp,$(BUILD)/%.o,$(sort $(shell find $(1) -name '*.cpp' -type f)))
LIB_OBJS := $(call objects,src)
CLI_OBJS := $(call objects,cli)
TEST_OBJS := $(call objects,tests)
LIB := $(BUILD)/libps3.a
CLI := $(BUILD)/graph_cli
TEST := $(BUILD)/test_runner

.PHONY: all test clean debug
.DELETE_ON_ERROR:
all: $(LIB) $(CLI)

$(CLI_OBJS): CPPFLAGS += -Icli
$(TEST_OBJS): CPPFLAGS += -Itests

$(BUILD)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

# 目录时间戳也会在移除源文件时变化，避免继续链接已经删除的模块。
$(LIB): $(LIB_OBJS) $(shell find src -type d)
	$(RM) $@
	$(AR) rcs $@ $(LIB_OBJS)

$(CLI): $(CLI_OBJS) $(LIB) $(shell find cli -type d)
	$(CXX) $(LDFLAGS) $(CLI_OBJS) $(LIB) $(LDLIBS) -o $@

$(TEST): $(TEST_OBJS) $(LIB) $(shell find tests -type d)
	$(CXX) $(LDFLAGS) $(TEST_OBJS) $(LIB) $(LDLIBS) -o $@

test: $(CLI) $(TEST)
	$(TEST)
	bash tests/cli.sh $(CLI)
	bash tests/docs.sh $(CLI)

debug:
	$(MAKE) BUILD=build/debug all build/debug/test_runner

clean:
	$(RM) -r build

-include $(LIB_OBJS:.o=.d) $(CLI_OBJS:.o=.d) $(TEST_OBJS:.o=.d)

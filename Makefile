CXX ?= g++
CPPFLAGS := -Icore -Iui -Ivendor/bezgui
CXXFLAGS ?= -std=c++20 -O1 -Wall -Wextra -pthread
BUILD_DIR ?= .build
SOURCES := core/ReadOnly.cpp core/RecoveredRemaster.cpp core/AimGuide.cpp core/CaptureWorker.cpp ui/menu.cpp ui/Overlay.cpp vendor/bezgui/bezgui.cpp vendor/bezgui/bezgui_draw.cpp vendor/bezgui/bezgui_tables.cpp vendor/bezgui/bezgui_widgets.cpp tests/checks.cpp tests/recovered_checks.cpp tests/aim_checks.cpp tests/startup_checks.cpp tests/worker_checks.cpp
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
.PHONY: verify preflight clean
preflight:
	python3 tools/checksums.py
	python3 tools/check_sources.py
	bash -n BUILD_IOS.command
verify: preflight
	$(MAKE) $(BUILD_DIR)/bezwrite_checks
	./$(BUILD_DIR)/bezwrite_checks
	python3 -m unittest discover -s tests -p '*_checks.py'
$(BUILD_DIR)/bezwrite_checks: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
clean:
	rm -rf .build
-include $(OBJECTS:.o=.d)

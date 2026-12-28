CXX ?= g++
CPPFLAGS := -Icore -Iui -Ivendor/imgui
CXXFLAGS ?= -std=c++20 -O1 -Wall -Wextra -pthread
SOURCES := core/ReadOnly.cpp core/RecoveredRemaster.cpp core/AimGuide.cpp core/CaptureWorker.cpp ui/menu.cpp ui/Overlay.cpp vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp tests/checks.cpp tests/recovered_checks.cpp tests/aim_checks.cpp tests/startup_checks.cpp tests/worker_checks.cpp
OBJECTS := $(patsubst %.cpp,.build/%.o,$(SOURCES))
.PHONY: verify audit clean
verify: .build/bezwrite_checks
	./.build/bezwrite_checks
	python3 tools/audit_sources.py
	python3 -m unittest discover -s tests -p '*_checks.py'
.build/bezwrite_checks: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@
.build/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
audit:
	python3 tools/audit_sources.py
clean:
	rm -rf .build
-include $(OBJECTS:.o=.d)

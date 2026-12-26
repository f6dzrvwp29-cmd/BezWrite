CXX ?= g++
CPPFLAGS := -Icore -Iui -Ivendor/imgui
CXXFLAGS ?= -std=c++20 -O1 -Wall -Wextra -pthread
SOURCES := core/ReadOnly.cpp core/RecoveredRemaster.cpp core/ObjModel.cpp ui/menu.cpp ui/Overlay.cpp vendor/imgui/imgui.cpp vendor/imgui/imgui_draw.cpp vendor/imgui/imgui_tables.cpp vendor/imgui/imgui_widgets.cpp tests/checks.cpp tests/recovered_checks.cpp
OBJECTS := $(patsubst %.cpp,.build/%.o,$(SOURCES))
MODEL_OBJECTS := .build/tests/model_main.o .build/tests/model_checks.o
.PHONY: verify audit clean
verify: .build/bezwrite_checks .build/bezwrite_models
	./.build/bezwrite_checks
	./.build/bezwrite_models examples/marker.obj examples/mannequin.obj
	python3 tools/audit_sources.py
.build/bezwrite_checks: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@
.build/bezwrite_models: .build/core/ReadOnly.o .build/core/RecoveredRemaster.o .build/core/ObjModel.o $(MODEL_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@
.build/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
audit:
	python3 tools/audit_sources.py
clean:
	rm -rf .build
-include $(OBJECTS:.o=.d) $(MODEL_OBJECTS:.o=.d)

# PulsePath Makefile
# Run from the PulsePath folder.
#   mingw32-make console   builds pulsepath.exe        (any MinGW g++)
#   mingw32-make gui       builds pulsepath_gui.exe    (needs MinGW 7.3.0 and SFML 2.5.1)
#   mingw32-make test      builds and runs all tests   (any MinGW g++)
#   mingw32-make clean     removes built files

SHELL = cmd.exe

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

# Folders where SFML is installed. Change these if yours is elsewhere.
SFML_DIR  = C:/SFML-2.5.1
GUI_FLAGS = -I$(SFML_DIR)/include
GUI_LIBS  = -L$(SFML_DIR)/lib -lsfml-graphics -lsfml-window -lsfml-system

# The engine: everything except main and the tests
ENGINE = src/FileHandler.cpp src/System.cpp src/Graph.cpp
GRAPH  = src/Graph.cpp
SYSTEM = src/System.cpp src/Graph.cpp

TESTS = test_stage2a test_stage2b test_stage3a test_stage3b test_stage4 \
        test_stage5a test_stage5b test_stage5c test_stage6a test_stage6b test_main

.PHONY: all console gui test clean

all: console

console: pulsepath.exe

pulsepath.exe: src/main.cpp $(ENGINE) include/System.h include/FileHandler.h
	$(CXX) $(CXXFLAGS) src/main.cpp $(ENGINE) -o pulsepath.exe

gui: pulsepath_gui.exe

pulsepath_gui.exe: src/gui_main.cpp $(ENGINE) include/Widgets.h include/System.h
	$(CXX) $(CXXFLAGS) $(GUI_FLAGS) src/gui_main.cpp $(ENGINE) -o pulsepath_gui.exe $(GUI_LIBS)

# ----- Tests: each one is built from its file in tests/ and then run -----

test: $(addsuffix .run,$(TESTS))

test_stage2a.exe: tests/test_stage2a.cpp
	$(CXX) $(CXXFLAGS) tests/test_stage2a.cpp -o test_stage2a.exe

test_stage2b.exe: tests/test_stage2b.cpp
	$(CXX) $(CXXFLAGS) tests/test_stage2b.cpp -o test_stage2b.exe

test_stage3a.exe: tests/test_stage3a.cpp $(GRAPH)
	$(CXX) $(CXXFLAGS) tests/test_stage3a.cpp $(GRAPH) -o test_stage3a.exe

test_stage3b.exe: tests/test_stage3b.cpp $(GRAPH)
	$(CXX) $(CXXFLAGS) tests/test_stage3b.cpp $(GRAPH) -o test_stage3b.exe

test_stage4.exe: tests/test_stage4.cpp
	$(CXX) $(CXXFLAGS) tests/test_stage4.cpp -o test_stage4.exe

test_stage5a.exe: tests/test_stage5a.cpp $(SYSTEM)
	$(CXX) $(CXXFLAGS) tests/test_stage5a.cpp $(SYSTEM) -o test_stage5a.exe

test_stage5b.exe: tests/test_stage5b.cpp $(SYSTEM)
	$(CXX) $(CXXFLAGS) tests/test_stage5b.cpp $(SYSTEM) -o test_stage5b.exe

test_stage5c.exe: tests/test_stage5c.cpp $(SYSTEM)
	$(CXX) $(CXXFLAGS) tests/test_stage5c.cpp $(SYSTEM) -o test_stage5c.exe

test_stage6a.exe: tests/test_stage6a.cpp $(ENGINE)
	$(CXX) $(CXXFLAGS) tests/test_stage6a.cpp $(ENGINE) -o test_stage6a.exe

test_stage6b.exe: tests/test_stage6b.cpp $(ENGINE)
	$(CXX) $(CXXFLAGS) tests/test_stage6b.cpp $(ENGINE) -o test_stage6b.exe

test_main.exe: tests/test_main.cpp $(ENGINE)
	$(CXX) $(CXXFLAGS) tests/test_main.cpp $(ENGINE) -o test_main.exe

%.run: %.exe
	.\$<

clean:
	-del /Q pulsepath.exe pulsepath_gui.exe check_data.exe test_stage2a.exe test_stage2b.exe test_stage3a.exe test_stage3b.exe test_stage4.exe test_stage5a.exe test_stage5b.exe test_stage5c.exe test_stage6a.exe test_stage6b.exe test_main.exe sfml_hello.exe tmp_*.txt 2> nul
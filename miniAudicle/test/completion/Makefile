# Run from src after make linux, optionally setting CHUGIN_DIR to test AudioIO.
include makefile.qt-linux

.PHONY: check-completion
check-completion: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCPATH) ../test/completion/editor.cpp $(filter-out qt-build/main.o,$(OBJECTS)) $(LIBS) -lQt6Test -o qt-build/check-completion
	QT_QPA_PLATFORM=offscreen qt-build/check-completion "$(CHUGIN_DIR)"

.PHONY: check-runtime
check-runtime: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCPATH) ../test/completion/runtime.cpp $(filter-out qt-build/main.o,$(OBJECTS)) $(LIBS) -lQt6Test -o qt-build/check-runtime
	QT_QPA_PLATFORM=offscreen qt-build/check-runtime

.PHONY: check-realtime
check-realtime: qt-build/check-realtime
	bash ../test/completion/virtual-audio.sh qt-build/check-realtime

qt-build/check-realtime: ../test/completion/realtime.cpp $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCPATH) $< $(filter-out qt-build/main.o,$(OBJECTS)) $(LIBS) -lQt6Test -o $@

# Use a private emitter for the debugger. Never patch the submodule in place.
qt-build/debug-emitter.cpp: chuck/src/core/chuck_emit.cpp debug/emitter.patch
	patch --batch --fuzz=0 -o $@.tmp $< < debug/emitter.patch && mv $@.tmp $@

qt-build/debug-emitter.o: qt-build/debug-emitter.cpp qt-build/chuck_emit.o
	$(CXX) $(CXXFLAGS) $(INCPATH) -c $< -o $@

qt-build/debug-vm.cpp: chuck/src/core/chuck_vm.cpp debug/vm.patch
	patch --batch --fuzz=0 -o $@.tmp $< < debug/vm.patch && mv $@.tmp $@

qt-build/debug-vm.o: qt-build/debug-vm.cpp qt-build/chuck_vm.o
	$(CXX) $(CXXFLAGS) $(INCPATH) -c $< -o $@

qt-build/debug-calls.cpp: chuck/src/core/chuck_instr.cpp debug/calls.patch
	patch --batch --fuzz=0 -o $@.tmp $< < debug/calls.patch && mv $@.tmp $@

qt-build/debug-calls.o: qt-build/debug-calls.cpp qt-build/chuck_instr.o
	$(CXX) $(CXXFLAGS) $(INCPATH) -c $< -o $@

DEBUG_OBJECTS = qt-build/debug-emitter.o qt-build/debug-vm.o qt-build/debug-calls.o
qt-build/ma-debug: debug/worker.cpp debug/variables.h $(DEBUG_OBJECTS) $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCPATH) $< $(DEBUG_OBJECTS) $(filter-out qt-build/main.o qt-build/chuck_emit.o qt-build/chuck_vm.o qt-build/chuck_instr.o,$(OBJECTS)) $(LIBS) -o $@

.PHONY: check-debugger
check-debugger: qt-build/ma-debug
	python3 ../test/completion/debugger.py $<

.PHONY: check-debug-editor
check-debug-editor: qt-build/ma-debug
	$(CXX) $(CXXFLAGS) $(INCPATH) ../test/completion/editor.cpp $(filter-out qt-build/main.o,$(OBJECTS)) $(LIBS) -lQt6Test -o qt-build/check-completion
	QT_QPA_PLATFORM=offscreen qt-build/check-completion --debug-test

.PHONY: check-workspace
check-workspace: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCPATH) ../test/completion/workspace.cpp $(filter-out qt-build/main.o,$(OBJECTS)) $(LIBS) -lQt6Test -o qt-build/check-workspace
	QT_QPA_PLATFORM=offscreen qt-build/check-workspace

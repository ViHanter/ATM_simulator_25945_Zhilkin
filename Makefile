CXX      := g++
CXXFLAGS := -std=c++20 -Isrc
LDLIBS   := $(shell pkg-config --libs ftxui) $(shell pkg-config --libs libpq)
PQ_LIBS  := $(shell pkg-config --libs libpq)

OBJS := src/window/main_screen.o src/window/screens.o src/atm.o src/account.o src/card.o src/cash_storage.o src/db.o
TEST_OBJS := tests/atm_tests.o src/atm.o src/account.o src/card.o src/cash_storage.o src/db.o

atm.out: $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDLIBS)

atm_tests: $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $(TEST_OBJS) -o $@ $(PQ_LIBS)

test: atm_tests
	./atm_tests

tests/%.o: tests/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f atm.out atm_tests $(OBJS) $(TEST_OBJS)

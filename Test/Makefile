
include ../CONFIG.mine

CC = g++

SRCDIR = source
SOURCES  := $(wildcard $(SRCDIR)/*.cpp)
# Default CPU flags; set ARCH in CONFIG.mine to change them for every build (an ARCH from the environment is ignored).
ifneq ($(origin ARCH),file)
ARCH = -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -march=core2
endif
CFLAGS = -Wall -std=c++14 -pedantic -Wextra  -pthread -I$(ROOT)/src $(ARCH) $(FLAGS) $(OPT)
CPPFLAGS = $(CFLAGS)
LDLIBS = -L/$(OSSL)/lib -lm -lssl -lcrypto -lmpirxx -lmpir -lcryptopp -lmysqlcppconn $(LDFLAGS)

# every .cpp file here is a test program
all: $(patsubst %.cpp,%.x,$(wildcard *.cpp))

LIB = ../src/libMPC.a

.PRECIOUS: %.o
%.o: %.cpp
	$(CC) $(CFLAGS) $(SOURCES) -o $@ -c $<

%.x: %.o
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(LDLIBS)

.PHONY: all test clean

clean:
	- rm *.o *.x

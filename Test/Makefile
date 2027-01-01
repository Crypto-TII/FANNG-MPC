
include ../CONFIG.mine

CC = g++

SRCDIR = source
SOURCES  := $(wildcard $(SRCDIR)/*.cpp)
# Default CPU flags; set ARCH in CONFIG.mine to change them for every build (an ARCH from the environment is ignored).
ifneq ($(origin ARCH),file)
ARCH = -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -march=core2
endif
CFLAGS = -Wall -std=c++14 -pedantic -Wextra  -pthread -I$(ROOT)/src $(ARCH) $(FLAGS) $(OPT) -I$(OSSL)/include -I$(MYSQL_CONNECTOR_PATH)/include/jdbc/ $(EXTRA_FLAGS)
CPPFLAGS = $(CFLAGS)
LDLIBS = -L/$(OSSL)/lib -lm -lssl -lcrypto -lmpirxx -lmpir -lcryptopp -lmysqlcppconn $(LDFLAGS)

# every .cpp file here is a test program
all: $(patsubst %.cpp,%.x,$(wildcard *.cpp))

LIB = ../src/libMPC.a

# The makefile of src/ knows what the library is made of: it does nothing when the library is current.
$(LIB): FORCE
	+@$(MAKE) --no-print-directory -C ../src libMPC.a

# Objects follow their headers and the compiler flags as in src/Makefile.
.PRECIOUS: %.o
%.o: %.cpp .build-flags
	$(CC) $(CFLAGS) $(SOURCES) -MMD -MP -o $@ -c $<

.build-flags: FORCE
	@echo '$(CC) $(CFLAGS) $(LDLIBS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS) $(LDLIBS)' > $@

-include $(wildcard *.d)

%.x: %.o $(LIB)
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(LDLIBS)

.PHONY: all test clean FORCE
FORCE:

clean:
	- rm *.o *.x *.d .build-flags

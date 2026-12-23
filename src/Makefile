include ../CONFIG.mine

CC = g++

# Default CPU flags; set ARCH in CONFIG.mine to change them for every build (an ARCH from the environment is ignored).
ifneq ($(origin ARCH),file)
ARCH = -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
endif
CFLAGS = -Wall -std=c++14 -pedantic -Wextra -pthread -I$(ROOT)/src $(ARCH) $(FLAGS) $(OPT) -I$(OSSL)/include -I$(MYSQL_CONNECTOR_PATH)/include/jdbc/ $(EXTRA_FLAGS)
CPPFLAGS = $(CFLAGS)
LDLIBS = -L/$(OSSL)/lib -lm -lssl -lcrypto -lmpirxx -lmpir -lcryptopp -lmysqlcppconn $(LDFLAGS)

all: $(LIB) ../SetupBinary.x ../PlayerBinary.x

OFFLINE = $(patsubst %.cpp,%.o,$(wildcard Offline/*.cpp))
ONLINE = $(patsubst %.cpp,%.o,$(wildcard Online/*.cpp))
SYSTEM = $(patsubst %.cpp,%.o,$(wildcard System/*.cpp))
TOOLS = $(patsubst %.cpp,%.o,$(wildcard Tools/*.cpp))
MATH = $(patsubst %.cpp,%.o,$(wildcard Math/*.cpp))
LSSS = $(patsubst %.cpp,%.o,$(wildcard LSSS/*.cpp))
OT = $(patsubst %.cpp,%.o,$(wildcard OT/*.cpp))
MOD2ENGINE = $(patsubst %.cpp,%.o,$(wildcard Mod2Engine/*.cpp))
PROCESSOR = $(patsubst %.cpp,%.o,$(wildcard Processor/*.cpp))
IO = $(patsubst %.cpp,%.o,$(wildcard Input_Output/*.cpp))
STRING_UTILS = $(patsubst %.cpp,%.o,$(wildcard Input_Output/utils/*.cpp))
FHE = $(patsubst %.cpp,%.o,$(wildcard FHE/*.cpp))
DATABASE_CONTROLLERS = $(patsubst %.cpp,%.o,$(wildcard DatabaseControllers/*.cpp))
GC = $(patsubst %.cpp,%.o,$(wildcard GC/*.cpp))
LOCAL_FUNC = $(patsubst %.cpp,%.o,$(wildcard Local/*.cpp))
EXCEPTIONS = $(patsubst %.cpp,%.o,$(wildcard Exceptions/*.cpp))
CONVERTER = $(patsubst %.cpp,%.o,$(wildcard Converter/*.cpp))
UTILS = $(patsubst %.cpp,%.o,$(wildcard Utils/*.cpp))
LIB = libMPC.a

# An object is rebuilt when its source, a header it includes (listed in the .d
# file that -MMD writes) or the compiler flags (kept in .build-flags) change.
%.o: %.cpp .build-flags
	$(CC) $(CFLAGS) -MMD -MP -o $@ -c $<

.build-flags: FORCE
	@echo '$(CC) $(CFLAGS) $(LDLIBS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS) $(LDLIBS)' > $@

FORCE:
.PHONY: all clean FORCE

-include $(wildcard *.d */*.d Input_Output/utils/*.d)

$(LIB): $(SYSTEM) $(MATH) $(TOOLS) $(LSSS) $(ONLINE) $(OT) $(MOD2ENGINE) $(PROCESSOR) $(STRING_UTILS) $(IO) $(FHE) $(DATABASE_CONTROLLERS) $(GC) $(LOCAL_FUNC) $(EXCEPTIONS) $(OFFLINE) $(CONVERTER) $(UTILS)
	rm -f $@
	$(AR) -crs $@ $^

../SetupBinary.x: Setup.o $(LIB)
	$(CC) $(CFLAGS) -o $@ Setup.o $(LIB) $(LDLIBS)

../PlayerBinary.x: Player.o $(LIB)
	$(CC) $(CFLAGS) -o $@ Player.o $(LIB) $(LDLIBS)

clean:
	- rm *.x *.o libMPC.a .build-flags
	- find . -name '*.d' -delete
	- cd System ; rm *.o
	- cd Tools ; rm *.o
	- cd Math ; rm *.o
	- cd LSSS ; rm *.o
	- cd Processor ; rm *.o
	- cd Offline ; rm *.o
	- cd Online ; rm *.o
	- cd Input_Output ; rm *.o
	- cd Input_Output/utils ; rm *.o
	- cd FHE ; rm *.o
	- cd OT ; rm *.o
	- cd Mod2Engine ; rm *.o
	- cd GC ; rm *.o
	- cd Local ; rm *.o
	- cd Exceptions ; rm *.o
	- cd Converter ; rm *.o
	- cd Utils ; rm *.o

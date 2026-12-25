include ../CONFIG.mine

CC = g++

ARCH = -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx -march=core2
CFLAGS = -Wall -std=c++14 -pedantic -Wextra -pthread -I$(ROOT)/src $(ARCH) $(FLAGS) $(OPT) -I$(OSSL)/include -I$(MYSQL_CONNECTOR_PATH)/include/jdbc/
CPPFLAGS = $(CFLAGS)
LDLIBS = -L/$(OSSL)/lib -lm -lssl -lcrypto -lmpirxx -lmpir -lcryptopp -lmysqlcppconn $(LDFLAGS)

all: $(LIB) Setup.x Player.x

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

# config.h holds the build-wide switches (open_check_gap, the test-mode zeros, sizes).
# It has no .cpp of its own, so list it here: a change to it rebuilds every object,
# even without `make clean`. Otherwise an upgrade that only edits config.h could keep
# stale objects, for example with the old open_check_gap.
%.o: %.cpp config.h
	$(CC) $(CFLAGS) -o $@ -c $<

$(OBJ): $(SRC)
	$(CC) $(CFLAGS) -c $*.cpp

$(LIB): $(SYSTEM) $(MATH) $(TOOLS) $(LSSS) $(ONLINE) $(OT) $(MOD2ENGINE) $(PROCESSOR) $(STRING_UTILS) $(IO) $(FHE) $(DATABASE_CONTROLLERS) $(GC) $(LOCAL_FUNC) $(EXCEPTIONS) $(OFFLINE) $(CONVERTER) $(UTILS)
	$(AR) -crs libMPC.a $^

Setup.x: Setup.o $(LIB)
	$(CC) $(CFLAGS) -o Setup.x Setup.o $(LIB) $(LDLIBS)
	- mv Setup.x ../SetupBinary.x

Player.x: Player.o $(LIB)
	$(CC) $(CFLAGS) -o Player.x Player.o $(LIB) $(LDLIBS)
	- mv Player.x ../PlayerBinary.x

clean:
	- rm *.x *.o libMPC.a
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

include ../CONFIG.mine

# PlayerKeyGen.x computes in the fields of the FHE moduli p0 and p1, which are about three times
# longer than the prime p of the runtime (343 bits for a 128-bit p). Its gfp needs more 64-bit words
# than the runtime's MAX_GFP, so it builds its own copy of the library in lib/.
# 6 words is enough for a prime p of up to 128 bits; MAX_MOD in CONFIG.mine must stay larger.
KEYGEN_GFP = 6

CC = g++

# Same flags as src/Makefile, except the size of gfp
ifneq ($(origin ARCH),file)
ARCH = -mtune=native -maes -mpclmul -msse4.1 -mavx -mbmi2 -march=core2
endif
KEYGEN_FLAGS = $(filter-out -DMAX_GFP_SZ=%,$(FLAGS)) -DMAX_GFP_SZ=$(KEYGEN_GFP)
CFLAGS = -Wall -std=c++14 -pedantic -Wextra -pthread -I$(ROOT)/src $(ARCH) $(KEYGEN_FLAGS) $(OPT) -I$(OSSL)/include -I$(MYSQL_CONNECTOR_PATH)/include/jdbc/ $(EXTRA_FLAGS)
LDLIBS = -L/$(OSSL)/lib -lm -lssl -lcrypto -lmpirxx -lmpir -lcryptopp -lmysqlcppconn $(LDFLAGS)

OBJ = PlayerKeyGen.o KeyGenM.o MASCOTTriples.o
LIBOBJ = $(patsubst ../src/%.cpp,lib/%.o,$(wildcard ../src/*/*.cpp))

all: ../PlayerKeyGen.x

lib/%.o: ../src/%.cpp .build-flags
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -o $@ -c $<

%.o: %.cpp .build-flags
	$(CC) $(CFLAGS) -MMD -MP -o $@ -c $<

lib/libMPC.a: $(LIBOBJ)
	rm -f $@
	$(AR) -crs $@ $^

../PlayerKeyGen.x: $(OBJ) lib/libMPC.a
	$(CC) $(CFLAGS) -o $@ $(OBJ) lib/libMPC.a $(LDLIBS)

.build-flags: FORCE
	@echo '$(CC) $(CFLAGS) $(LDLIBS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS) $(LDLIBS)' > $@

FORCE:
.PHONY: all clean FORCE

-include $(wildcard *.d lib/*/*.d)

clean:
	- rm -rf lib *.o *.d .build-flags ../PlayerKeyGen.x

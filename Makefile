all:
	$(MAKE) progs
	$(MAKE) test
	$(MAKE) doc

progs:
	cd src && $(MAKE)

test:
	cd Test && $(MAKE)

# Distributed key generation (PlayerKeyGen.x, see MD-Files/keygen.md); not in the default build,
# as it compiles its own copy of the library with a larger gfp
keygen:
	cd KeyGen && $(MAKE)

doc:
	-cd documentation_legacy && $(MAKE)
	-cd RustDocumentation && $(MAKE)
	-cd Compiler && doxygen doxy.config

circuits:
	-cd Circuits && $(MAKE) ; ./convert.sh

clean:
	-rm SetupBinary.x PlayerBinary.x
	-cd src && $(MAKE) clean
	-cd Test && $(MAKE) clean
	-cd Circuits && $(MAKE) clean
	-cd KeyGen && $(MAKE) clean

pclean:
	-cd Programs ; rm */*.bc ; rm */*.sch ; rm */*.asm
	-cd Scripts ; rm -r logs

vclean:
	- $(MAKE) clean
	- $(MAKE) pclean
	- cd documentation_legacy && $(MAKE) clean

format:
	- clang-format -i */*.cpp
	- clang-format -i */*/*.h
	- clang-format -i */*/*.cpp

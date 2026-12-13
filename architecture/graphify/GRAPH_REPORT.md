# Graph Report - fanng-code  (2026-12-11)

## Corpus Check
- Large corpus: 515 files · ~376,273 words. Semantic extraction will be expensive (many Claude tokens). Consider running on a subfolder.

## Summary
- 9498 nodes · 22353 edges · 327 communities (233 shown, 94 thin omitted)
- Extraction: 85% EXTRACTED · 15% INFERRED · 0% AMBIGUOUS · INFERRED: 3274 edges (avg confidence: 0.82)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- compiler:instructions.py + compiler:types.py
- compiler:AdvInteger.py + compiler:instructions.py
- compiler:types.py + compiler:matrix_lib.py
- WebAssembly/scale_std/scale:floating_point.rs + WebAssembly/scale/scale:lib.rs
- compiler:library.py + compiler:instructions.py
- scale:Exceptions/Exceptions.h + scale:Processor/Memory.h
- compiler:types.py + compiler:instructions.py
- KeyGen/KeyGenM.h + scale:Math/bigint.h
- scale:Math/gf2n.h + scale:OT/aBit.h
- Assembler/scale:asm/statement.rs + Assembler/scale:transforms.rs
- scale:Processor/Processor.h + scale:Exceptions/Exceptions.h
- compiler:types.py + compiler:af_lib.py
- scale:LSSS/Open_Protocol2.h + KeyGen/MASCOTTriples.h
- compiler:dijkstra.py + compiler:oram.py
- compiler:rabbit_lib.py + compiler:relu_lib.py
- Assembler/scale:errors.rs + Assembler/scale:span.rs
- compiler:GC/types.py + compiler:GC/instructions.py
- scale:FHE/FHE_Keys.h + scale:FHE/FHE_Params.h
- WebAssembly/scale/scale:testing_emulated.rs + WebAssembly/scale/scale:testing.rs
- scale:scale:scale_mamba_handler.rs + scale:scale:bin/player.rs
- compiler:types.py
- WebAssembly/scale/scale:lib.rs + WebAssembly/scale/scale:print.rs
- compiler:types.py + compiler:instructions.py
- WebAssembly/scale_std/scale:local_functions.rs + WebAssembly/scale_std/scale:math.rs
- Assembler/scale:asm.rs + Assembler/scale:visitor.rs
- scale:Converter/Converter_Exceptions.h + Test/Test-Serialization.cpp
- compiler:oram.py + compiler:path_oram.py
- Assembler/scale:lexer.rs + Assembler/scale:asm/instructions.rs
- scale:LSSS/Share.h + scale:Processor/Processor.h
- scale:GC/Garbled_Circuit_Storage.h + scale:OT/Choicebits.h
- scale:Offline/FHE_Factory.h + scale:FHE/ZKPoK.h
- scale:GC/Garbled_Circuit_Serializer.h + scale:GC/Garbled_Circuit_Serializer.cpp
- compiler:instructions_base.py + compiler:exceptions.py
- scale:Offline/DABitMachine.cpp + scale:LSSS/Open_Protocol.h
- scale:FHE/Ring_Element.h + scale:FHE/Ring_Element.cpp
- WebAssembly/scale:lib.rs
- scale:OT/exROT.h + scale:OT/COT.h
- Assembler/scale:cranelift.rs
- WebAssembly/scale/scale:emulated_impls/int.rs + WebAssembly/scale/scale:clear_modp.rs
- WebAssembly/scale/scale:lib.rs + WebAssembly/scale/scale:system.rs
- compiler:oram.py + compiler:dijkstra.py
- WebAssembly/scale_std/scale:ieee.rs + WebAssembly/scale_std/scale:local_functions.rs
- WebAssembly/scale_std/scale:secret_ieee.rs + WebAssembly/scale_std/scale:ieee.rs
- scale:Processor/Processor.cpp + scale:Processor/Processor.h
- WebAssembly/scale_std/scale:slice.rs + WebAssembly/scale/scale:emulated_impls/array_arith.rs
- compiler:types.py + compiler:instructions.py
- WebAssembly/scale_std/scale:fixed_point.rs + WebAssembly/scale/scale:lib.rs
- scale:GC/Garbled.h + scale:Tools/MMO.h
- compiler:oram.py + compiler:GC/types.py
- scale:OT/HaAND.h + scale:OT/LaAND.h
- compiler:types.py + compiler:instructions.py
- scale:Tools/CBC-MAC.h + scale:Tools/aes-ni.cpp
- scale:Local/Float.cpp + scale:LSSS/PRSS.h
- WebAssembly/scale_std/scale:array.rs + WebAssembly/scale/scale:emulated_impls/array_arith.rs
- compiler:path_oram.py
- scale:Math/mpn_routines.h + scale:Math/Zp_Data.h
- scale:Math/bigint.h + scale:Tools/int.h
- scale:OT/BitMatrix.h + scale:OT/BitMatrix.cpp
- WebAssembly/scale_std/scale:bit_protocols.rs + RustPrograms/examples/test_bitdecfull/main.rs
- WebAssembly/scale/scale:secret_i64.rs + WebAssembly/scale/scale:emulated_impls/bitwise.rs
- WebAssembly/scale_std/scale:integer.rs + WebAssembly/scale_std/scale:fixed_point.rs
- scale:GC/Circuit.h + scale:GC/SimplifyCircuit.h
- scale:FHE/Rq_Element.h + scale:FHE/Rq_Element.cpp
- scale:OT/CRS.h + scale:OT/DMC.h
- scale:OT/BitMatrix.cpp + scale:OT/BitMatrix.h
- WebAssembly/scale_std/scale:slice.rs + WebAssembly/scale_std/scale:guard.rs
- compiler:core.py
- compiler:types.py + compiler:instructions.py
- scale:Offline/offline_Maurer.cpp + scale:Offline/offline_Reduced.cpp
- scale:Online/Machine.h + scale:Online/Machine.cpp
- compiler:circuit_oram.py + compiler:oram.py
- scale:Converter/Base_Triple.h + scale:Processor/Processor.h
- scale:Offline/DABitGenerator.h + scale:Offline/DABitGenerator.cpp
- scale:OT/aBitVector.h + scale:OT/aBitVector.cpp
- compiler:instructions_base.py
- scale:LSSS/ShareData.h + scale:System/Init.h
- scale:Math/gfp.h + scale:Math/Zp_Data.h
- scale:Math/modp.hpp + scale:Math/Zp_Data.h
- scale:Processor/Instruction.h + scale:Processor/Instruction.cpp
- Assembler/scale:compiler.rs + Assembler/scale:bin/cranelift-ir.rs
- scale:FHE/Random_Coins.h + scale:FHE/Rq_Element.h
- scale:FHE/Plaintext.h + scale:FHE/Plaintext.cpp
- scale:Setup.cpp + scale:System/Init.cpp
- WebAssembly/scale/scale:alloc.rs + WebAssembly/scale/scale:emulated_impls/memory.rs
- WebAssembly/scale/scale:emulated_impls/stacks.rs
- scale:Input_Output/Input_Output_FS.h + scale:Exceptions/Exceptions.h
- WebAssembly/scale:error.rs + WebAssembly/scale:instruction.rs
- compiler:program.py + compiler:compilerLib.py
- compiler:types.py + compiler:GC/types.py
- scale:GC/Garbled_Circuit_Serializer.h + scale:GC/Garbled_Circuit_Serializer.cpp
- scale:Offline/offline_phases.cpp + scale:OT/aBit_Thread.cpp
- compiler:gs.py
- compiler:permutation.py
- WebAssembly/scale_std/scale:circuits.rs + WebAssembly/scale_std/scale:math.rs
- WebAssembly/scale_std/scale:math.rs
- WebAssembly/scale_std/scale:math_generic.rs + WebAssembly/scale_std/scale:math.rs
- compiler:dijkstra.py
- compiler:FixedPt.py + compiler:util.py
- scale:LSSS/ShareData2.h + scale:LSSS/ShareData.h
- scale:OT/BitVector.h + scale:OT/BitMatrix.h
- WebAssembly/scale_std/scale:integer.rs + WebAssembly/scale_std/scale:bit_protocols.rs
- WebAssembly/scale/scale:secret_bit.rs + WebAssembly/scale/scale:emulated_impls/conversion.rs
- compiler:machine.py + compiler:library.py
- compiler:core.py
- WebAssembly/scale:stack.rs + WebAssembly/scale:function_call.rs
- scale:LSSS/CAS.h + scale:LSSS/CAS.cpp
- scale:Mod2Engine/aBitVector2.h + scale:Mod2Engine/aBitVector2.cpp
- scale:OT/ROT.h + scale:OT/BitMatrix.h
- scale:Processor/Program.h + scale:Processor/Instruction.h
- compiler:oram.py + compiler:path_oram.py
- KeyGen/MASCOTTriples.h
- scale:FHE/ZKPoK.h + scale:FHE/Plaintext.h
- scale:Math/gf2.h
- scale:Tools/random.h + scale:Tools/random.cpp
- scale:Converter/Triple_Type_DTO.h + scale:Converter/Triple_Type_DTO.cpp
- scale:GC/Garbled_Circuit_Exceptions.h
- scale:Tools/ezOptionParser.h + scale:Player.cpp
- Assembler/scale:lexer.rs + Assembler/scale:span.rs
- compiler:mpc_math.py
- scale:Converter/Converter_Storage.h + scale:DatabaseControllers/MySQL_Controller.h
- scale:GC/Circuit.h + Test/Test-Merge.cpp
- scale:LSSS/Share2.h + scale:Mod2Engine/aBitVector2.h
- scale:System/Networking.cpp + scale:System/Player.cpp
- WebAssembly/scale_std/scale:math.rs
- Assembler/scale:main.rs + Assembler/scale:asm/statement.rs
- scale:Tools/ezOptionParser.h
- scale:Input_Output/Input_Output_DB.h + scale:Input_Output/Input_Output_DB.cpp
- scale:LSSS/MSP.h + scale:LSSS/MSP.cpp
- scale:Offline/offline_data.h
- scale:OT/COPE.h + scale:OT/COPE.cpp
- WebAssembly/scale/scale:emulated_impls/load_store.rs + WebAssembly/scale/examples/clear_text_math.rs
- WebAssembly/scale/scale:alloc.rs + WebAssembly/scale_std/scale:heap.rs
- Assembler/scale:transforms/validate.rs + WebAssembly/scale:extern_call.rs
- Assembler/scale:asm/graphviz.rs + Assembler/scale:bin/scale_repo_helper.rs
- compiler:allocator.py
- compiler:oram.py
- WebAssembly/scale_std/scale:sqrt.rs + WebAssembly/scale_std/scale:float_subroutines.rs
- scale:LSSS/MSP.cpp + scale:LSSS/MSP.h
- scale:LSSS/Open_Protocol.h + scale:LSSS/Open_Protocol.cpp
- scale:Math/Matrix.cpp + scale:LSSS/Schur_Matrices.cpp
- scale:Offline/FakePrep.h + scale:Offline/FakePrep.cpp
- scale:Offline/XOR_Machine.h + scale:Offline/XOR_Machine.cpp
- compiler:matrix_triple_lib.py + compiler:offline_triple_lib.py
- scale:Input_Output/Input_Output_Base.h + scale:Input_Output/Input_Output_Base.cpp
- scale:Tools/Storage_Config.h + scale:Tools/Storage_Config.cpp
- WebAssembly/scale_std/scale:matrix.rs
- scale:Math/gf2n.cpp + scale:Math/gf2n.h
- scale:Input_Output/Database.h + scale:Input_Output/IO_exceptions.h
- scale:FHE/FHE_Keys.h + scale:FHE/Ciphertext.h
- scale:FHE/Generator.h + scale:FHE/Plaintext.h
- scale:Processor/Processor_IO.h + scale:Processor/Processor_IO.cpp
- scale:System/Player.h + scale:Tools/buffer.h
- WebAssembly/scale/scale:emulated_impls/logical_instructions.rs
- compiler:library.py + compiler:oram.py
- scale:FHE/Ciphertext.h + scale:FHE/Ciphertext.cpp
- scale:Utils/DTO_Format_Utils.h + scale:Input_Output/GFP_DTO.h
- scale:Input_Output/Input_Output_Simple.h + scale:Input_Output/Input_Output_Simple.cpp
- scale:Tools/Timer.h + scale:Tools/Timer.cpp
- Test/Test-FP.cpp
- scale:Online/Schedule.h + scale:Online/Schedule.cpp
- scale:Input_Output/Input_Output_Test.h + scale:Input_Output/Input_Output_Test.cpp
- scale:Mod2Engine/Mod2Maurer.cpp + scale:LSSS/PRSS.h
- scale:System/RunTime.cpp
- WebAssembly/scale_std/scale:array.rs
- scale:Offline/DABitGenerator.cpp + scale:Offline/XOR_Machine.cpp
- scale:FHE/Distributions.h + scale:FHE/Distributions.cpp
- Test/Test-Convert.cpp + Test/Test-Circuit.cpp
- scale:Input_Output/Input_Output_C.h + scale:Input_Output/Input_Output_C.cpp
- scale:Tools/ezOptionParser.h
- WebAssembly/scale/impl_generator/scale:lib.rs
- compiler:graph.py
- compiler:program.py + compiler:instructions_base.py
- scale:Mod2Engine/Mod2_Thread.h
- scale:Offline/DABitMachine.h + scale:Offline/DABitMachine.cpp
- scale:OT/SimpleROT.h
- scale:Tools/ezOptionParser.h
- WebAssembly/scale_std/scale:BitProtocols.rs
- WebAssembly/scale/scale:emulated_impls/multiplication_division.rs + RustPrograms/examples/p_test/main.rs
- Test/Test-Simplify.cpp + scale:GC/SimplifyCircuit.h
- scale:System/SystemData.h + scale:System/RunTime.h
- WebAssembly/scale/scale:emulated_impls.rs + WebAssembly/scale/scale:emulated_impls/numb_th.rs
- Assembler/documentation_parser/scale:lib.rs
- scale:LSSS/Share2.cpp + scale:LSSS/Share2.h
- WebAssembly/scale/scale:secret_modp.rs + WebAssembly/scale/scale:lib.rs
- scale:Online/Machine.cpp
- scale:Processor/Memory.h
- WebAssembly/scale_std/scale:math.rs
- Assembler/scale:binary/instructions.rs + Assembler/documentation_parser/scale:lib.rs
- compiler:floatingpoint.py
- scale:Math/Integer.h + scale:Math/Integer.cpp
- WebAssembly/scale/scale:emulated_impls/addition.rs
- compiler:oram.py
- compiler:program.py
- WebAssembly/scale_std/scale:local_functions.rs + RustPrograms/examples/test_local_functions/main.rs
- scale:GC/Base_Circuits.h + scale:Exceptions/Exceptions.h
- scale:Processor/Memory.cpp + scale:Exceptions/Exceptions.h
- scale:Offline/offline_data.h
- scale:OT/aBit_Thread.h + scale:OT/OT_Thread_Data.h
- scale:FHE/FFT.cpp + scale:FHE/FFT_Data.h
- scale:Input_Output/Share_DTO.h + scale:Input_Output/Input_Output_DB.h
- scale:Math/modp.h
- compiler:allocator.py + compiler:exceptions.py
- compiler:instructions_base.py
- scale:LSSS/ShareData.h + scale:LSSS/MSP.h
- scale:LSSS/ShareData.cpp + scale:LSSS/ShareData.h
- scale:Tools/ezOptionParser.h
- scale:Tools/ezOptionParser.h
- WebAssembly/scale/scale:emulated_impls/array_arith.rs + WebAssembly/scale_std/scale:array.rs
- WebAssembly/scale/scale:emulated_impls/secret_instructions.rs
- WebAssembly/scale/scale:emulated_impls/debug_printing.rs + WebAssembly/scale/scale:emulated_impls/data_access.rs
- compiler:FixedPt.py
- compiler:program.py
- scale:Player.cpp + KeyGen/PlayerKeyGen.cpp
- scale:Offline/sacrifice.cpp + scale:Tools/util_containers.cpp
- WebAssembly/scale_std/scale:iter.rs
- RustPrograms/examples/test_recursion/main.rs + RustPrograms/examples/test_sregint/main.rs
- compiler:program.py
- scale:Local/BLAS.cpp
- scale:LSSS/Schur_Matrices.h
- scale:Tools/ezOptionParser.h + scale:Processor/Instruction.h
- scale:Tools/ezOptionParser.h
- compiler:NotUsed.py
- scale:GC/Base_Circuits.h
- scale:Input_Output/utils/String_Utils.h + scale:Input_Output/utils/String_Utils.cpp
- scale:Processor/Processor.h
- scale:Utils/String_Utils.h + scale:Utils/String_Utils.cpp
- WebAssembly/scale/scale:clear_modp.rs
- compiler:graph.py
- compiler:program.py
- WebAssembly/scale/impl_generator/scale:attrs.rs
- WebAssembly/scale/scale:lib.rs
- Programs/test_graph/graph_plain.py
- scale:Offline/offline_data.h
- Assembler/documentation_parser/scale:lib.rs
- scale:Input_Output/Reg_int_DTO.h + scale:Input_Output/Input_Output_DB.h
- Assembler/scale:lexer/printer.rs
- RustPrograms/examples/test_sfix_lib/main.rs
- scale:GC/Circuit.h
- scale:Mod2Engine/Dabit.cpp
- scale:OT/aBit.h + scale:OT/aBit.cpp
- WebAssembly/scale_std/scale:math_generic.rs + WebAssembly/scale_std/scale:fixed_point.rs
- installation/install-dependencies.sh + installation/setup-project.sh
- RustPrograms/examples/test_div/main.rs
- RustPrograms/examples/test_sfix/main.rs
- RustPrograms/examples/test_sfloat/main.rs
- Scripts/run-common.sh + Scripts/run-online.sh
- scale:Input_Output/GFP_DTO.h
- scale:Online/Machine.h
- scale:Tools/Tools_Exceptions.h
- WebAssembly/scale/scale:stack_address.rs
- Assembler/scale:asm/augmented_block.rs
- compile-new.sh + compile.sh
- Scripts/run-online-interactive-with-answers.sh
- Assembler/scale:asm/augmented_block.rs
- Assembler/scale:asm.rs
- RustPrograms/examples/test_ieee/main.rs
- Scripts/compile-scasm.sh
- Scripts/test.sh
- Scripts/test_32.sh
- Scripts/test-n-10.sh
- scale:Offline/offline_phases.cpp
- scale:Tools/ezOptionParser.h
- WebAssembly/run_demo.sh + WebAssembly/run_on_all_demos.sh
- Assembler/docker/ubuntu-build/resources/build-scasm-debug.sh
- Assembler/docker/ubuntu-build/resources/build-scasm-release.sh
- WebAssembly/install-wasm-tools.sh
- compile-old.sh
- RustPrograms/examples/test_call/main.rs
- Scripts/test_wasm.sh
- Scripts/test_wasm_32.sh
- Scripts/test_wasm-n-10.sh
- scale:FHE/FFT_Data.cpp
- WebAssembly/scale/scale:alloc.rs
- WebAssembly/scale_std/scale:bit_protocols.rs
- Assembler/docker/ubuntu-build/build.sh
- Assembler/docker/ubuntu-build/compile-scasm.sh
- Assembler/docker/ubuntu-build/run.sh
- Assembler/githooks/install.sh
- Assembler/scale:asm.rs
- compile-rust.sh
- database/setup-mpclib-database.sh
- database/setup-mpclib-tables.sh
- Programs/Scripts/check-no-shares.sh
- Programs/Scripts/clear-shares-table.sh
- Programs/Scripts/generate-lenet-answers-for-io-fs.sh
- Programs/Scripts/generate-pruned-resnet-answers-for-io-fs.sh
- Programs/Scripts/run-lenet.sh
- Programs/Scripts/run-pruned-resnet.sh
- run_tests.sh
- run_unit_tests.sh
- Scripts/beaver-triples-gen.sh
- Scripts/bounded-randomness-gen.sh
- Scripts/check-no-shares.sh
- Scripts/clear-shares-table.sh
- Scripts/dabit-tuples-gen.sh
- Scripts/gc-gen.sh
- Scripts/generate-lenet-answers-for-io-fs.sh
- Scripts/generate-pruned-resnet-answers-for-io-fs.sh
- Scripts/run-lenet.sh
- Scripts/run-pruned-resnet.sh
- Scripts/test_DB.sh
- Scripts/test_FS.sh
- Scripts/test-FullThreshold.sh
- WebAssembly/add_new_author_to_crates_io.sh
- WebAssembly/create_new_test.sh
- WebAssembly/install-wasm-tools-root.sh
- WebAssembly/scale/impl_generator/scale:lib.rs

## God Nodes (most connected - your core abstractions)
1. `Share` - 141 edges
2. `sint` - 135 edges
3. `Compiler` - 132 edges
4. `bigint` - 126 edges
5. `Processor` - 125 edges
6. `gfp` - 118 edges
7. `gf2n` - 108 edges
8. `cint` - 102 edges
9. `regint` - 98 edges
10. `vectorize()` - 96 edges

## Surprising Connections (you probably didn't know these)
- `Context` --references--> `Body`  [INFERRED]
  WebAssembly/src/lib.rs → Assembler/src/asm.rs
- `asm_ty()` --references--> `ArgTy`  [INFERRED]
  WebAssembly/scale/impl_generator/src/lib.rs → Assembler/src/binary/instructions.rs
- `check_ty_for_impl()` --references--> `ArgTy`  [INFERRED]
  WebAssembly/scale/impl_generator/src/lib.rs → Assembler/src/binary/instructions.rs
- `pop_ty_fn_name()` --references--> `ArgTy`  [INFERRED]
  WebAssembly/scale/impl_generator/src/lib.rs → Assembler/src/binary/instructions.rs
- `print_ty()` --references--> `ArgTy`  [INFERRED]
  WebAssembly/scale/impl_generator/src/lib.rs → Assembler/src/binary/instructions.rs

## Import Cycles
- 1-file cycle: `Assembler/src/cranelift.rs -> Assembler/src/cranelift.rs`
- 2-file cycle: `Assembler/src/compiler.rs -> Assembler/src/errors.rs -> Assembler/src/compiler.rs`
- 2-file cycle: `Assembler/src/compiler.rs -> Assembler/src/lexer.rs -> Assembler/src/compiler.rs`
- 2-file cycle: `Assembler/src/compiler.rs -> Assembler/src/span.rs -> Assembler/src/compiler.rs`
- 2-file cycle: `Assembler/src/errors.rs -> Assembler/src/span.rs -> Assembler/src/errors.rs`
- 2-file cycle: `WebAssembly/scale_std/src/fixed_point.rs -> WebAssembly/scale_std/src/ieee.rs -> WebAssembly/scale_std/src/fixed_point.rs`
- 3-file cycle: `Assembler/src/asm.rs -> Assembler/src/span.rs -> Assembler/src/compiler.rs -> Assembler/src/asm.rs`
- 3-file cycle: `Assembler/src/compiler.rs -> Assembler/src/errors.rs -> Assembler/src/span.rs -> Assembler/src/compiler.rs`
- 3-file cycle: `Assembler/src/compiler.rs -> Assembler/src/lexer.rs -> Assembler/src/errors.rs -> Assembler/src/compiler.rs`
- 3-file cycle: `Assembler/src/compiler.rs -> Assembler/src/lexer.rs -> Assembler/src/span.rs -> Assembler/src/compiler.rs`
- 3-file cycle: `Assembler/src/compiler.rs -> Assembler/src/span.rs -> Assembler/src/errors.rs -> Assembler/src/compiler.rs`
- 4-file cycle: `Assembler/src/asm.rs -> Assembler/src/span.rs -> Assembler/src/errors.rs -> Assembler/src/compiler.rs -> Assembler/src/asm.rs`
- 4-file cycle: `Assembler/src/compiler.rs -> Assembler/src/lexer.rs -> Assembler/src/errors.rs -> Assembler/src/span.rs -> Assembler/src/compiler.rs`
- 4-file cycle: `Assembler/src/compiler.rs -> Assembler/src/lexer.rs -> Assembler/src/span.rs -> Assembler/src/errors.rs -> Assembler/src/compiler.rs`

## Communities (327 total, 94 thin omitted)

### Community 0 - "compiler:instructions.py + compiler:types.py"
Cohesion: 0.01
Nodes (143): addc, addci, addsint, addsintc, andc, andci, andint, andsb (+135 more)

### Community 1 - "compiler:AdvInteger.py + compiler:instructions.py"
Cohesion: 0.03
Nodes (87): addition_op(), B2U(), BitAdd(), BitDec(), BitDecFull(), get_bits_loop(), BitDecFullBig(), get_bits_loop() (+79 more)

### Community 2 - "compiler:types.py + compiler:matrix_lib.py"
Cohesion: 0.02
Nodes (74): f(), f(), f(), SDiv(), avg_pool(), batch_normalization(), binary_search_1_round(), folding() (+66 more)

### Community 3 - "WebAssembly/scale_std/scale:floating_point.rs + WebAssembly/scale/scale:lib.rs"
Cohesion: 0.07
Nodes (23): __print_float(), ScaleCmp, ScaleCmpZ, Print, &'static str, &'a ClearFloat<V, P, DETECT_OVERFLOW>, &'a SecretFloat<V, P, KAPPA, DETECT_OVERFLOW>, ccfloatadd() (+15 more)

### Community 4 - "compiler:library.py + compiler:instructions.py"
Cohesion: 0.03
Nodes (102): CALL, jmp, jmpeq, jmpne, ldarg, ldtn, lts, pushint (+94 more)

### Community 5 - "scale:Exceptions/Exceptions.h + scale:Processor/Memory.h"
Cohesion: 0.02
Nodes (59): C_problem, ans, msg, cannot_do_conversion, circuit_eval_error, FHE_params, file_error, ans (+51 more)

### Community 6 - "compiler:types.py + compiler:instructions.py"
Cohesion: 0.03
Nodes (21): reset_global_instruction_type(), set_global_instruction_type(), convint, convregsreg, convsuregsint, ldsint, movc, movsint (+13 more)

### Community 7 - "KeyGen/KeyGenM.h + scale:Math/bigint.h"
Cohesion: 0.04
Nodes (70): KeyGenM, b_w1, b_w2, bit_batch_size, g_w1, g_w2, h_b_w1, h_b_w2 (+62 more)

### Community 8 - "scale:Math/gf2n.h + scale:OT/aBit.h"
Cohesion: 0.03
Nodes (32): DabitDTO<aBitDTO>::to_domain_model(), gf2n, a, l0, l1, l2, l3, lowermask (+24 more)

### Community 9 - "Assembler/scale:asm/statement.rs + Assembler/scale:transforms.rs"
Cohesion: 0.04
Nodes (32): Body, &'a RegisterIterator, IoInstruction, RegisterIterator, Statement<'a>, parse(), Compiler, Lexical<'a> (+24 more)

### Community 10 - "scale:Processor/Processor.h + scale:Exceptions/Exceptions.h"
Cohesion: 0.02
Nodes (40): stack_error, Processor, arg, base_triple_store, beaver_triples, bounded_randomness, circuits, converter_storage (+32 more)

### Community 11 - "compiler:types.py + compiler:af_lib.py"
Cohesion: 0.04
Nodes (21): sigmoid(), sigmoid_2d(), sigmoid_3d(), set_variant(), CompilerError, reset_global_vector_size(), set_global_vector_size(), expand() (+13 more)

### Community 12 - "scale:LSSS/Open_Protocol2.h + KeyGen/MASCOTTriples.h"
Cohesion: 0.06
Nodes (23): check_exit(), invalid_commitment, OT_error, Open_Protocol2, buff, hss, open_cnt, sha256 (+15 more)

### Community 13 - "compiler:dijkstra.py + compiler:oram.py"
Cohesion: 0.04
Nodes (38): binarymin(), convert_graph(), convert_graph_to_matrix(), dijkstra(), ExtInt, IntVectorArray, Matrix, f() (+30 more)

### Community 14 - "compiler:rabbit_lib.py + compiler:relu_lib.py"
Cohesion: 0.05
Nodes (60): get_next_randval(), get_next_randvals(), get_next_randvals_vectorized(), load_randvals_from_db(), store_randvals_to_db(), less_than_eq_gc_sint(), bitsint, EGC (+52 more)

### Community 15 - "Assembler/scale:errors.rs + Assembler/scale:span.rs"
Cohesion: 0.04
Nodes (27): Body<'a>, Statement<'a>, Body<'a>, Statement<'a>, substr_offset(), ArgNotFound, DeadWrite, ExpectedGot<T, E> (+19 more)

### Community 16 - "compiler:GC/types.py + compiler:GC/instructions.py"
Cohesion: 0.04
Nodes (38): andrs, bit, bitcoms, bitdecc, bitdecs, ClearBitsAF, convcint, convsint (+30 more)

### Community 17 - "scale:FHE/FHE_Keys.h + scale:FHE/FHE_Params.h"
Cohesion: 0.04
Nodes (39): FFT_Data, iphi, prData, R, root, FHE_PK, a0, b0 (+31 more)

### Community 18 - "WebAssembly/scale/scale:testing_emulated.rs + WebAssembly/scale/scale:testing.rs"
Cohesion: 0.05
Nodes (21): __opensbit(), __opensint(), ConstU32, Test, TestMem, TestValue, bool, ClearModp (+13 more)

### Community 19 - "scale:scale:scale_mamba_handler.rs + scale:scale:bin/player.rs"
Cohesion: 0.07
Nodes (31): Args, main(), SimpleIo, main(), CIRCUITS, create_input_output_base_rust(), init_certs_cin(), init_certs_rust() (+23 more)

### Community 20 - "compiler:types.py"
Cohesion: 0.04
Nodes (22): cfixArray, cfixMatrix, cintMatrix, convMatrix, _fixArray, _fixMatrix, get_generic_array(), __init__() (+14 more)

### Community 21 - "WebAssembly/scale/scale:lib.rs + WebAssembly/scale/scale:print.rs"
Cohesion: 0.05
Nodes (39): AssemblyType, __bit(), Channel<I>, ClearModp, ConstBool, ConstBool<I>, ConstI32<I>, ConstU32<I> (+31 more)

### Community 22 - "compiler:types.py + compiler:instructions.py"
Cohesion: 0.05
Nodes (35): get_public_bit_expansion_list(), PRandInt_parallel(), TruncPr_exp_parallel(), TruncPr_parallel(), decompose_to_regints(), less_than_eq_gc(), and_op(), less_than_eq_gc_generic() (+27 more)

### Community 23 - "WebAssembly/scale_std/scale:local_functions.rs + WebAssembly/scale_std/scale:math.rs"
Cohesion: 0.04
Nodes (49): C_MULT_C, C_MULT_S, FP_acos(), FP_ACOS, FP_ADD, FP_asin(), FP_ASIN, FP_atan() (+41 more)

### Community 24 - "Assembler/scale:asm.rs + Assembler/scale:visitor.rs"
Cohesion: 0.05
Nodes (24): AugmentedBlock, AugmentedStatement, Block, Jump, JumpCondition, JumpMode, Call, Conditional (+16 more)

### Community 25 - "scale:Converter/Converter_Exceptions.h + Test/Test-Serialization.cpp"
Cohesion: 0.05
Nodes (18): Not_Enough_Matrix_Triple_Elements, message, Not_Enough_Preprocessed_Elements, message, No_reg_int_found_exception, remove_file_content(), "should fail if choicebits file does not exist", "should generate new choicebits if file is empty" (+10 more)

### Community 26 - "compiler:oram.py + compiler:path_oram.py"
Cohesion: 0.05
Nodes (22): for_range_multithread(), make_array(), method_block(), AbstractORAM, BaseORAM, demux_array(), get_n_threads(), get_n_threads_for_tree() (+14 more)

### Community 27 - "Assembler/scale:lexer.rs + Assembler/scale:asm/instructions.rs"
Cohesion: 0.05
Nodes (32): Instruction, Instruction<'a>, Assign, DataInstr, General, Io, Nop, StartOpen (+24 more)

### Community 28 - "scale:LSSS/Share.h + scale:Processor/Processor.h"
Cohesion: 0.06
Nodes (21): triple_not_available, check_macs(), combine(), make_shares(), Share, a, mac, p (+13 more)

### Community 29 - "scale:GC/Garbled_Circuit_Storage.h + scale:OT/Choicebits.h"
Cohesion: 0.07
Nodes (14): File_System_Garbled_Circuit_Storage, directory_name, FILES_BASE_NAME, Garbled_Circuit_Storage, MySQL_Garbled_Circuit_Storage, AUTHENTICATED_MATERIAL_TABLE, controller, GARBLED_CIRCUIT_TABLE (+6 more)

### Community 30 - "scale:Offline/FHE_Factory.h + scale:FHE/ZKPoK.h"
Cohesion: 0.07
Nodes (22): ZKPoK::get_next_unused(), ZKPoK::isempty(), m, Do_Step0_Step(), Do_ZKPoK(), FHE_Industry, batch_number, ctx_macs (+14 more)

### Community 31 - "scale:GC/Garbled_Circuit_Serializer.h + scale:GC/Garbled_Circuit_Serializer.cpp"
Cohesion: 0.05
Nodes (31): Base64_Encoder, DabitDTO<aBitDTO>, DabitDTO<SBitDTO>::to_domain_model(), DabitDTO<Share2DTO>, Garbled_Circuit_Serializer, Garbled_Circuit_Serializer<aBit>, Garbled_Circuit_Serializer<aBit>::deserialize_dabit_from_binary(), Garbled_Circuit_Serializer<aBit>::deserialize_dabit_from_json() (+23 more)

### Community 32 - "compiler:instructions_base.py + compiler:exceptions.py"
Cohesion: 0.06
Nodes (20): main(), compilation(), modify_register_sizes(), ArgumentError, MemoryOverflowError, ArgFormat, ClearIntAF, ClearModpAF (+12 more)

### Community 33 - "scale:Offline/DABitMachine.cpp + scale:LSSS/Open_Protocol.h"
Cohesion: 0.09
Nodes (6): Player, compute_binomial(), MaliciousDABitMachine<aBit>, MaliciousDABitMachine<SBit>::find_cnc_params(), MaliciousDABitMachine<Share2>, timeval

### Community 34 - "scale:FHE/Ring_Element.h + scale:FHE/Ring_Element.cpp"
Cohesion: 0.06
Nodes (24): Plaintext::from_poly(), Plaintext::to_poly(), add(), Ring_Element::check_rep(), Ring_Element::get_constant(), Ring_Element::get_copy_iterator(), Ring_Element::get_write_iterator(), Ring_Element::is_zero() (+16 more)

### Community 35 - "WebAssembly/scale:lib.rs"
Cohesion: 0.07
Nodes (13): Args, BlockHandler, BlockHandler<'a, 'cx, 'wasm>, BlockInfo, Context, Context<'a, 'wasm>, CurrentBlockHandler, CurrentBlockHandler<'a, 'bh, 'cx, 'wasm> (+5 more)

### Community 36 - "scale:OT/exROT.h + scale:OT/COT.h"
Cohesion: 0.05
Nodes (29): aBitFactory, aBits, COTR, COTS, default_l, Delta, G, xvec (+21 more)

### Community 37 - "Assembler/scale:cranelift.rs"
Cohesion: 0.05
Nodes (29): Builder, Builder<'a, 'b>, Compiler, Intrinsic, Bitsint, Convert, GenerateBit, GenerateSquare (+21 more)

### Community 38 - "WebAssembly/scale/scale:emulated_impls/int.rs + WebAssembly/scale/scale:clear_modp.rs"
Cohesion: 0.04
Nodes (12): ClearModp, __rand(), __randc(), __randfloat(), __randint(), __randsint(), i64, close_channel() (+4 more)

### Community 39 - "WebAssembly/scale/scale:lib.rs + WebAssembly/scale/scale:system.rs"
Cohesion: 0.05
Nodes (31): main(), main(), __clear_memory(), __clear_registers(), __crash(), __gc(), __lf(), __restart() (+23 more)

### Community 40 - "compiler:oram.py + compiler:dijkstra.py"
Cohesion: 0.06
Nodes (17): op(), f(), f(), f(), crash, if_(), RAM, RefRAM (+9 more)

### Community 41 - "WebAssembly/scale_std/scale:ieee.rs + WebAssembly/scale_std/scale:local_functions.rs"
Cohesion: 0.08
Nodes (11): IEEE_add(), IEEE_div(), IEEE_mul(), ClearIEEE, i64, SecretIEEE, FP_add(), FP_f2i() (+3 more)

### Community 42 - "WebAssembly/scale_std/scale:secret_ieee.rs + WebAssembly/scale_std/scale:ieee.rs"
Cohesion: 0.08
Nodes (9): __bitsint(), __print_ieee_float(), __xorsintc(), IEEE_eq(), IEEE_i2f(), IEEE_lt(), ClearIEEE, SecretI64 (+1 more)

### Community 43 - "scale:Processor/Processor.cpp + scale:Processor/Processor.h"
Cohesion: 0.08
Nodes (40): numBits(), SmallPrimeDABitGenerator<SBit>::adjust_and_pack(), Wait_For_Preproc(), XOR_Machine<SBit>::xors(), end, calculate_Number_Of_Batches(), Instruction_not_supported_exception, fill_batch() (+32 more)

### Community 44 - "WebAssembly/scale_std/scale:slice.rs + WebAssembly/scale/scale:emulated_impls/array_arith.rs"
Cohesion: 0.14
Nodes (14): __maddc(), __maddm(), __madds(), __mmodc(), __mmulm(), __msubc(), __msubml(), __msubmr() (+6 more)

### Community 45 - "compiler:types.py + compiler:instructions.py"
Cohesion: 0.05
Nodes (9): addint, getspc, getspint, getsps, getspsbit, getspsint, print_int, rpokeint (+1 more)

### Community 46 - "WebAssembly/scale_std/scale:fixed_point.rs + WebAssembly/scale/scale:lib.rs"
Cohesion: 0.13
Nodes (13): Randomize, Reveal, abs_sub(), AppRcr(), approximate_reciprocal(), ClearFixed, ClearFixed<K, F>, .THETA (+5 more)

### Community 47 - "scale:GC/Garbled.h + scale:Tools/MMO.h"
Cohesion: 0.07
Nodes (24): Base_Garbled_Circuit, gab, k, lambda, mmo, one_label, Garbled_Circuit_Serializer<SBit>::deserialize_garbled_circuit_from_binary(), Garbled_Circuit_Serializer<SBit>::deserialize_garbled_circuit_from_json() (+16 more)

### Community 48 - "compiler:oram.py + compiler:GC/types.py"
Cohesion: 0.05
Nodes (17): RecursiveCircuitIndexStructure, bitsBlock, AtLeastOneRecursionIndexStructure, BaseORAMIndexStructure, Block, demux(), demux_list(), gf2nBlock (+9 more)

### Community 49 - "scale:OT/HaAND.h + scale:OT/LaAND.h"
Cohesion: 0.04
Nodes (27): aAND, LA, triples, Mult_aBits(), Mult_Bit(), aAND_Data, aAD_mutex, aANDs (+19 more)

### Community 50 - "compiler:types.py + compiler:instructions.py"
Cohesion: 0.05
Nodes (9): get_global_vector_size(), ldsi, print_float, load_int_to_secret_vector(), cfloat, MemFloat, parse_float(), sfloat (+1 more)

### Community 51 - "scale:Tools/CBC-MAC.h + scale:Tools/aes-ni.cpp"
Cohesion: 0.07
Nodes (32): aes_128_encrypt(), aes_128_schedule(), aes_192_encrypt(), aes_192_schedule(), aes_256_encrypt(), aes_256_schedule(), aes_encrypt(), aes_schedule() (+24 more)

### Community 52 - "scale:Local/Float.cpp + scale:LSSS/PRSS.h"
Cohesion: 0.10
Nodes (40): not_implemented, convert_from_fix(), convert_from_float(), convert_to_double(), convert_to_long(), FP_acos(), FP_add(), FP_asin() (+32 more)

### Community 53 - "WebAssembly/scale_std/scale:array.rs + WebAssembly/scale/scale:emulated_impls/array_arith.rs"
Cohesion: 0.18
Nodes (7): __mdivc(), __mmulc(), &'a Array<ClearModp, N>, &'a Array<SecretModp, N>, Array, Array<ClearModp, N>, Array<SecretModp, N>

### Community 54 - "compiler:path_oram.py"
Cohesion: 0.05
Nodes (14): AtLeastOneRecursionPackedPathORAM, bucket_size_sorter(), Counter, empty_entry_list_sorter(), empty_entry_sorter(), LocalPathORAM, LT(), OptimalORAM() (+6 more)

### Community 55 - "scale:Math/mpn_routines.h + scale:Math/Zp_Data.h"
Cohesion: 0.10
Nodes (24): modp_<L>::randomize(), Sub(), debug_print(), inline_mpn_copyi(), inline_mpn_zero(), mpn_add_fixed_n(), mpn_add_fixed_n_with_carry(), mpn_add_n_use_fixed() (+16 more)

### Community 56 - "scale:Math/bigint.h + scale:Tools/int.h"
Cohesion: 0.09
Nodes (6): Ciphertext, operator<<(), decode_length(), mod(), PRNG, BYTES_TO_INT()

### Community 57 - "scale:OT/BitMatrix.h + scale:OT/BitMatrix.cpp"
Cohesion: 0.08
Nodes (10): invalid_length, BitMatrix, squares, BitMatrixSlice, BitMatrixSlice::BitMatrixSlice(), start, BitMatrix::BitMatrix(), BitMatrixSlice::print() (+2 more)

### Community 58 - "WebAssembly/scale_std/scale:bit_protocols.rs + RustPrograms/examples/test_bitdecfull/main.rs"
Cohesion: 0.10
Nodes (35): main(), main(), addition_op(), BitAdd(), BitDec(), BitDecFull(), BitDecFullBig(), BitIncrement() (+27 more)

### Community 59 - "WebAssembly/scale/scale:secret_i64.rs + WebAssembly/scale/scale:emulated_impls/bitwise.rs"
Cohesion: 0.10
Nodes (10): __invsint(), __neg(), __negb(), __sand(), __sintbit(), __eqzsint(), __ltzsint(), i64 (+2 more)

### Community 60 - "WebAssembly/scale_std/scale:integer.rs + WebAssembly/scale_std/scale:fixed_point.rs"
Cohesion: 0.12
Nodes (4): __reqbl(), ClearInteger, ClearInteger<K>, SecretInteger

### Community 61 - "scale:GC/Circuit.h + scale:GC/SimplifyCircuit.h"
Cohesion: 0.17
Nodes (10): bad_value, circuit_error, cnt_numI(), Evaluate(), Execute_MAND_Gate(), Find_Function_One(), Find_Function_Two(), SimplifyCircuit (+2 more)

### Community 62 - "scale:FHE/Rq_Element.h + scale:FHE/Rq_Element.cpp"
Cohesion: 0.08
Nodes (18): level_mismatch, add(), Rq_Element::assign_one(), Rq_Element::assign_zero(), Rq_Element::get_iterator(), Rq_Element::infinity_norm(), Rq_Element::is_zero(), Rq_Element::mul_by_p1() (+10 more)

### Community 63 - "scale:OT/CRS.h + scale:OT/DMC.h"
Cohesion: 0.11
Nodes (12): CRS, curve, G, H, params, DM_PK, g, h (+4 more)

### Community 64 - "scale:OT/BitMatrix.cpp + scale:OT/BitMatrix.h"
Cohesion: 0.06
Nodes (22): square128::print(), square128::set_zero(), square128::transpose(), matrix16x8, matrix16x8::input(), rows, matrix16x8::transpose(), whole (+14 more)

### Community 65 - "WebAssembly/scale_std/scale:slice.rs + WebAssembly/scale_std/scale:guard.rs"
Cohesion: 0.08
Nodes (6): Guard, GuardMut, Box, Slice<T>, SliceIter, SliceIter<T>

### Community 66 - "compiler:core.py"
Cohesion: 0.06
Nodes (23): A, Array, CF, _cfix, _cint, F, _fixregister, for_range_multithread() (+15 more)

### Community 67 - "compiler:types.py + compiler:instructions.py"
Cohesion: 0.05
Nodes (8): popc, popint, pops, popsbit, popsint, rand, _register, vectorized_classmethod()

### Community 68 - "scale:Offline/offline_Maurer.cpp + scale:Offline/offline_Reduced.cpp"
Cohesion: 0.12
Nodes (22): PRSS, batch, batch_pos, PRZS, G, whoami, clear_vector_string(), mult_inner_subroutine_one() (+14 more)

### Community 69 - "scale:Online/Machine.h + scale:Online/Machine.cpp"
Cohesion: 0.05
Nodes (18): Machine, daBitMachine, io, LF_Table, machine_ready, Mc, Mr, Ms (+10 more)

### Community 70 - "compiler:circuit_oram.py + compiler:oram.py"
Cohesion: 0.08
Nodes (17): AtLeastOneRecursionPackedCircuitORAM, CircuitORAM, comp_binary(), comp_step(), DebugCircuitORAM, find_deeper(), find_deepest(), first_diff() (+9 more)

### Community 71 - "scale:Converter/Base_Triple.h + scale:Processor/Processor.h"
Cohesion: 0.06
Nodes (15): Base_Matrix_Triple, last_retrieved_index_per_channel, Triple_Types, Base_Triple, Beaver_Type, last_retrieved_index_per_channel, Matrix_Triple_Types, map (+7 more)

### Community 72 - "scale:Offline/DABitGenerator.h + scale:Offline/DABitGenerator.cpp"
Cohesion: 0.05
Nodes (20): AbstractDABitGenerator, buff, FRand, num_dabits, online_thread_num, prss, timers, total (+12 more)

### Community 73 - "scale:OT/aBitVector.h + scale:OT/aBitVector.cpp"
Cohesion: 0.09
Nodes (8): aBitVector, x, eval_circuit_2(), eval_circuit_bit(), mul(), Processor<aBitVector2, Share2>::apply_GC(), Processor<aBitVector, aBit>::apply_GC(), Processor<aBitVector, aBit>::evaluate_garbled_circuit()

### Community 74 - "compiler:instructions_base.py"
Cohesion: 0.06
Nodes (13): ClearShiftInstruction, DataInstruction, DirectMemoryInstruction, DirectMemoryWriteInstruction, dummywrite, format_str_is_reg(), format_str_is_writeable(), Instruction (+5 more)

### Community 75 - "scale:LSSS/ShareData.h + scale:System/Init.h"
Cohesion: 0.05
Nodes (33): OfflineType, Fake, Maurer, Reduced, SPDZ, ShareData, AS, Etype (+25 more)

### Community 76 - "scale:Math/gfp.h + scale:Math/Zp_Data.h"
Cohesion: 0.07
Nodes (5): gfp_, a, ZpD, operator<<(), to_bigint()

### Community 77 - "scale:Math/modp.hpp + scale:Math/Zp_Data.h"
Cohesion: 0.12
Nodes (31): Find_Primitive_Root_2power(), Ring_Element::assign_one(), Ring_Element::assign_zero(), mul_by_X_i(), areEqual(), assignOne(), assignZero(), Inv() (+23 more)

### Community 78 - "scale:Processor/Instruction.h + scale:Processor/Instruction.cpp"
Cohesion: 0.07
Nodes (22): PRSS_Base<Share2, gf2>, PRSS_Base<Share, gfp>, BaseInstruction, m, n, opcode, p, r (+14 more)

### Community 79 - "Assembler/scale:compiler.rs + Assembler/scale:bin/cranelift-ir.rs"
Cohesion: 0.06
Nodes (11): Error, ErrorReported, Io, main(), Error, ErrorReported, Io, Error (+3 more)

### Community 80 - "scale:FHE/Random_Coins.h + scale:FHE/Rq_Element.h"
Cohesion: 0.07
Nodes (9): operator<<(), add(), FHE_PK, mul_by_X_i(), Random_Coins, params, uu, vv (+1 more)

### Community 81 - "scale:FHE/Plaintext.h + scale:FHE/Plaintext.cpp"
Cohesion: 0.09
Nodes (16): Plaintext::allocate(), Plaintext::negate(), mul(), operator<<(), Plaintext, a, b, Field_Data (+8 more)

### Community 82 - "scale:Setup.cpp + scale:System/Init.cpp"
Cohesion: 0.10
Nodes (13): generate_empty_choicebits_file_for_players(), init_certs_cin(), init_certs_rust(), init_conversion_rust(), init_helper(), init_secret_sharing_cin(), init_secret_sharing_inner(), init_secret_sharing_rust() (+5 more)

### Community 83 - "WebAssembly/scale/scale:alloc.rs + WebAssembly/scale/scale:emulated_impls/memory.rs"
Cohesion: 0.07
Nodes (20): Allocate, .N, &'static Allocator<ClearModp>, .N, &'static Allocator<i64>, .N, &'static Allocator<SecretI64>, .N (+12 more)

### Community 84 - "WebAssembly/scale/scale:emulated_impls/stacks.rs"
Cohesion: 0.08
Nodes (24): __peekc(), __peeks(), __peeksbit(), __peeksint(), __pokec(), __pokes(), __pokesbit(), __pokesint() (+16 more)

### Community 85 - "scale:Input_Output/Input_Output_FS.h + scale:Exceptions/Exceptions.h"
Cohesion: 0.08
Nodes (10): crash_requested, Input_Output_FS::get_type(), Input_Output_FS, Channel_Type, Input, Output, human, input_channels (+2 more)

### Community 86 - "WebAssembly/scale:error.rs + WebAssembly/scale:instruction.rs"
Cohesion: 0.06
Nodes (5): Error, Io, Raw, CurrentBlockHandler<'a, 'bh, 'cx, 'wasm>, main()

### Community 88 - "compiler:types.py + compiler:GC/types.py"
Cohesion: 0.07
Nodes (6): DynamicArray, Array, cintArray, regintArray, sintArray, sregintArray

### Community 89 - "scale:GC/Garbled_Circuit_Serializer.h + scale:GC/Garbled_Circuit_Serializer.cpp"
Cohesion: 0.06
Nodes (25): aBitDTO, K, M, x, Base_Garbled_Circuit_DTO, gab_dto, k_dto, lambda_dto (+17 more)

### Community 90 - "scale:Offline/offline_phases.cpp + scale:OT/aBit_Thread.cpp"
Cohesion: 0.10
Nodes (18): encode_length(), check_exit(), make_Mod2_Thread_decision(), Mod2_Triple_Thread(), bit_phase(), check_exit(), inputs_phase(), mult_phase() (+10 more)

### Community 91 - "compiler:gs.py"
Cohesion: 0.07
Nodes (9): Matchmaker, f(), f(), f(), OMatrix, OMatrixRow, OReverseMatrix, OReverseMatrixRow (+1 more)

### Community 92 - "compiler:permutation.py"
Cohesion: 0.08
Nodes (18): bitwise_list_comparator(), cond_swap(), cond_swap_bit(), config_shuffle(), configure_waksman(), list_comparator(), merge(), odd_even_merge() (+10 more)

### Community 93 - "WebAssembly/scale_std/scale:circuits.rs + WebAssembly/scale_std/scale:math.rs"
Cohesion: 0.08
Nodes (28): main(), AES128(), AES192(), AES256(), AES_128, AES_192, AES_256, FP_ADD (+20 more)

### Community 94 - "WebAssembly/scale_std/scale:math.rs"
Cohesion: 0.08
Nodes (4): ClearFloat<V, P, DETECT_OVERFLOW>, FAbs, SecretFixed<K, F, KAPPA>, SecretFloat<V, P, KAPPA, DETECT_OVERFLOW>

### Community 95 - "WebAssembly/scale_std/scale:math_generic.rs + WebAssembly/scale_std/scale:math.rs"
Cohesion: 0.10
Nodes (14): ClearFixed<K, F>, kernel_acos(), kernel_asin(), kernel_atan(), kernel_cos(), kernel_exp2(), kernel_log2(), kernel_sin() (+6 more)

### Community 96 - "compiler:dijkstra.py"
Cohesion: 0.08
Nodes (3): HeapEntry, HeapORAM, HeapQ

### Community 97 - "compiler:FixedPt.py + compiler:util.py"
Cohesion: 0.08
Nodes (19): AppRcr(), Div(), MSB(), Norm(), norm_simplified_SQ(), norm_SQ(), xorci, is_constant() (+11 more)

### Community 98 - "scale:LSSS/ShareData2.h + scale:LSSS/ShareData.h"
Cohesion: 0.07
Nodes (18): operator<<(), ShareData2, AS, M, OpenC, Parity, RCt, ReconS (+10 more)

### Community 99 - "scale:OT/BitVector.h + scale:OT/BitMatrix.h"
Cohesion: 0.08
Nodes (6): BitVector, bytes, length, nbits, nbytes, DIV_CEIL()

### Community 100 - "WebAssembly/scale_std/scale:integer.rs + WebAssembly/scale_std/scale:bit_protocols.rs"
Cohesion: 0.16
Nodes (5): modp_two_power(), PRandM_Slice(), B2U(), Pow2(), SecretInteger<K, KAPPA>

### Community 101 - "WebAssembly/scale/scale:secret_bit.rs + WebAssembly/scale/scale:emulated_impls/conversion.rs"
Cohesion: 0.11
Nodes (12): main(), __convint(), __convmodp(), __convregsreg(), __convsbitsint(), __convsintsbit(), __convsintsreg(), __convsregsint() (+4 more)

### Community 102 - "compiler:machine.py + compiler:library.py"
Cohesion: 0.09
Nodes (19): f(), f(), print_char, print_char4, print_ln(), print_str(), print_plain_str(), runtime_error() (+11 more)

### Community 104 - "WebAssembly/scale:stack.rs + WebAssembly/scale:function_call.rs"
Cohesion: 0.12
Nodes (8): CurrentBlockHandler<'a, 'bh, 'cx, 'wasm>, AsRegisterKind, PersistentKind, BlockReturn, FunctionReturn, Local, Stack, ValType

### Community 105 - "scale:LSSS/CAS.h + scale:LSSS/CAS.cpp"
Cohesion: 0.14
Nodes (19): add_row(), CAS, delta, delta_plus, gamma, gamma_minus, n, spec_as_unqualified (+11 more)

### Community 106 - "scale:Mod2Engine/aBitVector2.h + scale:Mod2Engine/aBitVector2.cpp"
Cohesion: 0.13
Nodes (8): aBitVector2, p, x, collapse(), eval_circuit_2(), eval_circuit_bit(), expand(), mul()

### Community 107 - "scale:OT/ROT.h + scale:OT/BitMatrix.h"
Cohesion: 0.07
Nodes (16): OT_Receiver, b, complete, crs, M, pk, PRG, sk (+8 more)

### Community 108 - "scale:Processor/Program.h + scale:Processor/Instruction.h"
Cohesion: 0.07
Nodes (19): RegType, DUAL, DUALBIT, INT, MAX_REG_TYPE, MODP, NONE, SBIT (+11 more)

### Community 109 - "compiler:oram.py + compiler:path_oram.py"
Cohesion: 0.08
Nodes (17): AtLeastOneRecursionPackedCircuitORAMWithEmpty, AtLeastOneRecursionPackedORAMWithEmpty, EmptyException, get_bit(), get_block(), get_log_value_size(), get_parallel(), get_value_size() (+9 more)

### Community 110 - "KeyGen/MASCOTTriples.h"
Cohesion: 0.06
Nodes (28): MASCOTTriples, bit_size_field, combined_triples, COPE_R, COPE_S, Delta, G, G2 (+20 more)

### Community 111 - "scale:FHE/ZKPoK.h + scale:FHE/Plaintext.h"
Cohesion: 0.06
Nodes (19): condition, Diagonal, General, ZKPoK, A, buff, e, eq (+11 more)

### Community 112 - "scale:Math/gf2.h"
Cohesion: 0.09
Nodes (3): gf2, a, operator<<()

### Community 113 - "scale:Tools/random.h + scale:Tools/random.cpp"
Cohesion: 0.08
Nodes (17): PRNG::get_double(), PRNG::get_doubleword(), PRNG::get_uchar(), PRNG::get_uint(), PRNG::get_word(), PRNG::InitSeed(), PRNG::next(), PRNG::print_state() (+9 more)

### Community 114 - "scale:Converter/Triple_Type_DTO.h + scale:Converter/Triple_Type_DTO.cpp"
Cohesion: 0.12
Nodes (11): NN_Triple_Type_DTO::NN_Triple_Type_DTO(), NN_Triple_Type_DTO, Triple_Type_DTO, columns_A_, columns_B_, columns_C_, id_, rows_A_ (+3 more)

### Community 115 - "scale:GC/Garbled_Circuit_Exceptions.h"
Cohesion: 0.08
Nodes (14): Batch_insert_size_too_big, message, Error_updating_loaded_circuits_exception, message, Garbled_circuit_file_not_found, message, Garbled_Circuit_Storage_Type_Not_Found, message (+6 more)

### Community 116 - "scale:Tools/ezOptionParser.h + scale:Player.cpp"
Cohesion: 0.09
Nodes (21): main(), Usage(), CommandLineToArgvA(), ezOptionParser, doublespace, example, firstArgs, footer (+13 more)

### Community 117 - "Assembler/scale:lexer.rs + Assembler/scale:span.rs"
Cohesion: 0.09
Nodes (11): UnknownInstruction, Const, Bool, Int, gen_register!, MapAllValues, Spanned<U>, Expansion (+3 more)

### Community 118 - "compiler:mpc_math.py"
Cohesion: 0.16
Nodes (28): acos(), asin(), atan(), cos(), exp2_fx(), lin_app_SQ(), load_sint(), log2_fx() (+20 more)

### Community 119 - "scale:Converter/Converter_Storage.h + scale:DatabaseControllers/MySQL_Controller.h"
Cohesion: 0.09
Nodes (6): Converter_Storage, MySQL_Converter_Storage, controller, insert_batch_size, MySQL_Controller, connection

### Community 120 - "scale:GC/Circuit.h + Test/Test-Merge.cpp"
Cohesion: 0.12
Nodes (16): Circuit, GateI, GateO, GateT, imap, num_AND, numI, numO (+8 more)

### Community 121 - "scale:LSSS/Share2.h + scale:Mod2Engine/aBitVector2.h"
Cohesion: 0.13
Nodes (7): DabitDTO<Share2DTO>::from_domain_model(), Share2, a, p, SD, AbstractDABitGenerator<aBit>::generate_masks(), AbstractDABitGenerator<Share2>::generate_masks()

### Community 122 - "scale:System/Networking.cpp + scale:System/Player.cpp"
Cohesion: 0.13
Nodes (10): Close_Connections(), Get_Connections(), number_to_string(), OpenConnection(), OpenListener(), receive(), send(), Init_SSL_CTX() (+2 more)

### Community 124 - "WebAssembly/scale_std/scale:math.rs"
Cohesion: 0.09
Nodes (5): Constants, Float, Floor, SecretIEEE, Sqrt

### Community 125 - "Assembler/scale:main.rs + Assembler/scale:asm/statement.rs"
Cohesion: 0.13
Nodes (24): RegisterModeRead, .MODE, RegisterModeTrait, .MODE, RegisterModeWrite, .MODE, RegisterMode, Read (+16 more)

### Community 126 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.15
Nodes (17): CmpOptStringPtr(), ezOptionParser::~ezOptionParser(), ezOptionValidator::~ezOptionValidator(), fromString(), isdigit(), StringsToStrings(), ToD(), ToF() (+9 more)

### Community 127 - "scale:Input_Output/Input_Output_DB.h + scale:Input_Output/Input_Output_DB.cpp"
Cohesion: 0.11
Nodes (9): Input_Output_DB::get_type(), Input_Output_DB, Channel_Type, Input, Output, database, human, last_retrieved_index_per_channel (+1 more)

### Community 128 - "scale:LSSS/MSP.h + scale:LSSS/MSP.cpp"
Cohesion: 0.11
Nodes (4): MSP, Gen, ns, MSP<T>::make_multiplicative()

### Community 129 - "scale:Offline/offline_data.h"
Cohesion: 0.07
Nodes (24): offline_control_data, bit_mutex, finish_offline, finished_offline, finished_online, IO_ZKPoKs, maxb, maxI (+16 more)

### Community 130 - "scale:OT/COPE.h + scale:OT/COPE.cpp"
Cohesion: 0.09
Nodes (19): Receiver_COPE, bit_size_field, choicebits, connection, Delta, g, nbSender, q (+11 more)

### Community 131 - "WebAssembly/scale/scale:emulated_impls/load_store.rs + WebAssembly/scale/examples/clear_text_math.rs"
Cohesion: 0.11
Nodes (16): main(), main(), __ldi(), __ldmc(), __ldmci(), __ldms(), __ldmsi(), __ldmsint() (+8 more)

### Community 132 - "WebAssembly/scale/scale:alloc.rs + WebAssembly/scale_std/scale:heap.rs"
Cohesion: 0.10
Nodes (8): Allocator, ClearModp, GetAllocator, i64, SecretI64, SecretModp, ArrayAllocator, Box<T>

### Community 133 - "Assembler/scale:transforms/validate.rs + WebAssembly/scale:extern_call.rs"
Cohesion: 0.08
Nodes (8): generate_bytecode(), name2instr(), ExpectedGot, Pass, Pass, validate(), CurrentBlockHandler<'a, 'bh, 'cx, 'wasm>, TEST_MEMORY_OFFSET

### Community 134 - "Assembler/scale:asm/graphviz.rs + Assembler/scale:bin/scale_repo_helper.rs"
Cohesion: 0.09
Nodes (7): Body<'a>, table_end(), table_start(), Args, main(), check_broken_asm(), optimizations()

### Community 135 - "compiler:allocator.py"
Cohesion: 0.11
Nodes (7): Merger, add_edge(), handle_mem_access(), keep_order(), mem_access(), read(), do_merge()

### Community 136 - "compiler:oram.py"
Cohesion: 0.08
Nodes (4): Entry, f(), f(), ValueTuple

### Community 137 - "WebAssembly/scale_std/scale:sqrt.rs + WebAssembly/scale_std/scale:float_subroutines.rs"
Cohesion: 0.15
Nodes (9): ConstU64, Clear_Int2Fl(), Secret_Int2Fl(), Clear_MSB(), Clear_norm_simplified_SQ(), ClearFixed<K, F>, Secret_MSB(), Secret_norm_simplified_SQ() (+1 more)

### Community 138 - "scale:LSSS/MSP.cpp + scale:LSSS/MSP.h"
Cohesion: 0.10
Nodes (14): MSP<gf2>, MSP<gfp>, msp_node, code, v, MSP<T>::assign(), MSP<T>::check_qualified(), MSP<T>::extract_rows() (+6 more)

### Community 139 - "scale:LSSS/Open_Protocol.h + scale:LSSS/Open_Protocol.cpp"
Cohesion: 0.13
Nodes (10): Open_Protocol, buff, counter, macs, number_of_used_connections, open_cnt, sha256, vals (+2 more)

### Community 140 - "scale:Math/Matrix.cpp + scale:LSSS/Schur_Matrices.cpp"
Cohesion: 0.11
Nodes (14): operator<<(), Schur_Matrices<gf2>, Schur_Matrices<gfp>, Schur_Matrices<T>::initialize(), tensor(), BackSubst(), dot_product(), Gauss_Elim() (+6 more)

### Community 141 - "scale:Offline/FakePrep.h + scale:Offline/FakePrep.cpp"
Cohesion: 0.14
Nodes (12): FakePrep, bits, FakePrep::FakePrep(), rewind_bits, rewind_squares, rewind_triples, squares, triples (+4 more)

### Community 142 - "scale:Offline/XOR_Machine.h + scale:Offline/XOR_Machine.cpp"
Cohesion: 0.08
Nodes (13): XOR_Machine, allSh2, allShp, opened, XOR_Machine<SBit>::check_correctness(), XOR_Machine<SBit>::check_debug(), XOR_Machine<SBit>::combine(), XOR_Machine<SBit>::consistency_check() (+5 more)

### Community 143 - "compiler:matrix_triple_lib.py + compiler:offline_triple_lib.py"
Cohesion: 0.12
Nodes (15): CT_DYN, CTRIPLE, LOADCT, get_next_matrix_triple(), get_next_matrix_triple_as_matrix(), get_next_matrix_triple_as_vector(), get_specific_matrix_triple(), get_specific_matrix_triple_as_matrix() (+7 more)

### Community 145 - "scale:Tools/Storage_Config.h + scale:Tools/Storage_Config.cpp"
Cohesion: 0.11
Nodes (13): General_storage_type, File_System_Garbled_Circuit_Storage_Type, MySQL_Storage_Type, Storage_Config, CONFIG_FILE_BASE_NAME, file_system_storage_directory, general_storage_type, mysql_database (+5 more)

### Community 147 - "scale:Math/gf2n.cpp + scale:Math/gf2n.h"
Cohesion: 0.11
Nodes (7): division_by_zero, gf2n::invert(), int129, lower, msb, is_ge(), operator<<()

### Community 148 - "scale:Input_Output/Database.h + scale:Input_Output/IO_exceptions.h"
Cohesion: 0.17
Nodes (6): Database, connection, Database::Database(), driver, No_gfp_found_exception, No_share_found_exception

### Community 150 - "scale:FHE/Generator.h + scale:FHE/Plaintext.h"
Cohesion: 0.11
Nodes (9): ConversionIterator, i, Generator, Iterator, i, WriteConversionIterator, i, tmp (+1 more)

### Community 151 - "scale:Processor/Processor_IO.h + scale:Processor/Processor_IO.cpp"
Cohesion: 0.16
Nodes (11): Processor_IO, Processor_IO<aBitVector2, Share2>, Processor_IO<aBitVector, aBit>, epsilon, rshares, Processor_IO<SRegint, SBit>::Common_Subroutine_I(), Processor_IO<SRegint, SBit>::Common_Subroutine_O(), Processor_IO<SRegint, SBit>::mprivate_input() (+3 more)

### Community 152 - "scale:System/Player.h + scale:Tools/buffer.h"
Cohesion: 0.08
Nodes (16): Open_Protocol, Open_Protocol2, Player, buff, clocks, G, mac_keys, me (+8 more)

### Community 153 - "WebAssembly/scale/scale:emulated_impls/logical_instructions.rs"
Cohesion: 0.14
Nodes (20): __andc(), __andci(), __andsb(), __andsint(), __andsintc(), __orc(), __orci(), __orsb() (+12 more)

### Community 154 - "compiler:library.py + compiler:oram.py"
Cohesion: 0.13
Nodes (20): decorator(), for_range_parallel(), if_e(), decorator(), loopy_odd_even_merge_sort(), loop(), inner(), f() (+12 more)

### Community 155 - "scale:FHE/Ciphertext.h + scale:FHE/Ciphertext.cpp"
Cohesion: 0.16
Nodes (10): data_mismatch, add(), Ciphertext, cc0, cc1, params, FHE_PK, mul() (+2 more)

### Community 156 - "scale:Utils/DTO_Format_Utils.h + scale:Input_Output/GFP_DTO.h"
Cohesion: 0.21
Nodes (3): load_beaver_triples(), load_bounded_randomness(), DTO_Format_Utils

### Community 157 - "scale:Input_Output/Input_Output_Simple.h + scale:Input_Output/Input_Output_Simple.cpp"
Cohesion: 0.14
Nodes (4): Input_Output_Simple, human, inpf, outf

### Community 158 - "scale:Tools/Timer.h + scale:Tools/Timer.cpp"
Cohesion: 0.14
Nodes (11): convert_ns_to_seconds(), Timer::elapsed(), Timer, clock_id, elapsed_time, running, startv, timespec (+3 more)

### Community 159 - "Test/Test-FP.cpp"
Cohesion: 0.37
Nodes (18): bits_to_double(), bits_to_long(), bits_to_ulong(), double_to_bits(), extract_data(), long_to_bits(), main(), print_bits() (+10 more)

### Community 160 - "scale:Online/Schedule.h + scale:Online/Schedule.cpp"
Cohesion: 0.11
Nodes (11): Schedule::Load_Programs(), read_file(), Schedule, compiler_command, line_number, max_nt, name, progname (+3 more)

### Community 161 - "scale:Input_Output/Input_Output_Test.h + scale:Input_Output/Input_Output_Test.cpp"
Cohesion: 0.15
Nodes (4): Input_Output_Test, human, inpf, outf

### Community 162 - "scale:Mod2Engine/Mod2Maurer.cpp + scale:LSSS/PRSS.h"
Cohesion: 0.22
Nodes (12): PRSS2, check_routine(), check_triples(), Gen_Checked_Triples(), Mult_Bit(), Mult_Bits(), mult_inner_subroutine_one(), mult_inner_subroutine_two() (+4 more)

### Community 163 - "scale:System/RunTime.cpp"
Cohesion: 0.11
Nodes (17): Run_Scale(), thread_info, csockets, ctx, industry, machine, MacK, me (+9 more)

### Community 165 - "scale:Offline/DABitGenerator.cpp + scale:Offline/XOR_Machine.cpp"
Cohesion: 0.10
Nodes (12): daBitVector<aBit>, daBitVector<Share2>, LargePrimeDABitGenerator<aBit>, LargePrimeDABitGenerator<Share2>, SmallPrimeDABitGenerator<aBit>, SmallPrimeDABitGenerator<Share2>, XOR_Machine<aBit>, XOR_Machine<SBit>::bit_equality() (+4 more)

### Community 166 - "scale:FHE/Distributions.h + scale:FHE/Distributions.cpp"
Cohesion: 0.12
Nodes (8): GaussianGenerator, HalfGenerator, RandomGenerator, G, sample_Gauss(), sample_half(), UniformGenerator, B

### Community 167 - "Test/Test-Convert.cpp + Test/Test-Circuit.cpp"
Cohesion: 0.32
Nodes (16): ulong_to_bits(), main(), test_AES128(), test_AES192(), test_AES256(), test_SHA3(), bits_to_ulong(), main() (+8 more)

### Community 168 - "scale:Input_Output/Input_Output_C.h + scale:Input_Output/Input_Output_C.cpp"
Cohesion: 0.17
Nodes (4): create_input_output_base_rust(), Input_Output_C, handle, ScaleIoHandle

### Community 169 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.25
Nodes (7): size, SplitDelim(), StringsToDoubles(), StringsToFloats(), StringsToInts(), StringsToLongs(), StringsToULongs()

### Community 170 - "WebAssembly/scale/impl_generator/scale:lib.rs"
Cohesion: 0.21
Nodes (16): asm_ty(), bigint_to_bits(), bin_op_impl(), check_ty_for_impl(), create_binop(), from_impls(), from_mem_ops(), GENERICS (+8 more)

### Community 173 - "scale:Mod2Engine/Mod2_Thread.h"
Cohesion: 0.13
Nodes (10): Mod2_Thread_Data, B, C, disabled, MD2_mutex, N, T_cnt, T_Store (+2 more)

### Community 174 - "scale:Offline/DABitMachine.h + scale:Offline/DABitMachine.cpp"
Cohesion: 0.10
Nodes (13): DABitMachineBase, bucket_size, cnc_param, nBitsPerLoop, pre_cnc_params, sec, timer, MaliciousDABitMachine (+5 more)

### Community 175 - "scale:OT/SimpleROT.h"
Cohesion: 0.11
Nodes (13): SimpleOT_Receiver, b, complete, crs, PRG, S, SimpleOT_Sender, complete (+5 more)

### Community 176 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.11
Nodes (10): OptionGroup, args, defaults, delim, expectArgs, flags, help, isRequired (+2 more)

### Community 177 - "WebAssembly/scale_std/scale:BitProtocols.rs"
Cohesion: 0.21
Nodes (17): addition_op(), BitAdd(), carry(), CarryOut(), CarryOutAux(), ceil_log_2(), Inv(), KOpL() (+9 more)

### Community 178 - "WebAssembly/scale/scale:emulated_impls/multiplication_division.rs + RustPrograms/examples/p_test/main.rs"
Cohesion: 0.17
Nodes (10): __divc(), __divci(), __modc(), __modci(), __mul2sint(), __mulc(), __mulci(), __mulm() (+2 more)

### Community 179 - "Test/Test-Simplify.cpp + scale:GC/SimplifyCircuit.h"
Cohesion: 0.19
Nodes (8): bigint_to_bits(), long_to_bits(), init_conversion(), Simplify(), do_test(), main(), test_add_p(), test_LSSS_to_GC()

### Community 180 - "scale:System/SystemData.h + scale:System/RunTime.h"
Cohesion: 0.17
Nodes (8): SystemData, fake_offline, fake_sacrifice, IP, n, PlayerCN, PlayerCRT, RootCRT

### Community 181 - "WebAssembly/scale/scale:emulated_impls.rs + WebAssembly/scale/scale:emulated_impls/numb_th.rs"
Cohesion: 0.19
Nodes (9): BigInt, crate::ClearModp, crate::SecretModp, is_even(), jacobi(), __legendrec(), reciprocity(), two_over() (+1 more)

### Community 182 - "Assembler/documentation_parser/scale:lib.rs"
Cohesion: 0.22
Nodes (5): Arg, Group, Groups, Instruction, parse_arg()

### Community 183 - "scale:LSSS/Share2.cpp + scale:LSSS/Share2.h"
Cohesion: 0.16
Nodes (7): combine(), Share2::assign_one(), Share2::assign_zero(), make_shares(), powers2, arr, swap_shares()

### Community 184 - "WebAssembly/scale/scale:secret_modp.rs + WebAssembly/scale/scale:lib.rs"
Cohesion: 0.17
Nodes (3): ConstI32, ConstI32<I>, SecretModp

### Community 185 - "scale:Online/Machine.cpp"
Cohesion: 0.12
Nodes (5): Machine<aBitVector2, Share2>, Machine<aBitVector, aBit>, Machine<SRegint, SBit>::SetUp_Memory(), Machine<SRegint, SBit>::start_timer(), Machine<SRegint, SBit>::stop_timer()

### Community 186 - "scale:Processor/Memory.h"
Cohesion: 0.12
Nodes (7): Memory, def_value, free_list, initialized, M, memory_mutex, mp

### Community 188 - "Assembler/scale:binary/instructions.rs + Assembler/documentation_parser/scale:lib.rs"
Cohesion: 0.16
Nodes (12): instructions(), Arg, ArgTy, Channel, Int, List, Player, Register (+4 more)

### Community 189 - "compiler:floatingpoint.py"
Cohesion: 0.13
Nodes (7): convert_float(), FlAbs(), FLRound(), Int2FL(), SDiv_mono(), shift_two(), TruncRoundNearestAdjustOverflow()

### Community 190 - "scale:Math/Integer.h + scale:Math/Integer.cpp"
Cohesion: 0.13
Nodes (3): Integer, a, operator+=()

### Community 191 - "WebAssembly/scale/scale:emulated_impls/addition.rs"
Cohesion: 0.33
Nodes (13): __addc(), __addci(), __addm(), __adds(), __addsi(), __subc(), __subcfi(), __subci() (+5 more)

### Community 192 - "compiler:oram.py"
Cohesion: 0.15
Nodes (5): List, LocalIndexStructure, f(), f(), random_block()

### Community 194 - "WebAssembly/scale_std/scale:local_functions.rs + RustPrograms/examples/test_local_functions/main.rs"
Cohesion: 0.31
Nodes (8): main(), crash(), from_float(), Gauss_Elim(), Matrix_Mul_CC(), Matrix_Mul_CS(), Matrix_Mul_SC(), to_fix()

### Community 195 - "scale:GC/Base_Circuits.h + scale:Exceptions/Exceptions.h"
Cohesion: 0.16
Nodes (7): invalid_circuit, Base_Circuits, Circuits, convert_ok, loaded, location, load_circuit()

### Community 196 - "scale:Processor/Memory.cpp + scale:Exceptions/Exceptions.h"
Cohesion: 0.14
Nodes (8): memory_invalid_size, Memory<aBitVector>, Memory<aBitVector2>, Memory<gfp>, Memory<Integer>, Memory<Share>, Memory<T>::initialize(), operator<<()

### Community 197 - "scale:Offline/offline_data.h"
Cohesion: 0.15
Nodes (14): bits_data, bb, sacrificed_data, BD, ID, SD, TD, squares_data (+6 more)

### Community 198 - "scale:OT/aBit_Thread.h + scale:OT/OT_Thread_Data.h"
Cohesion: 0.13
Nodes (9): aBit_Data, aBD_mutex, aBits, kill, OT_Thread_Data, aAD, aBD, disabled (+1 more)

### Community 199 - "scale:FHE/FFT.cpp + scale:FHE/FFT_Data.h"
Cohesion: 0.26
Nodes (7): FFT(), FFT2(), FFT_Iter(), FFT_Iter2(), NaiveFFT(), modp, Test_2()

### Community 200 - "scale:Input_Output/Share_DTO.h + scale:Input_Output/Input_Output_DB.h"
Cohesion: 0.20
Nodes (5): Share_DTO, id, mac_share, player, share

### Community 201 - "scale:Math/modp.h"
Cohesion: 0.18
Nodes (3): Add(), modp_, x

### Community 202 - "compiler:allocator.py + compiler:exceptions.py"
Cohesion: 0.21
Nodes (7): determine_scope(), find_in_scope(), read(), write(), StraightlineAllocator, RegisterOverflowError, format_trace()

### Community 203 - "compiler:instructions_base.py"
Cohesion: 0.17
Nodes (3): CISC, vectorize(), __init__()

### Community 204 - "scale:LSSS/ShareData.h + scale:LSSS/MSP.h"
Cohesion: 0.29
Nodes (5): Schur_Matrices, MSP, Mod2Engine, HSS, notHSS

### Community 205 - "scale:LSSS/ShareData.cpp + scale:LSSS/ShareData.h"
Cohesion: 0.26
Nodes (7): find_one_assignment(), number_sets_assigned(), operator<<(), set_already_assigned(), set_sets_to_parties(), vec_is_zero(), main()

### Community 206 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.15
Nodes (13): TYPE, D, F, NOTYPE, S1, S2, S4, S8 (+5 more)

### Community 207 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.15
Nodes (13): TYPE2, DOUBLE, FLOAT, INT16, INT32, INT64, INT8, NOTYPE2 (+5 more)

### Community 208 - "WebAssembly/scale/scale:emulated_impls/array_arith.rs + WebAssembly/scale_std/scale:array.rs"
Cohesion: 0.21
Nodes (8): __mbitdecc(), __mbitdecint(), __mevalcc(), __mevalsc(), __mrevc(), __mrevs(), Array<i64, N>, Slice<i64>

### Community 209 - "WebAssembly/scale/scale:emulated_impls/secret_instructions.rs"
Cohesion: 0.26
Nodes (10): __addsint(), __addsintc(), __divsint(), __ldsbit(), __ldsint(), __mulsint(), __mulsintc(), __subcints() (+2 more)

### Community 210 - "WebAssembly/scale/scale:emulated_impls/debug_printing.rs + WebAssembly/scale/scale:emulated_impls/data_access.rs"
Cohesion: 0.20
Nodes (3): __bit(), __print_fix(), __print_reg()

### Community 211 - "compiler:FixedPt.py"
Cohesion: 0.17
Nodes (5): approximate_reciprocal(), block(), twos_complement(), cint_cint_division(), sint_cint_division()

### Community 214 - "scale:Player.cpp + KeyGen/PlayerKeyGen.cpp"
Cohesion: 0.17
Nodes (4): main(), main_logic(), run_scale_from_rust(), Destroy_SSL_CTX()

### Community 215 - "scale:Offline/sacrifice.cpp + scale:Tools/util_containers.cpp"
Cohesion: 0.39
Nodes (7): sacrifice_bits(), sacrifice_phase_bits(), sacrifice_phase_squares(), sacrifice_phase_triples(), sacrifice_squares(), sacrifice_triples(), Split_Lists()

### Community 216 - "WebAssembly/scale_std/scale:iter.rs"
Cohesion: 0.21
Nodes (4): CompileTimeLengthIterator, core::iter::Rev<I>, Iter, Iter<I, N>

### Community 217 - "RustPrograms/examples/test_recursion/main.rs + RustPrograms/examples/test_sregint/main.rs"
Cohesion: 0.22
Nodes (7): check(), fib(), main(), main(), main(), black_box(), __black_box()

### Community 219 - "scale:Local/BLAS.cpp"
Cohesion: 0.55
Nodes (8): Gaussian_Elimination(), matrix_mult_CC(), matrix_mult_CS(), matrix_mult_SC(), pop_cint_matrix(), pop_sint_matrix(), push_cint_matrix(), push_sint_matrix()

### Community 220 - "scale:LSSS/Schur_Matrices.h"
Cohesion: 0.22
Nodes (3): Schur_Matrices, iSchur, Schur

### Community 221 - "scale:Tools/ezOptionParser.h + scale:Processor/Instruction.h"
Cohesion: 0.18
Nodes (8): SecrecyType, CLEAR, MAX_SECRECY_TYPE, SECRET, ezOptionValidator, id, insensitive, quiet

### Community 222 - "scale:Tools/ezOptionParser.h"
Cohesion: 0.18
Nodes (11): OP, GE, GELE, GELT, GT, GTLE, GTLT, IN (+3 more)

### Community 223 - "compiler:NotUsed.py"
Cohesion: 0.31
Nodes (8): KMul(), KMulC(), KOR(), KORC(), KORL(), PreMulC(), PreOR(), PreORC()

### Community 224 - "scale:GC/Base_Circuits.h"
Cohesion: 0.20
Nodes (10): Circ_Type, Adder64, Divide64, LSSS_to_GC, Mult2_64, Mult64, Neg64, Number_Circuits (+2 more)

### Community 227 - "scale:Processor/Processor.h"
Cohesion: 0.20
Nodes (10): TempVars, aa, aa2, aBV, ansp, rrp, Sansp, tmpp (+2 more)

### Community 230 - "compiler:graph.py"
Cohesion: 0.39
Nodes (6): dag_shortest_paths(), GraphError, longest_paths(), reverse_dag_shortest_paths(), single_source_longest_paths(), topological_sort()

### Community 233 - "WebAssembly/scale/scale:lib.rs"
Cohesion: 0.25
Nodes (3): LoadFromMem, Option<T>, StoreInMem

### Community 234 - "Programs/test_graph/graph_plain.py"
Cohesion: 0.42
Nodes (8): dijkstra_optimized(), exchange_row_matrix(), exchange_vector(), ineq(), matrix_permutation(), obtain_random_factor(), ternary_operator(), vector_permutation()

### Community 235 - "scale:Offline/offline_data.h"
Cohesion: 0.22
Nodes (3): IO_data, ios, opened_ios

### Community 236 - "Assembler/documentation_parser/scale:lib.rs"
Cohesion: 0.25
Nodes (7): Flags, Barrier, MemRead, MemWrite, Terminator, Thread0Only, Vectorizable

### Community 237 - "scale:Input_Output/Reg_int_DTO.h + scale:Input_Output/Input_Output_DB.h"
Cohesion: 0.32
Nodes (3): Reg_int_DTO, id, value

### Community 238 - "Assembler/scale:lexer/printer.rs"
Cohesion: 0.38
Nodes (3): Const, LexicalDisplay<'a>, Operand

### Community 239 - "RustPrograms/examples/test_sfix_lib/main.rs"
Cohesion: 0.52
Nodes (3): main(), test_approx(), test_ratio()

### Community 240 - "scale:GC/Circuit.h"
Cohesion: 0.29
Nodes (7): GateType, AND, EQ, EQW, INV, MAND, XOR

### Community 241 - "scale:Mod2Engine/Dabit.cpp"
Cohesion: 0.29
Nodes (4): Dabit<aBit>, Dabit<SBit>::get_bp(), Dabit<SBit>::set_bp(), Dabit<Share2>

### Community 249 - "Scripts/run-common.sh + Scripts/run-online.sh"
Cohesion: 0.40
Nodes (4): players, run_player(), run-common.sh script, run-online.sh script

### Community 250 - "scale:Input_Output/GFP_DTO.h"
Cohesion: 0.40
Nodes (3): GFP_DTO, id, value

### Community 251 - "scale:Online/Machine.h"
Cohesion: 0.33
Nodes (6): online_thread_info, arg, finished, pc, prognum, ready

### Community 255 - "compile-new.sh + compile.sh"
Cohesion: 0.40
Nodes (3): PYTHONPATH, compile-new.sh script, compile.sh script

### Community 257 - "Scripts/run-online-interactive-with-answers.sh"
Cohesion: 0.60
Nodes (4): get_answers_for(), join_array(), players, run-online-interactive-with-answers.sh script

### Community 264 - "Scripts/compile-scasm.sh"
Cohesion: 0.67
Nodes (3): PYTHONPATH, run_test(), compile-scasm.sh script

### Community 265 - "Scripts/test.sh"
Cohesion: 0.67
Nodes (3): PYTHONPATH, run_test(), test.sh script

### Community 266 - "Scripts/test_32.sh"
Cohesion: 0.67
Nodes (3): PYTHONPATH, run_test(), test_32.sh script

### Community 267 - "Scripts/test-n-10.sh"
Cohesion: 0.67
Nodes (3): PYTHONPATH, run_test(), test-n-10.sh script

### Community 268 - "scale:Offline/offline_phases.cpp"
Cohesion: 0.50
Nodes (4): ODtype, Bits, Squares, Triples

### Community 281 - "WebAssembly/scale_std/scale:bit_protocols.rs"
Cohesion: 0.67
Nodes (3): TwoPower<N>, .RESULT, .RESULT_N_NEG_ONE

## Knowledge Gaps
- **907 isolated node(s):** `SCCACHE_DIR`, `SCCACHE_DIR`, `Vectorizable`, `Barrier`, `Thread0Only` (+902 more)
  These have ≤1 connection - possible missing edges. (Counts symbols only; 3143 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **94 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `gfp` connect `scale:LSSS/Share.h + scale:Processor/Processor.h` to `scale:OT/COPE.h + scale:OT/COPE.cpp`, `KeyGen/KeyGenM.h + scale:Math/bigint.h`, `scale:Processor/Processor.h + scale:Exceptions/Exceptions.h`, `scale:LSSS/Open_Protocol.h + scale:LSSS/Open_Protocol.cpp`, `scale:LSSS/Open_Protocol2.h + KeyGen/MASCOTTriples.h`, `scale:Math/Matrix.cpp + scale:LSSS/Schur_Matrices.cpp`, `scale:Offline/FakePrep.h + scale:Offline/FakePrep.cpp`, `scale:Offline/XOR_Machine.h + scale:Offline/XOR_Machine.cpp`, `scale:Input_Output/Input_Output_Base.h + scale:Input_Output/Input_Output_Base.cpp`, `scale:FHE/FHE_Keys.h + scale:FHE/FHE_Params.h`, `scale:Processor/Processor_IO.h + scale:Processor/Processor_IO.cpp`, `scale:System/Player.h + scale:Tools/buffer.h`, `scale:Utils/DTO_Format_Utils.h + scale:Input_Output/GFP_DTO.h`, `scale:Input_Output/Input_Output_Simple.h + scale:Input_Output/Input_Output_Simple.cpp`, `scale:Offline/FHE_Factory.h + scale:FHE/ZKPoK.h`, `scale:Input_Output/Input_Output_Test.h + scale:Input_Output/Input_Output_Test.cpp`, `scale:System/RunTime.cpp`, `scale:Offline/DABitGenerator.cpp + scale:Offline/XOR_Machine.cpp`, `scale:Input_Output/Input_Output_C.h + scale:Input_Output/Input_Output_C.cpp`, `scale:Processor/Processor.cpp + scale:Processor/Processor.h`, `scale:Local/Float.cpp + scale:LSSS/PRSS.h`, `scale:Math/bigint.h + scale:Tools/int.h`, `scale:Online/Machine.cpp`, `scale:Offline/offline_Maurer.cpp + scale:Offline/offline_Reduced.cpp`, `scale:Online/Machine.h + scale:Online/Machine.cpp`, `scale:LSSS/ShareData.h + scale:System/Init.h`, `scale:FHE/Plaintext.h + scale:FHE/Plaintext.cpp`, `scale:Input_Output/Input_Output_FS.h + scale:Exceptions/Exceptions.h`, `scale:Local/BLAS.cpp`, `scale:OT/BitVector.h + scale:OT/BitMatrix.h`, `scale:Processor/Processor.h`, `scale:Offline/offline_data.h`, `KeyGen/MASCOTTriples.h`, `scale:Input_Output/Input_Output_DB.h + scale:Input_Output/Input_Output_DB.cpp`?**
  _High betweenness centrality (0.068) - this node is a cross-community bridge._
- **Are the 50 inferred relationships involving `sint` (e.g. with `B2U()` and `BitDec()`) actually correct?**
  _`sint` has 50 INFERRED edges - model-reasoned connections that need verification._
- **What connects `SCCACHE_DIR`, `SCCACHE_DIR`, `Vectorizable` to the rest of the system?**
  _907 weakly-connected nodes found - possible missing edges._
- **Should `compiler:instructions.py + compiler:types.py` be split into smaller, more focused modules?**
  _Cohesion score 0.00905982905982906 - nodes in this community are weakly interconnected._
- **Why does `Compiler` connect `Assembler/scale:asm/statement.rs + Assembler/scale:transforms.rs` to `WebAssembly/scale:lib.rs`, `Assembler/scale:transforms/validate.rs + WebAssembly/scale:extern_call.rs`, `Assembler/scale:asm/graphviz.rs + Assembler/scale:bin/scale_repo_helper.rs`, `Assembler/scale:cranelift.rs`, `Assembler/scale:errors.rs + Assembler/scale:span.rs`, `Assembler/scale:compiler.rs + Assembler/scale:bin/cranelift-ir.rs`, `Assembler/scale:lexer.rs + Assembler/scale:span.rs`, `Assembler/scale:asm.rs + Assembler/scale:visitor.rs`, `Assembler/scale:lexer.rs + Assembler/scale:asm/instructions.rs`, `Assembler/scale:main.rs + Assembler/scale:asm/statement.rs`?**
  _High betweenness centrality (0.061) - this node is a cross-community bridge._
- **Are the 10 inferred relationships involving `Compiler` (e.g. with `Write` and `.display()`) actually correct?**
  _`Compiler` has 10 INFERRED edges - model-reasoned connections that need verification._
- **Should `compiler:AdvInteger.py + compiler:instructions.py` be split into smaller, more focused modules?**
  _Cohesion score 0.028307464892830748 - nodes in this community are weakly interconnected._
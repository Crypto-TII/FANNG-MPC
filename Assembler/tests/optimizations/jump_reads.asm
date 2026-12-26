# a conditional jump reads its register: the result must stay in r0 and r3, the jumps need it there
ldmint r0, 5
movint r1, r0
stmint r1, 6
jmpne r0, 0, 1
print_int r1
# the jump that reads r3 is in a later block than the mov
ldmint r3, 7
movint r4, r3
stmint r4, 8
jmpeq r1, 3, 2
print_int r4
jmpeq r3, 0, 1
print_int r1
# nothing else reads r5: its result can go to r6 directly
ldmint r5, 9
movint r6, r5
stmint r6, 10
jmpne r6, 0, 1
print_int r6

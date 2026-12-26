# a copy keeps its value when its source is written again
ldint r0, 1
movint r1, r0
ldint r0, 2
print_int r1
ldmint r2, 5
movint r3, r2
print_int r2
ldmint r2, 6
print_int r3
# a loop writes s0 once, and copies it only in the first round: s1 must not follow s0
ldint r4, 0
ldmint r5, 7
ldmsi s0, r5
jmpne r4, 0, 1
movs s1, s0
stmsi s1, r5
stmint r5, 8
addint r6, r4, r0
movint r4, r6
jmpne r4, 3, -9
# the same, but the loop also reads s2 itself
ldint r7, 0
ldmint r8, 7
ldmsi s2, r8
jmpne r7, 0, 1
movs s3, s2
stmsi s3, r8
stms s2, 9
addint r9, r7, r0
movint r7, r9
jmpne r7, 3, -9
# the source of the first conversion is not the one that the second conversion reads
convsintsreg sr1, s2
stmsint sr1, 10
convsintsreg sr2, s2
convsintsreg sr2, s3
convsregsint s4, sr2
stms s4, 11
# this source is not written again: its copy can go
ldms s5, 12
movs s6, s5
adds s7, s6, s6
stms s7, 13

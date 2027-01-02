# instructions that use one element of a vector, or the whole vector after a jump
ldint r0, 1
vldms 3, s0, 5
movs s9, s1
stms s9, 100
vldms 3, s10, 8
vmovs 3, s20, s10
stms s10, 101
stms s21, 102
# nothing reads sr1: the first instruction of the program must stay
convsintsreg sr1, s2
vldms 4, s30, 11
jmpne r0, 0, 1
print_int r0
ldms s40, 20
vstms 4, s30, 110
stms s40, 21
jmpne r0, 0, 1
print_int r0
stms s30, 120
stms s31, 121

# sums and sumc read n registers in a row: all of their writes must stay, and the n registers must stay in a row
ldint r0, 1
ldms s1, 5
ldms s0, 4
ldms s2, 6
startopen 1, s1
stopopen 1, c10
ldi c11, 7
sums s5, s0, 3
stms s5, 7
sumc c12, c10, 2
stmc c12, 8
jmpne r0, 0, 1
print_int r0
# the inputs come from another block
sums s6, s0, 3
stms s6, 9
# a sum of no registers still names the first one
ldi c21, 3
sumc c20, c21, 0
stmc c20, 10

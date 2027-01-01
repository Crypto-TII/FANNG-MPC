# The address of the load is known after the opening. The store may write to the same address, so it
# must wait for the load, although its own value is there from the start.
ldms s0, 2
ldi c5, 7
ldms s1, 3
startopen 1, s0
stopopen 1, c0
convmodp r0, c0, 64
ldmci c3, r0
stmc c5, 10
adds s2, s1, s1
startopen 1, s2
stopopen 1, c1
addc c6, c1, c3
print_reg c6

# A pop moves the stack pointer also if nothing reads its result: r4 must be 1, not 3
ldint r0, 1
pushint r0
ldint r1, 3
pushint r1
popint r2
popint r4
print_int r4
# A result that nothing reads must not land in a register that is still in use
ldint r5, 8
ldsint sr0, 4
pushsint sr0
popsint sr1
print_int r5

ldms s0, 2
ldms s1, 3
startopen 1, s0
startopen 1, s1
stopopen 1, c1
stopopen 1, c0
print_reg c0
print_reg c1

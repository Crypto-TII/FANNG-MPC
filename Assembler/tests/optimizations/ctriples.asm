# The first two are merged
loadct 777777, 2
ctriple 3, s0, s1, s2
adds s20, s0, s1
ctriple 3, s3, s4, s5
# These triples are not loaded before this point
loadct 777778, 2
ctriple 3, s6, s7, s8
# Another size
ctriple 2, s9, s10
ctriple 3, s11, s12, s13
# This one takes a triple, too
ct_dyn 4, 777778, s14, s15, s16
ctriple 3, s17, s18, s19
startopen 7, s20, s3, s6, s9, s11, s14, s17
stopopen 7, c0, c1, c2, c3, c4, c5, c6
print_reg c0
print_reg c1
print_reg c2
print_reg c3
print_reg c4
print_reg c5
print_reg c6

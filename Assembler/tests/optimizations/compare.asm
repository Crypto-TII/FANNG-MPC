# a jump on 1 - (r1 == 5) can compare r1 itself (r4 is written twice, or -O3 changes the order)
ldmint r1, 5
ldint r4, 1
ldint r2, 5
eqint r3, r1, r2
ldint r4, 1
subint r5, r4, r3
jmpne r5, 0, 1
print_char 65
# not if r11 is written again before the jump
ldmint r11, 6
ldint r12, 5
eqint r13, r11, r12
ldint r11, 1
subint r15, r11, r13
jmpne r15, 0, 1
print_char 66
ldmint r21, 7
ldint r22, 5
eqint r23, r21, r22
ldint r24, 1
subint r21, r24, r23
jmpne r21, 0, 1
print_char 67
ldmint r31, 8
ldint r32, 5
eqint r31, r31, r32
ldint r34, 1
subint r35, r34, r31
jmpne r35, 0, 1
print_char 68
# not if the constant 1 takes the place of the result: r45 is 1 - 1
ldmint r41, 9
ldint r42, 5
eqint r43, r41, r42
ldint r43, 1
subint r45, r43, r43
jmpne r45, 0, 1
print_char 69

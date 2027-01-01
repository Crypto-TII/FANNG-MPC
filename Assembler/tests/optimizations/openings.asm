# The opening of s1 waits for c0, the opening of s3 does not. One must end before the other starts.
ldms s0, 2
startopen 1, s0
stopopen 1, c0
addm s1, s0, c0
print_char 65
ldms s2, 3
ldms s3, 4
startopen 1, s1
stopopen 1, c1
startopen 1, s3
stopopen 1, c2
stmc c1, 10
stmc c2, 11

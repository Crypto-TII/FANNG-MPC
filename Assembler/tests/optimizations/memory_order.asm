# Two stores to address 10. The second waits for the merged opening of s2 and s3, and c1 comes from
# two openings before the print. The address must still get c1 first and then c2.
ldms s0, 2
startopen 1, s0
stopopen 1, c0
addm s1, s0, c0
startopen 1, s1
stopopen 1, c1
print_char 65
stmc c1, 10
ldsi s2, 5
startopen 1, s2
stopopen 1, c2
ldsi s3, 6
startopen 1, s3
stopopen 1, c3
stmc c2, 10
stmc c3, 11

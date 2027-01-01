# evaldpf writes count registers in a row for each element of the vector, and sums reads them: none may get lost or move.
# A handle is read again after another maskdpf, so it keeps its own register
ldms s0, 5
maskdpf s1, s2, r0, s0, 2, 1
startopen 1, s1
stopopen 1, c0
convmodp r1, c0, 64
ldint r2, 0
evaldpf s10, r0, 0, r1, r2, 4
sums s20, s10, 4
stms s20, 7
maskdpf s3, s4, r5, s0, 2, 1
startopen 1, s3
stopopen 1, c1
convmodp r6, c1, 64
evaldpf s30, r0, 0, r1, r2, 1
evaldpf s31, r5, 0, r6, r2, 1
adds s32, s30, s31
stms s32, 8
# in a vector of two, each element has its own handle: 2 * 2 results
vldms 2, s40, 20
vmaskdpf 2, s42, s44, r10, s40, 3, 1
startopen 2, s42, s43
stopopen 2, c10, c11
vconvmodp 2, r12, c10, 64
vldint 2, r14, 1
vevaldpf 2, s50, r10, 0, r12, r14, 2
sums s60, s50, 4
stms s60, 9

# Loading Preprocessed Materials from a DB.

> **Is this the page you need?** There are two ways to make material before it is used.
>
> | | [Offline and online runs](offline-online.md) | Instructions in your program (this page) |
> |---|---|---|
> | Who decides what is stored | The options of the offline run | You, in the code of your program |
> | For | Any program, without changes. **Start here** | Full control over each triple, and matrix triples |
> | Stored | Encrypted, in MySQL or in files. Each item is used once | In MySQL, **not encrypted**. Protect the database like `Data/` |
> | Works with `-mode online` | Yes | Only matrix triples (`LOADCT`) and garbled circuits (`LOADGC`). Refused: `OTRIPLE`, `LOADTRIPLE`, `OSRAND`, `LOADSRAND`, `ODABIT`, `LOADDABIT`, `OGC` |

Introducing our efficient Preprocessing Material Loading feature! 

This capability allows you to efficiently pre-compute and store sensitive data in your designated database. By loading specific materials into RAM selectively, you'll experience remarkable performance gains that optimize your computing resources. 

Our feature currently supports preprocessing the following materials:
 
* Beaver Triples
* Matrix Triples
* Bounded Randomness
* DABIT Tuples

Moreover, we continuously expand our collection of functions, seamlessly aligning with the preprocessing paradigm to offload resource-intensive tasks. 

**Several online threads.** Beaver triples, matrix triples, bounded randomness, DABIT tuples and garbled circuits are split between the online threads. With `T` threads, each thread owns a fixed part of the rows of each kind (a `CHANNEL` of the `share` table, a circuit number, the DABIT tuples), so no two threads use the same row, and thread `t` uses the same rows on every player. The parts are consecutive, in the order of the row ids, and differ by at most one element: if `T` does not divide the number of elements, the first threads get one more. Keep in mind:

* All players must hold the same rows in the same order. The players compare their row counts before the split, and the run stops if they differ.
* A thread can use at most its own part. A program that loads everything from one thread while other threads exist gets only `1/T` of the material, and a thread that asks for more stops with `Requested ... but ... available ... in this thread's part`, even if other threads have rows left. Store at least `T` times what the thread with the largest need loads.
* The split is made when a process first loads rows of a kind. Rows added later are not used in that run.

**The same batch on every player.** Nothing in the `share` table names a batch: row ids and dates differ between players that hold the same triples. So each `LOADTRIPLE`, `LOADCT` and `LOADSRAND` checks the shares themselves before any of them is used. The players open one combination of the rows they just read, hidden by the first value of a triple from the offline phase. If a player holds other rows, the same rows in another order, or shares made with another MAC key, the run stops with `the players loaded different rows of stored shares ...`. The check takes one triple of the offline phase per load (on sets with several MAC keys one for each key). `LOADSRAND` first does the same with [uniform test values](bounded-randomness-loading.md), so it takes twice as many on full threshold sets. It says nothing about the triples being right, that is, about `C = A * B`. DABIT tuples and garbled circuits do not have this check.

## __Beaver Triples__
A Beaver triple is a set of three values: two random values, `a` and `b`, and their product `c = ab`. Now, generating this triple can be pretty pricey in MPC. But here's the cool part - these triples don't care about your input; they're independent! So we can preprocess them and store their secret-shares in each party's private DB. Smart, right?

Now, when the computation kicks off, we can load the required number of these triples into our RAM and use the Beavers randomization technique to multiply any two values `x` and `y`. It works by first publicly opening `x-a` and `y-b`, which are the differences between the values and the random values. Then, it computes `xy = (x-a)(y-b) + (x-a)b + (y-b)a + c`. 

But wait, we've introduced two new instructions, and we've adapted an oldie to handle the generation of these triples: `OTRIPLE`, `LOADTRIPLE`, and `TRIPLE`. 

You can learn more about our feature to load Beaver triples [here](beaver-triple-loading.md).

## __Matrix Triples__
Matrix triples extend the concept of Beaver triples to matrices. Like Beaver triples, a matrix triple comprises two random matrices, `A` and `B`, and their product `C = AB`. These triples, independent of input data, are preprocessed and stored in private databases. During computation, they're loaded into RAM for efficient matrix multiplication using the Beavers randomization technique: `(X-A)(Y-B) + (X-A)B + (Y-B)A + C`. 

But hold on, we've got three new instructions to generate these matrix triples: `LOADCT`, `CT_DYN`, and `CTRIPLE`. 

Learn more about loading matrix triples [here](matrix-triple-loading.md).

## __Bounded Randomness__
Shared-randomness is a key element in MPC, forming the basis for various protocols. However, generating it can be quite expensive. To tackle this, we can create the shared-randomness beforehand, even before the actual computation starts, among the involved parties. This way, we streamline the MPC process and make computations more efficient and secure. Moreover, in many applications, it is essential for the random values to satisfy certain bounds, depending on the specific context and use case. 

Specifically, given a limit `bound` and the required number of instances `total`, these three instructions—`OSRAND`, `LOADSRAND`, and `SRAND`—help us generate secret-shares of `total` random values less than `2^bound`. We store them in the database and load them into memory when needed during the protocol execution. This approach not only streamlines the MPC process but also ensures that the shared-randomness meets the necessary constraints, making our computations more robust and secure.

You can learn more about our feature to load bounded randomness [here](bounded-randomness-loading.md)

## __DABIT Tuples__ 
So, you may wonder what is a DABIT Tuple, the answer is simple: is a couple of random bits, that are the same, but live in different domains. To be more precise, let us call them `bp` and `b2`. Why?, Well because `bp` lives in modulo `p`, being a large prime, whereas `b2` lives in modulo`2`.  We can generate these using the factory that was already there in `SCALE-MAMBA`. The good news continues, there is no reason why we could not generate them before hand, and store them! 

That is exactly what we achieve here, given that `DABITs` are used everywhere, from comparisons to conversions. To achieve this, and following the results above, we have now included 2 new instructions `ODABIT` and `LOADDABIT`. We also extensively modified the `DABIT` instruction. All of this whilst respecting the template structure that was already present in `SCALE-MAMBA`, and integrating it to the `GC` way of persisting information. 

You can learn more about our feature to load DABITs [here](dabit-tuple-loading.md).
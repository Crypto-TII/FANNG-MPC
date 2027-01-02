# Design of the offline and online runs

How stored material works inside, and why. To use the two modes, read [offline-online.md](offline-online.md).

**Both modes are experimental. Do not call them secure yet.** Question 1 of [section 7](#7-questions-for-the-reviewer) is open: there is no written argument that garbled circuits may be opened before the inputs are known, with one `Delta` for all circuits. It concerns the sets with OT. The design also still needs a line-by-line review by a second person, sections 3 to 7 above all.

## 1. What is stored, who takes it, and what checked it
| Material | Taken by | Check before it is stored |
|---|---|---|
| Triples | products of `sint` (`TRIPLE`), daBit conversions | sacrifice, then the MAC or hash check of all opened values |
| Squares | `SQUARE` | the same |
| Bits | `BIT`, comparisons, truncations | the same |
| Input masks | private input and output | Shamir and Replicated: the shares agree. Full threshold: zero-knowledge proofs |
| daBits | changes between `sint` and `sbit` or `sregint` | the check of the daBit generator |
| Shared random bits (OT) | `RANDSINT`, `RANDSBIT` | the consistency check of the OT extension |
| AND triples (OT) | ANDs of secret bits | the check of the AND triples |
| Mod-2 triples (no OT) | ANDs of secret bits, circuits | the check of the mod-2 engine |
| Garbled circuits (OT) | `GC`, `LOADGC` with `EGC`, `sregint` arithmetic, `sint` to `sregint` | all players opened the same tables |
| Shuffles | `PRIVATE_PERM` without players | b² - b = 0 for every control bit b, and the MAC or hash check of all opened values |
| Matrix triples | `CTRIPLE` after `LOADCT` | none by the players: they trust the dealers |

The store takes the output of the same code that `-mode all` uses. The checks are the same too.

**What an online run trusts.** The offline run checked that the items are correct. The online run does not repeat that. Its own checks find a share that was changed since, not an item that was made wrong.

## 2. A batch
One offline run makes one batch. Its header holds:
- the format version
- a random batch id, made by all players together
- the number of players and threads
- whether it is mock material
- a hash of `Data/SharingData.txt`

Next to the header is a **tag**: HMAC-SHA256 over the header, the player number, its shares of the MAC keys and its choice bits, and a second HMAC over the first and the hash of the encrypted MAC keys in `Data/MacBinding-<i>`. The key of the HMAC is 32 random bytes in `Data/MaterialKey-<i>.key`. So a batch made under other keys is refused, and a reader of the storage learns nothing about the keys from the tag.

Items are in blocks of at most 1,024 items, or 4 MB of garbled circuits. A block has a type, a part (the owner of an input mask, or the number of a circuit), a thread and a number. An input mask of the owner holds the share and the clear value in one record.

Every block is encrypted with AES-256-GCM. Its key is made from `Data/MaterialKey-<i>.key` and the batch id, with HMAC-SHA256, and is never stored. The batch, the player, the type, the part, the thread, the number of the block and the number of items are authenticated too. So a block that was changed, or moved to another place or another batch, is refused.

## 3. The rules, and what each one stops
| Rule | Attack or fault |
|---|---|
| A block is erased, on disk too, before its items are used | After a crash an item comes back and is used twice. A mask or triple that is used twice reveals a private value |
| A batch is "in use" from the start of a run. Only a run that ends with all checks passed makes it "ready" again | A cheater forces a failed check, learns the MAC key from it, and drops the connection so that it looks like a crash. The next run on this material could be forged |
| The same for the MAC keys and the choice bits, for every batch made with them. Also for `-mode all` | The same attack, with another batch or in the normal mode |
| Tags of the keys of failed runs are kept for ever | The old keys are put back later |
| One run at a time per player on such keys (a file lock) | A second run starts before the first one fails |
| All players must have the same mode, threads, amounts, header, program, option `-memory` and number of blocks left. They compare this first, with a checked broadcast and a time limit | Players use different items at the same place, or wait for ever |
| Both modes need a build with every test switch at 0 and without `-DDETERMINISTIC`. Mock material needs `-mock-material` | Zeros, public values or fixed seeds instead of secret ones, without a word |
| An online run starts no thread that makes material | Material is made during the online run and nobody notices |

## 4. Keys and choice bits
`Delta`, the key of the shared bits, is made of the choice bits. An offline run gets it from the OT set-up and an online run from `Data/choicebits-P<i>`, with the same function. At the end of the offline run each player compares the two.

A stored garbled circuit holds both labels of every wire, and their difference is `Delta`. So whoever reads a player's circuits has its choice bits.

## 5. With matrix triples from the converter
The dealers choose the MAC key, because their triples are made under it. The order is: triples and key shares from the converter, install the key, offline run, online run. A new dealer key means a new batch. The triples are deleted from the `share` table, in one transaction, before they are used.

## 6. What remains possible
- **A dishonest player** can stop a run. That costs the batch and the keys. By reading the code we found no way to make an honest player use an item twice.
- **A reader of one player's storage** sees the headers, and the kinds and amounts of material. The blocks are encrypted, also in an old backup or a database log.
- **With `Data/MaterialKey-<i>.key` as well**, a reader opens every block it has a copy of, also those that were erased. It then has the shares of that player, its choice bits if there are circuits, and **the clear values of its own input masks**. With what this player sent to the others online, these give its private inputs and private outputs. A reader of the storages and key files of enough players has all the secrets.
- **Someone who can change a storage** cannot change, swap or replace a block: the run stops, which costs the batch and the keys. It can delete blocks, which stops a run too.
- **An old copy of a storage** that is put back, whole or in part, breaks "used once". The encryption does not help, because the old blocks are real ones, and the program cannot be sure to see it. So whoever can copy a storage and write to it is not covered.
- **Not encrypted:** what is not in a batch. These are the matrix triples in the `share` table and what `OTRIPLE`, `OSRAND`, `ODABIT` and `OGC` store.
- **Erased data** can stay on SSDs, in snapshots and in database logs.

## 7. Questions for the reviewer
1. **Open.** Garbled tables are opened offline, long before the inputs are known, and all circuits of all batches share one `Delta`. Does a security proof cover that? We have no written argument and no reference. Until there is one, both modes stay experimental.
2. Does a circuit evaluation that is stopped reveal more than one bit about the inputs?
3. Is `Delta` safe to keep for many batches?
4. Is "a clean end, or new keys" enough, or is there another way to learn a key?
5. **Open.** Sets with full threshold keep their FHE key when a run fails: `Scripts/install-mac-key.py` makes a new MAC key only. Every decryption share gets 80 bits of fresh noise, but we have no proof against a player who makes many runs fail on purpose. Should a new MAC key come with a new FHE key? Until this is answered, make both new with `Setup.x` if you suspect a dishonest player.

## 8. Size and time
Measured with set 18 (two players, full threshold), one thread, storage in files, one run per row:

| Circuit 66001, one per ReLU | Size per player | Whole offline run |
|---|---|---|
| 1 | 480 KB | 10 s |
| 100 | 48 MB | 11 s |
| 1,000 | 480 MB | 136 s |

For one prediction, computed from the layer sizes with one circuit per ReLU:

| Network | ReLUs | Circuits per player |
|---|---|---|
| LeNet | 6,508 | 3.1 GB |
| Pruned ResNet, convolution layers | 196,608 | 94 GB |

So today this is practical for small networks. A circuit that holds only what the evaluation needs would take about 60 KB (computed, not built).

## 9. Limits and future work
- **MAC keys after a failed check.** After a run that did not end cleanly, `Player.x` refuses the old MAC keys and choice bits in every mode. The memory file and batches made with them are refused too. Rows of the table `share` carry no such mark: delete them by hand.
- **The same machine.** The time of an addition on shares depends a little on the value, as in SCALE-MAMBA. An attacker who runs code on a player's machine is not covered.

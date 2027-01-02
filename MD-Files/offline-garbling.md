# FANNG-MPC Offline Garbling

## Introduction
Garbling offline is a new functionality for FANNG-MPC that allows garbling several circuits during the offline phase
of an MPC Protocol to reduce the computation time of a circuit during the online phase. 

The circuits are garbled and then persisted, so they can be later loaded into memory and finally evaluated.
For now, the circuits can be persisted using in **MySQL databases** or the **file system**.

## How it works
Three new MAMBA instructions have been added to the FANNG-MPC framework: OGC, LOADGC and EGC.
These instructions work on sets with OT: 4, 5, 13 to 21 (18 to 21 are full threshold) and 25 in [Auto-Test-Data](../Auto-Test-Data). The tests run them on full threshold sets and on set 4.

### OGC
This instruction is in charge of garbling and persisting the circuits for each player. 
It receives two arguments: 
- **Circuit number**. More information about circuits and each of their identification numbers could be found [here](../src/GC/Base_Circuits.cpp)
- **Number of times** the circuit will be garbled

For example:
```
less_eq_circuit=66001
number_of_circuits=2
OGC(less_eq_circuit, number_of_circuits)
```

It will persist the garbled circuit depending on the selected storage type. 

- For MySQL databases all the garbled circuits will be stored in the database specified in the storage config file, 
notice that the database system should be already set up. 

- For filesystem there is one file per circuit number and player, `Garbled-Circuits-Storage-<circuit number>-P<player number>`,
in the `File_system_storage_directory` of the [storage config file](storage-config-file.md). Each line holds one garbled circuit.

A code example can be found [here](../Programs/test_OGC_LOADGC_EGC/test_OGC_LOADGC_EGC.mpc). 


### LOADGC
This instruction is an intermediate operation between ```OGC``` and ```EGC```. It receives two arguments: the circuit number and the number of circuits to be loaded into memory.

It will read the garbled circuits from the selected storage system and store then in memory, so they can later be consumed by the EGC instruction. With [`-mode online`](offline-online.md) it takes them from the batch instead.

A code example can be found [here](../Programs/test_OGC_LOADGC_EGC_float/test_OGC_LOADGC_EGC_float.mpc)

### EGC
This instruction evaluates a garbled circuit. It receives one argument: the circuit number. It will only evaluate one circuit at a time. 

Each circuit number has its own queue: `EGC n` evaluates the first garbled circuit of number `n` that was loaded with ```LOADGC```. Circuits of other numbers stay loaded.

**Make sure to load as many circuits as you need, otherwise an exception will be thrown.**

A code example can be found [here](../Programs/test_OGC_LOADGC_EGC_float/test_OGC_LOADGC_EGC_float.mpc)

### Automated Circuit Creation
We have incorporated an automated mechanism to invoke ```OGC```. It can be parametrized directly on the.mpc file [here](../Programs/test_gc_gen/test_gc_gen.mpc). 

As an alternative, the user can invoke an interactive Script to avoid the direct manipulation of the  ```.mpc``` file, it can be invoked via ```./Scripts/gc-gen.sh```. The user has to follow the instructions provided by the Script together with the inputs it requests. The script can be found [here](../Scripts/gc-gen.sh). 

## Choicebits files
In order to evaluate a circuit that has been garbled in a different program execution, an additional config file per player in the /Data directory is required as well: `choicebits-P$playernumber`.

These files can be found in the pre-configured folders for setups with OT in [Auto-Test-Data](../Auto-Test-Data) (subdirectories 18 to 21 and 25). Bits without stored base OTs, as in these folders, are replaced in the first run.
They are also generated when running `Setup.x`, only for full-threshold set-ups as well.

If your choicebits files are empty, new choicebits will be generated and persisted in the files once you run any mpc program.
A file that is not empty starts with 128 bits, each 0 or 1. Otherwise the program stops. After them come the seeds of the base OTs, which the first run adds. Do not edit the file.

### Why?
The choicebits generated in [aBitFactory](../src/OT/aBitFactory.cpp)'s initialization method need to be the same for both the garbling and the evaluation process.
If garbling process wants to be executed in a separated program from its evaluation, the choicebits used for garbling the circuit have to be persisted.

The choicebits are secret. They are also stored next to each circuit and daBit, to find the ones that fit. So protect the storage (database or files) of a player like its `/Data` directory.
* **
### Testing Mode
We know how painful and time consuming can be to produce Garbled Circuits for testing. Just take a look at the experimentation in [Trhough the Looking Glass](https://eprint.iacr.org/2022/202). For that reason, we have incorporated a series of system parameters in [config.h](../src/config.h) that allow us to keep reusing (a) Circuit(s). Note that if you change the system parameters, you will need to recompile `FANNG-MPC`. The parameters are the following:

#### `ignore_share_db_count:`
When activated `(set to 1)`, it does not transition the status of the circuits extracted from the DB to `used`. This basically means that you will be reusing the circuits every time you invoke `LOADGC`. With the parameter at 0, the `read` method of [Garbled_Circuit_Storage.cpp](../src/GC/Garbled_Circuit_Storage.cpp) locks the `garbled_circuit` table (`LOCK TABLES ... WRITE`), selects the circuits, marks them `used`, then unlocks. You can edit the pramater by directly changing it in the [config.h](../src/config.h) as follows:

```cpp
    #define ignore_share_db_count 1  //change this to 0 to deactivate
```
#### `reuse_circuit_zero:`
Similarly, We have added a system parameter called `reuse_circuit_zero` to the [config.h](../src/config.h) file for testing the `EGC` instruction. When this parameter is activated `(set to 1)`, the system only uses the first loaded circuit of the asked number. In case none is loaded, `FANNG-MPC` will generate and place 1 circuit on the pile to be reused. You can edit it as follows:

```cpp
    #define reuse_circuit_zero 1 //change this to 0 to deactivate
```
* **
# Huge vectors `POpen_Start` and `POpen_Stop` workaround

## Introduction

When we try to open a vector with many elements (the upper limit depends on the configuration but we are using vectors 
of size 100,000 as limit) the execution of scale/mamba never ends.

## Solution
New versions of `POpen_Start` and `POpen_Stop` called `POpen_Start_Batched` and `POpen_Stop_Batched` have been created.
These versions are used when one open has more than 100,000 values, counted over all registers of that open
(a vector of size 60,000 in two registers counts as 120,000). The way they work is by 
creating more connections and splitting the values into batches of size 100,000 before send them though openssl. 
The batch size and maximum number of connections can be configured in [`config.h`](../src/config.h) file.
If there are fewer connections than the number we need, a `Not_enough_ssl_connections_exception` 
exception will be thrown. With the default `config.h` (10 connections, 3 of them reserved, batches of 100,000),
one open can have at most 6 batches, so at most 600,000 values.

It is important to know that the first three connections are reserved to be used by Scale Mamba in the usual way, 
so for this solution, the first used connection will be connection 3.

### Note
When the vector size is less than 100,000 we still use the old version of `POpen_Start` and `POpen_Stop` to maintain 
compatibility and avoid possible unknown bugs related to the workaround.
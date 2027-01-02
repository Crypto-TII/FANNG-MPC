# ReLU, comparisons and truncation
[![forthebadge](https://forthebadge.com/images/badges/as-seen-on-tv.svg)](https://github.com/Crypto-TII/beyond_rabbit)

This page is about `relu_lib`, for ReLU and comparisons on vectors, and about the truncation of vectors.

## Pre-requisites (already included in the FANNG-MPC installation)
* `numpy` 1.16 or above (it is used exclusively to __test__, which in this context means, execute [`test_relu.mpc`](../Programs/test_relu/test_relu.mpc)).

## Installation and Configuration
1. Download and configure `FANNG-MPC`.

2. **That's it.** The comparison modes (class `Mode`) are included in the [`rabbit_lib.py`](../Compiler/rabbit_lib.py):

   * `RABBIT_SLACK`: it receives `sint` and utilizes slack in conjunction with `rabbit` classic. It returns a `sint` containing either 0 or 1.
   * `RABBIT_LIST`: it receives `sint` and utilizes a rejection list in conjunction with `rabbit` classic. It returns a `sint` containing either 0 or 1.
   * `RABBIT_FP`: it receives `sint` and assumes a prime close to a power of 2 in conjunction with `rabbit` classic. The method requires you to define if the approximation is from below or above. It returns a `sint` containing either 0 or 1.
   * `RABBIT_CONV`: it receives `sint` and `2 to the k` domains composed bitwise as proposed by `rabbit`. It returns a `sint` containing either 0 or 1.
   * `RABBIT_LESS_THAN`: it receives `sint` and utilizes a boolean less-than circuit. It returns a `sint` containing either 0 or 1.
   * `DABITS_LTZ` (the default): it receives `sint` and utilizes slack generated via `dabits` for `Catrina and De Hoogh`. It returns a `sint` containing either 0 or 1.

3. You can now run the test file and check all tests are in <span style='color:green'>green.</span> (NOT in <span style='color:red'>red.</span>)

## Special Features:
**Parallel Truncation with ReLU.** We observe that many machine learning functions, such as neural networks, are constructed as a series of multiplication or convolution operations, followed by the application of ReLU. To leverage this structure effectively, we merge a set of sequential truncations with the ReLU operation, leading to enhanced efficiency. To achieve this, we introduced an additional comparison mode in the [`rabbit_lib.py`](../Compiler/rabbit_lib.py):

   * `DABITS_TRUNC_LTZ`: it receives `sint` along with the public number of bits to cut, and uses one mask for both the truncation and the `DABITS_LTZ` comparison. To truncate after `batch` multiplications, cut `batch` times the fractional bits. Only `trunc_LTZ` takes this mode. It returns two `sint` values: one represents the truncated input, and the other is the comparison bit. 
   
   **NOTE:** The facades have been built in a way that allows for the vectorization of inputs. This feature is extremely important when compiling without optimizations, which is a common issue in Machine Learning.

**A program that works:** [`test_relu`](../Programs/test_relu/test_relu.mpc) uses these functions and checks the results. Run it in the test image:
```bash
docker run --rm -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_relu -O3 -l
```

## Truncation of whole vectors
`Compiler/AdvInteger.py` has truncations that work on a vector at once. They compile and run faster than one truncation after the other:

* `TruncPr_parallel(a, k, m, kappa=40)` works as `TruncPr`, but `a` is a vector of `sint`.
* `TruncPr_exp_parallel(a, k, m, exp_r_dprime, exp_r_prime, kappa=40)` is for many calls. You give the vectors for `r_dprime` and `r_prime`, which `TruncPr_parallel` computes again in every call.

To mix a truncation with a ReLU, see `DABITS_TRUNC_LTZ` above.

## Mode of Use:
We included facade methods that can be parametrized with the rabbit mode desired. This is true for simple LTZ tests and for ReLUs:
* `rabbit`: __on [rabbit_lib.py](../Compiler/rabbit_lib.py)__ it receives `sint` inputs (`sregint` for `RABBIT_LESS_THAN`) and a comparison mode. It returns `x <= y`, computed with the specified mode.
* `rabbit_sint`: __on [rabbit_lib.py](../Compiler/rabbit_lib.py)__ it receives `sint` inputs and a comparison mode. It returns `x <= y`, computed with the specified mode.
* `relu`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives a `sint` relu mode input and a gradient mode (optional). It returns the value.
* `relu_sfix`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives a `sfix` relu mode input and a gradient mode (optional). It returns the value.
* `relu_2d`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives either `sint` or `sfix` matrix (2-dimensional vector) input and a gradient mode (optional). It returns one matrix.
* `relu_3d`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives either `sint` or `sfix` matrix (3-dimensional vector) input and a gradient mode (optional). It returns one list of matrices.

* `trunc_LTZ`: __on [rabbit_lib.py](../Compiler/rabbit_lib.py)__ it receives a `sint` input, the public number of bits to cut and a comparison mode. It returns the truncated input along with the comparison result using the specified mode.
* `relu_trunc`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives a `sint` relu mode input, the public number of bits to cut and a gradient mode (optional). It performs ReLU over the truncated input and returns the value.
* `relu_trunc_sfix`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives a `sfix` relu mode input, public parameter `batch` and a gradient mode (optional). It performs ReLU over the batch-truncated input and returns the value.
* `relu_trunc_2d (not vectorized)`:__on [relu_lib.py](../Compiler/relu_lib.py)__ it receives either `sint` or `sfix` matrix (2-dimensional vector) input, public parameter `batch` and a gradient mode (optional). It performs ReLU over the batch-truncated input matrix and returns one matrix. With `Mode.SINT`, `batch` is the number of bits to cut.
* `relu_trunc_3d (not vectorized)`: __on [relu_lib.py](../Compiler/relu_lib.py)__ it receives either `sint` or `sfix` matrix (3-dimensional vector) input, public parameter `batch` and a gradient mode (optional). It performs ReLU over the batch-truncated input matrix and returns one list of matrices. With `Mode.SINT`, `batch` is the number of bits to cut.

With `Gradient.ON`, the functions on single values or vectors return a `relu_response` with the value and the gradient. The 2d and 3d ones return two results: the values and the gradients.

### Special Configurations: 
The library can be configured to use a different `Base Circuit` by default or any `Garbling Online-Offline` mode. It provides 2 global variables for that purpose, namely (with their actual values):
```
DEFAULT_CIRCUIT = Circuit.ONLY_ANDS
DEFAULT_GARBLING = Garbling.ONLINE_GARBLING
```
There are two circuits for comparing 64-bit numbers, made with Yosys: `Circuit.ONLY_ANDS` (number 66001) and `Circuit.ANDS_XORS` (66002), which also has XOR gates. The comparisons follow [Rabbit](https://eprint.iacr.org/2021/119) and [Through the Looking Glass](https://eprint.iacr.org/2022/202).
Depending on the function, you can always override the library default and use a specific configuration when the function is invoked. These kind of configurations are a bit more complicated and are recommended for expert users. You can check [rabbit_lib.py](../Compiler/rabbit_lib.py) for more details. 

If you decide to use a different circuit, you have 2 options:

* **Change the default**. This would affect all executions of the functions above.
* **Parametrize the circuit id**. You can do this by using the Circuit class on the native methods that use circuits, for example:
``` python
a = sint(5)
b = sint(1)
c = dabits_LTZ(a, b, circuit=Circuit.ANDS_XORS)
```
Please be advised you cannot directly parametrize the circuit on the `facade` functions. Hence, we believe this kind of invocations are better left for advance users.

**NOTE:** Finally, you can also parametrize comparison related `facade`'s with an specific `rabbit_lib` mode as follows: 
```python
a = sint(5)
b = sint(1)
c = rabbit_sint(a, b, mode=Mode.RABBIT_LIST)
```
On the other hand, `relu_lib` related `facade`s cannot be parametrized this way. They use `Mode.DABITS_LTZ` by default.

## Background
A __Rabbit through the mirror__ full implementation. We include support for ReLUs. This release includes:

* Basic random sampling using `dabits` in MAMBA. 
* VHDL Circuits and Bristol Fashion Files.
* Constant Round implementations of Rabbit and Catrina comparison protocols from Through the Mirror.  
* A `relu` implementation, and a complementing library.
* Easy to use test files, to verify your installation/configuration is correct.

This is to the best of our knowledge the first implementation of any support for the `dabits` instruction in `mamba.`

Questions: see [who to talk to](../README.md#who-do-i-talk-to).

### Authors: 
* Abdelrahaman ALY
* Victor SUCASAS
* Kashif NAWAZ
* Eugenio SALAZAR
* Ajith SURESH

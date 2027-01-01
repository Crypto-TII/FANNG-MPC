// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

#![warn(clippy::all)]
#![deny(rust_2018_idioms)]
#![allow(clippy::cognitive_complexity)]

#[macro_use]
extern crate tracing;

macro_rules! check_type_size {
    ($ident:ident: $ty:ty, $size:expr) => {
        #[allow(dead_code)]
        static $ident: [(); $size] = [(); std::mem::size_of::<$ty>()];
    };
}

pub mod asm;
mod compiler;
mod errors;
#[macro_use]
pub mod lexer;
pub mod span;
pub mod transforms;
pub mod visitor;

pub mod binary;

pub use compiler::*;

/// Prints the trace output to stderr. `RUST_LOG` selects it, for example `RUST_LOG=scasm=debug`.
pub fn init_logger() -> Result<(), String> {
    env_logger::try_init().map_err(|e| e.to_string())
}

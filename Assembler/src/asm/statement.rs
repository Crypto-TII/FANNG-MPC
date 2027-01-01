// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

use super::{Instruction, IoInstruction, Statement};
use crate::binary::instructions::RegisterMode;
use crate::compiler::Compiler;
use crate::lexer::{Lexical, MapAllValues, Register};
use crate::span::Spanned;
use crate::transforms::vectorize;
use std::num::NonZeroU32;

// Some helper structures and traits to deduplicate the implementation of `read_registers` and `write_registers`
struct RegisterModeRead;
struct RegisterModeWrite;

trait RegisterModeTrait {
    const MODE: RegisterMode;
}

impl RegisterModeTrait for RegisterModeRead {
    const MODE: RegisterMode = RegisterMode::Read;
}

impl RegisterModeTrait for RegisterModeWrite {
    const MODE: RegisterMode = RegisterMode::Write;
}

/// Registers in a row, as the first one and their number: an operand of a vectorized instruction, or
/// all that `sums` and `sumc` read
pub type Run = (Register, NonZeroU32);

#[derive(Clone, Debug)]
pub struct RegisterIterator {
    runs: Vec<Run>,
}

impl RegisterIterator {
    pub fn is_empty(&self) -> bool {
        self.runs.is_empty()
    }
}

impl<'a> IntoIterator for &'a RegisterIterator {
    type Item = Register;
    type IntoIter = Box<dyn Iterator<Item = Register> + 'a>;
    fn into_iter(self) -> Self::IntoIter {
        Box::new(self.runs.iter().flat_map(|&(r, n)| vectorize(n, r)))
    }
}

impl IntoIterator for RegisterIterator {
    type Item = Register;
    type IntoIter = Box<dyn Iterator<Item = Register>>;
    fn into_iter(self) -> Self::IntoIter {
        Box::new(self.runs.into_iter().flat_map(|(r, n)| vectorize(n, r)))
    }
}

/// What an instruction reads, writes and blocks.
pub struct Effects {
    pub reads: RegisterIterator,
    pub writes: RegisterIterator,
    pub barrier: bool,
    pub memory_read: bool,
    pub memory_write: bool,
}

impl<'a> Statement<'a> {
    /// The answers of `read_registers`, `write_registers`, `is_barrier`, `memory_read` and `memory_write`.
    /// Each of these builds the text form of the instruction again, this one builds it once.
    pub fn effects(&self, cx: &Compiler) -> Effects {
        let relexed = self.relex(cx).0;
        let instr = relexed.fetch_instr(cx).map(|(instr, _)| instr);
        let v = self.vectorized.elem;
        Effects {
            reads: RegisterIterator {
                runs: Self::runs::<RegisterModeRead>(&relexed, v, cx),
            },
            writes: RegisterIterator {
                runs: Self::runs::<RegisterModeWrite>(&relexed, v, cx),
            },
            barrier: instr.map_or(false, |i| i.barrier),
            memory_read: instr.map_or(false, |i| i.mem_read),
            memory_write: instr.map_or(false, |i| i.mem_write),
        }
    }

    /// All registers this instruction writes to. So for vectorized instructions all
    /// elements of the vector, not just the base.
    pub fn write_registers(&self, cx: &Compiler) -> RegisterIterator {
        RegisterIterator {
            runs: self.write_runs(cx),
        }
    }

    /// All registers this instruction reads from. So for vectorized instructions all
    /// elements of the vector, not just the base, and for `sums` and `sumc` all inputs.
    pub fn read_registers(&self, cx: &Compiler) -> RegisterIterator {
        RegisterIterator {
            runs: self.read_runs(cx),
        }
    }

    /// The registers of `write_registers`, those that belong together as one run
    pub fn write_runs(&self, cx: &Compiler) -> Vec<Run> {
        Self::runs::<RegisterModeWrite>(&self.relex(cx).0, self.vectorized.elem, cx)
    }

    /// The registers of `read_registers`, those that belong together as one run
    pub fn read_runs(&self, cx: &Compiler) -> Vec<Run> {
        Self::runs::<RegisterModeRead>(&self.relex(cx).0, self.vectorized.elem, cx)
    }

    fn runs<T: RegisterModeTrait>(relexed: &Lexical<'_>, v: NonZeroU32, cx: &Compiler) -> Vec<Run> {
        use crate::binary::instructions::ArgTy;
        let (instr, args) = match relexed.fetch_instr(cx) {
            Some(i) => i,
            None => return Vec::new(),
        };
        let mut list = Vec::new();
        if T::MODE == RegisterMode::Read && matches!(relexed.instruction, "sums" | "sumc") {
            // The operands are the result, the first input and the number of inputs. The first one is
            // in the bytecode also if the number is 0, so it needs a register.
            let len: Spanned<i32> = args[2].require(cx);
            let len = NonZeroU32::new(len.elem.max(1) as u32).unwrap();
            list.push((args[1].require(cx).elem, len));
            return list;
        }
        if T::MODE == RegisterMode::Write && matches!(relexed.instruction, "evaldpf" | "vevaldpf") {
            // The last operand is the number of results for each element of the vector
            let count: Spanned<i32> = args[5].require(cx);
            let len = NonZeroU32::new(v.get() * count.elem.max(1) as u32).unwrap();
            list.push((args[0].require(cx).elem, len));
            return list;
        }
        let mut args_iter = args.iter();
        for decl_arg in instr.args {
            match decl_arg.ty {
                ArgTy::Register(_, mode) if mode == T::MODE => {
                    list.push((args_iter.next().unwrap().require(cx).elem, v))
                }
                ArgTy::List {
                    element_type,
                    len_arg,
                } => {
                    let arg_pos = instr
                        .args
                        .iter()
                        .position(|arg| arg.name == len_arg)
                        .unwrap();
                    let len: Spanned<i32> = args[arg_pos].require(cx);
                    let len = match &instr.args[arg_pos].ty {
                        ArgTy::Int {
                            signed: false,
                            offset,
                        } => len.elem - offset,
                        ty => panic!("invalid array length type {:?}", ty),
                    };
                    match element_type {
                        ArgTy::List { .. } => unimplemented!("nested lists"),
                        ArgTy::Register(_, mode) if *mode == T::MODE => {
                            for _ in 0..len {
                                list.push((args_iter.next().unwrap().require(cx).elem, v));
                            }
                        }
                        _ => {
                            for _ in 0..len {
                                // eat elements not relevant for us
                                args_iter.next().unwrap();
                            }
                        }
                    }
                }
                _ => {
                    args_iter.next().unwrap();
                }
            }
        }
        assert_eq!(args_iter.next(), None, "{:?}", relexed);
        list
    }

    pub fn memory_read(&self, cx: &Compiler) -> bool {
        let relexed = self.relex(cx).0;
        let (instr, _) = match relexed.fetch_instr(cx) {
            Some(i) => i,
            None => return false,
        };
        instr.mem_read
    }

    pub fn memory_write(&self, cx: &Compiler) -> bool {
        let relexed = self.relex(cx).0;
        let (instr, _) = match relexed.fetch_instr(cx) {
            Some(i) => i,
            None => return false,
        };
        instr.mem_write
    }

    pub fn replace_registers(&mut self, cx: &Compiler, mut f: impl FnMut(Register) -> Register) {
        match &mut self.instr {
            Instruction::Assign { destination, value } => {
                destination.map_all_values(cx, &mut f);
                value.map_all_values(cx, &mut f);
            }
            Instruction::Io {
                instr: IoInstruction::OutputShares { registers },
                ..
            } => {
                for register in registers {
                    register.map_all_values(cx, &mut f);
                }
            }
            Instruction::StartOpen { registers } => {
                for register in registers {
                    register.map_all_values(cx, &mut f);
                }
            }
            Instruction::StopOpen { registers } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
            Instruction::DataInstr { registers, .. } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
            Instruction::General {
                destinations,
                values,
                ..
            } => {
                for value in values {
                    value.map_all_values(cx, &mut f);
                }
                for dest in destinations {
                    dest.map_all_values(cx, &mut f);
                }
            }
            Instruction::Nop => {}
            Instruction::Io { instr, .. } => instr.replace_registers(cx, &mut f),
        }
    }

    pub fn is_barrier(&self, cx: &Compiler) -> bool {
        let relexed = self.relex(cx).0;
        let (instr, _) = match relexed.fetch_instr(cx) {
            Some(i) => i,
            None => return false,
        };
        instr.barrier
    }

    pub fn is_startopen(&self) -> bool {
        matches!(self.instr, Instruction::StartOpen { .. })
    }
    pub fn is_stopopen(&self) -> bool {
        matches!(self.instr, Instruction::StopOpen { .. })
    }
}

impl IoInstruction {
    pub fn replace_registers(&mut self, cx: &Compiler, mut f: impl FnMut(Register) -> Register) {
        match self {
            IoInstruction::InputShares { registers } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
            IoInstruction::OutputShares { registers } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
            IoInstruction::CTDyn { registers } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
            IoInstruction::SRand { registers } => {
                for reg in registers {
                    reg.map_all_values(cx, &mut f);
                }
            }
        }
    }
}

// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

//! Replace
//!
//! ```asm
//! mov r1, r2
//! some_instr r1
//! ```
//!
//! with
//!
//! ```asm
//! some_instr r2
//! ```
//!
//! if `r2` still has the value that `r1` got.

use std::collections::{HashMap, HashSet};

use super::{keeps_value, repeated_blocks, vectorize};
use crate::{
    asm::Body,
    asm::JumpMode,
    asm::Terminator,
    lexer::{Operand, Register},
};
use crate::{asm::Instruction, Compiler};

#[derive(Default)]
pub struct Pass;

impl super::Pass for Pass {
    fn apply<'a>(&mut self, cx: &'a Compiler, body: &mut Body<'a>) {
        #[derive(Copy, Clone)]
        struct MultipleAssignments;
        // Count how many times a register is written to
        let mut writes: HashMap<Register, Result<Operand, MultipleAssignments>> = HashMap::new();
        // Where a register is written, `None` if in more than one place
        let mut places: HashMap<Register, Option<(usize, usize)>> = HashMap::new();
        for (b, block) in body.blocks.iter().enumerate() {
            for (i, stmt) in block.stmts.iter().enumerate() {
                for reg in stmt.write_registers(cx) {
                    places
                        .entry(reg)
                        .and_modify(|place| *place = None)
                        .or_insert(Some((b, i)));
                }
                // Record all writes that we can eliminate if there are no further writes to the same register
                match stmt.instr {
                    Instruction::Assign { destination, value } => {
                        writes
                            .entry(destination.elem)
                            .and_modify(|entry| *entry = entry.and(Err(MultipleAssignments)))
                            .or_insert(Ok(value.elem));
                        for reg in stmt.write_registers(cx).into_iter().skip(1) {
                            writes.insert(reg, Err(MultipleAssignments));
                        }
                    }
                    _ => {
                        // Treat all other assignments as blocking this optimization for now.
                        for reg in stmt.write_registers(cx) {
                            writes.insert(reg, Err(MultipleAssignments));
                        }
                        // Treat all reads as blocking this optimization if they are part of a vector operation
                        // or the inputs of `sums` or `sumc`
                        for (base, len) in stmt.read_runs(cx) {
                            if len.get() > 1 {
                                for reg in vectorize(len, base) {
                                    writes.insert(reg, Err(MultipleAssignments));
                                }
                            }
                        }
                    }
                }
            }
        }

        let repeated = repeated_blocks(body);
        // The register that `reg` is a copy of, if that one has the same value at the place `at`
        let source = |reg: Register, at: (usize, usize)| match writes.get(&reg) {
            Some(Ok(Operand::Register(val))) => match (places.get(val), places[&reg]) {
                (None, _) => Some(*val), // nothing writes it
                (Some(&Some(write)), Some(copy)) if keeps_value(&repeated, write, copy, at) => {
                    Some(*val)
                }
                _ => None,
            },
            _ => None,
        };

        // In-block
        for (b, block) in body.blocks.iter_mut().enumerate() {
            let end = block.stmts.len();
            for (i, stmt) in block.stmts.iter_mut().enumerate() {
                // If an instruction wrote to one of our inputs, we just replace our input
                // with whatever was read from.
                match &mut stmt.instr {
                    Instruction::General { values, .. } => {
                        for op in values {
                            if let Operand::Register(reg) = &mut op.elem {
                                if let Some(val) = source(*reg, (b, i)) {
                                    *reg = val;
                                }
                            }
                        }
                    }
                    Instruction::StartOpen { registers } => {
                        for reg in registers {
                            if let Some(val) = source(reg.elem.into(), (b, i)) {
                                *reg = reg.span.with(val).require(cx);
                            }
                        }
                    }
                    _ => {}
                }
            }
            match &mut block.terminator.elem {
                Terminator::Jump(jmp) => match &mut jmp.mode {
                    JumpMode::Goto => {}
                    JumpMode::Conditional(cnd) => {
                        let reg = &mut cnd.register;
                        if let Some(val) = source(reg.elem.into(), (b, end)) {
                            *reg = reg.span.with(val).require(cx);
                        }
                    }
                    JumpMode::Call { .. } => {}
                },
                Terminator::Restart { .. } => {}
                Terminator::Crash { .. } => {}
                Terminator::Return { .. } => {}
                Terminator::Done => {}
            }
        }

        // Count how many times a register is read from
        let mut reads = HashSet::new();
        for block in &mut body.blocks {
            for stmt in &mut block.stmts {
                // Record all registers used by this instruction
                for reg in stmt.read_registers(cx) {
                    reads.insert(reg);
                }
            }
            // Record the register read by this branch
            match &block.terminator.elem {
                Terminator::Jump(jmp) => match &jmp.mode {
                    JumpMode::Goto => {}
                    JumpMode::Conditional(cnd) => {
                        reads.insert(cnd.register.elem.into());
                    }
                    JumpMode::Call { .. } => {}
                },
                Terminator::Restart { .. } => {}
                Terminator::Crash { .. } => {}
                Terminator::Return { .. } => {}
                Terminator::Done => {}
            }
        }

        // Remove all assignments to registers that are never read
        for block in &mut body.blocks {
            block.stmts.retain(|stmt| match stmt.instr {
                Instruction::Assign { .. } => stmt
                    .write_registers(cx)
                    .into_iter()
                    .any(|reg| reads.contains(&reg)),
                _ => true,
            })
        }
    }
    fn name(&self) -> &'static str {
        "assignment_chain"
    }
}

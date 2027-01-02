// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

//! Remove instructions that write to a register which is never read.

use std::collections::HashMap;

use documentation::name2instr;

use crate::asm::{Body, Instruction, Jump, JumpCondition, JumpMode, Terminator};
use crate::lexer::Register;
use crate::Compiler;

#[derive(Default)]
pub struct Pass;

impl super::Pass for Pass {
    fn apply<'a>(&mut self, cx: &'a Compiler, body: &mut Body<'a>) {
        // How often each register is read. A register that is not in the map is never read.
        let mut reads: HashMap<Register, usize> = HashMap::new();
        for block in body.blocks.iter() {
            for stmt in block.stmts.iter() {
                for reg in stmt.read_registers(cx) {
                    *reads.entry(reg).or_default() += 1;
                }
            }
            match &block.terminator.elem {
                Terminator::Jump(Jump {
                    target_block: _,
                    mode,
                    comment: _,
                }) => match mode {
                    JumpMode::Goto => {}
                    JumpMode::Conditional(JumpCondition {
                        fallthrough_block: _,
                        jump_if_equal: _,
                        constant: _,
                        register,
                    }) => {
                        *reads.entry(register.elem.into()).or_default() += 1;
                    }
                    JumpMode::Call { .. } => {}
                },
                Terminator::Restart { .. } => {}
                Terminator::Crash { .. } => {}
                Terminator::Return { .. } => {}
                Terminator::Done => {}
            }
        }
        let mut i = 0;
        loop {
            let span = debug_span!("dce", i);
            let _guard = span.enter();
            i += 1;
            let mut changed = false;
            for block in body.blocks.iter_mut().rev() {
                // From the last instruction to the first: a value is written before it is read, so one
                // round removes a whole chain of instructions that only feed each other.
                block.stmts.reverse();
                block.stmts.retain(|stmt| {
                    match &stmt.instr {
                        Instruction::General { instruction, .. } => match name2instr(instruction) {
                            None => return true,
                            // Barrier instructions have side effects, do not optimize them away.
                            // Neither those that write memory: a pop also moves the stack pointer.
                            Some(instr)
                                if instr.barrier
                                    || instr.mem_write
                                    || instruction.starts_with("new") =>
                            {
                                return true
                            }
                            Some(_) => {}
                        },
                        Instruction::Assign { .. } => {}
                        // Can't handle these yet
                        Instruction::StartOpen { .. } => return true,
                        Instruction::StopOpen { .. } => return true,
                        Instruction::DataInstr { .. } => return true,
                        Instruction::Io { .. } => return true,
                        Instruction::Nop => {}
                    }
                    let writes = stmt.write_registers(cx);
                    // If there are no write registers, this instruction exists just for its side effects.
                    // Otherwise we check wether any of the write registers are read again.
                    let retain = writes.is_empty()
                        || writes
                            .into_iter()
                            .any(|r| reads.get(&r).map_or(false, |&n| n > 0));
                    if !retain && !cx.check_fuel_left() {
                        return true;
                    }
                    changed |= !retain;
                    if !retain {
                        trace!(instr = %stmt.relex(cx).0.display(cx), "dropping");
                        for reg in stmt.read_registers(cx) {
                            *reads.get_mut(&reg).unwrap() -= 1;
                        }
                    }
                    retain
                });
                block.stmts.reverse();
            }
            if !changed {
                break;
            }
        }
    }

    fn name(&self) -> &'static str {
        "dce"
    }
}

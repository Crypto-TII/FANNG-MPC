// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

//! Replace
//!
//! ```asm
//! addint r1, r2, r3
//! mov r4, r1
//! ```
//!
//! with
//!
//! ```asm
//! addint r4, r2, r3
//! ```

use std::num::NonZeroU32;

use super::repeated_blocks;
use crate::span::*;
use crate::{
    asm::{Block, Body, Jump, JumpMode, Run, Statement, Terminator},
    lexer::{Operand, Register},
};
use crate::{asm::Instruction, Compiler};

#[derive(Default)]
pub struct Pass;

/// Whether the two runs have a register in common
fn overlap((a, a_len): Run, (b, b_len): Run) -> bool {
    a.kind() == b.kind() && a.id() < b.id() + b_len.get() && b.id() < a.id() + a_len.get()
}

/// The only place in the program that reads (or writes, with `Statement::write_runs`) registers of `run`.
/// `None` if there is no such place or more than one, or if it reads other registers than all of `run`.
fn only_use<'a>(
    cx: &'a Compiler,
    body: &Body<'a>,
    run: Run,
    runs: impl Fn(&Statement<'a>, &Compiler) -> Vec<Run>,
) -> Option<(usize, usize)> {
    let mut found = None;
    for (b, block) in body.blocks.iter().enumerate() {
        for (i, stmt) in block.stmts.iter().enumerate() {
            for x in runs(stmt, cx) {
                if overlap(x, run) {
                    if found.is_some() || x != run {
                        return None;
                    }
                    found = Some((b, i));
                }
            }
        }
    }
    found
}

/// The only place in the program that reads registers of `run`, as `only_use` finds it. `None` also if a
/// conditional jump reads one of them: the jump needs the value in that register.
fn only_read<'a>(cx: &'a Compiler, body: &Body<'a>, run: Run) -> Option<(usize, usize)> {
    let jump_reads = |block: &Block<'a>| match &block.terminator.elem {
        Terminator::Jump(Jump {
            mode: JumpMode::Conditional(cnd),
            ..
        }) => overlap((cnd.register.elem.into(), NonZeroU32::new(1).unwrap()), run),
        _ => false,
    };
    only_use(cx, body, run, Statement::read_runs).filter(|_| !body.blocks.iter().any(jump_reads))
}

/// Whether the instruction that writes `from` can write to `to` directly, instead of `copy`, the only place
/// that reads `from`. Both must be written once. If the write can run again, `copy` must follow it in the same
/// block, and nothing between them may read the old value of `to`.
fn can_write_directly<'a>(
    cx: &'a Compiler,
    body: &Body<'a>,
    repeated: &[bool],
    from: Run,
    to: Run,
    copy: (usize, usize),
) -> bool {
    let write = match only_use(cx, body, from, Statement::write_runs) {
        Some(write) => write,
        None => return false,
    };
    only_use(cx, body, to, Statement::write_runs) == Some(copy)
        && write < copy
        && (!repeated[write.0]
            || write.0 == copy.0
                && !body.blocks[copy.0].stmts[write.1 + 1..copy.1]
                    .iter()
                    .flat_map(|stmt| stmt.read_runs(cx))
                    .any(|x| overlap(x, to)))
}

impl super::Pass for Pass {
    fn apply<'a>(&mut self, cx: &'a Compiler, body: &mut Body<'a>) {
        let mut count = 0;
        let mut total = 0;
        // First count the total number of instructions
        for block in &body.blocks {
            for _stmt in &block.stmts {
                total = total + 1;
            }
        }
        // If total too big then ignore this optimization
        //   - This is a pity, but is due to us not being able to just search within a block
        //     for a read once, as a register could be read later than in a block
        if total > 20000 {
            println!("\tIgnoring destination propagation optimization due to there being a total of  {} instructions",total);
            return;
        }

        let repeated = repeated_blocks(body);

        // First remove unnessary conversions by converting them into mov instructions
        // Do this first, before we remove mov instructions
        for b in 0..body.blocks.len() {
            for i in 0..body.blocks[b].stmts.len() {
                let forward_instr = &body.blocks[b].stmts[i].instr;
                match forward_instr {
                    Instruction::General {
                        instruction,
                        destinations,
                        values,
                    } => {
                        let back_instr = match *instruction {
                            "convsintsreg" => "convsregsint", // s->sr
                            "convsregsint" => "convsintsreg", // sr->s
                            "convsintsbit" => "convsbitsint", // s->sb
                            "convsbitsint" => "convsintsbit", // sb->s
                            _ => "none",
                        };
                        if back_instr != "none" {
                            let destination = destinations[0].elem;
                            let source = values[0].elem;
                            let v = body.blocks[b].stmts[i].vectorized.elem;
                            // The conversion should have a desination register that is read only once
                            // and that should be by the back_instr
                            let read = only_read(cx, body, (destination, v)).filter(|&(bj, ij)| {
                                matches!(
                                    body.blocks[bj].stmts[ij].instr,
                                    Instruction::General { instruction, .. }
                                        if instruction == back_instr
                                )
                            });
                            // This will be the new destination reg
                            let read = read
                                .map(|(bj, ij)| {
                                    (bj, ij, body.blocks[bj].stmts[ij].write_runs(cx)[0])
                                })
                                .filter(|&(bj, ij, to)| {
                                    let from = (destination, v);
                                    can_write_directly(cx, body, &repeated, from, to, (bj, ij))
                                });
                            if let Some((bj, ij, (destination2, _))) = read {
                                // Convert first function to a MOV and second to a NOP
                                let dest: Spanned<Register> = Spanned::from(destination2);
                                let src: Spanned<Operand> = Spanned::from(source);
                                body.blocks[b].stmts[i].instr = Instruction::Assign {
                                    destination: dest,
                                    value: src,
                                };
                                body.blocks[bj].stmts[ij].instr = Instruction::Nop;
                                count = count + 1;
                            }
                        }
                    }
                    _ => {}
                };
            }
        }

        for b in 0..body.blocks.len() {
            for i in 0..body.blocks[b].stmts.len() {
                if let Instruction::Assign {
                    destination, value, ..
                } = body.blocks[b].stmts[i].instr
                {
                    if let Operand::Register(value) = value.elem {
                        // These instructions should be mov* instructions
                        // Find out if another instruction reads this source register
                        // and if another one writes the source or the destination register
                        //   - Should not need to do the latter as we should be in SSA form
                        //     But for some reason we are not
                        let v = body.blocks[b].stmts[i].vectorized.elem;
                        let source = (value, v);
                        let to = (destination.elem, v);
                        // If only one instruction reads this register then we can remove it
                        if only_read(cx, body, source).is_some()
                            && can_write_directly(cx, body, &repeated, source, to, (b, i))
                        {
                            // Search through and replace the write to value with destination
                            for block1 in &mut body.blocks {
                                for stmt in &mut block1.stmts {
                                    if stmt.write_runs(cx).contains(&source) {
                                        stmt.replace_registers(cx, |r| {
                                            if r == value {
                                                destination.elem
                                            } else {
                                                r
                                            }
                                        });
                                    }
                                }
                            }
                            body.blocks[b].stmts[i].instr = Instruction::Nop;
                            count = count + 1;
                        }
                    }
                }
            }
        }
        println!(
            "\tDestination propagation deleted {} instructions out of {}",
            count, total
        );
    }
    fn name(&self) -> &'static str {
        "destination_propagation"
    }
}

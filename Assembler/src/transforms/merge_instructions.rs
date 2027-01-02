// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

use crate::asm::{Body, Instruction, IoInstruction, Statement};
use crate::lexer::Register;
use crate::Compiler;

use std::collections::HashSet;

/// Merges the `ctriple` that follow the first statement into it.
///
/// A `ctriple` takes the next matrix triple in memory, so the order matters. The search ends at the first
/// one that must stay where it is, and at an instruction that changes which triple is the next one. The
/// runtime takes the size of the first triple for all of them, so their sizes must be the same.
fn merge_ctriples(cx: &Compiler, stmts: &mut [Statement<'_>]) {
    let (first, trailing) = stmts.split_first_mut().unwrap();
    let vectorized = first.vectorized.elem.get() != 1;
    let regs = match &mut first.instr {
        Instruction::DataInstr { registers, .. } if !vectorized => registers,
        _ => return,
    };
    let size = regs.len();
    // The registers between the first `ctriple` and the current statement
    let mut touched: HashSet<Register> = HashSet::new();
    for stmt in trailing {
        match &stmt.instr {
            Instruction::DataInstr {
                instruction: "ctriple",
                registers,
            } => {
                if registers.len() != size
                    || stmt.vectorized.elem.get() != 1
                    || (&stmt.write_registers(cx))
                        .into_iter()
                        .any(|reg| touched.contains(&reg))
                {
                    return;
                }
                regs.extend(registers);
                stmt.instr = Instruction::Nop;
            }
            Instruction::Io {
                instr: IoInstruction::CTDyn { .. },
                ..
            } => return,
            Instruction::General { instruction, .. }
                if matches!(*instruction, "loadct" | "clear_registers") =>
            {
                return
            }
            _ => {
                let effects = stmt.effects(cx);
                touched.extend(effects.reads);
                touched.extend(effects.writes);
            }
        }
    }
}

#[derive(Default)]
pub struct Pass;

// This is the transform which merges instructions into bigger multi-instructions
// where possible
impl super::Pass for Pass {
    fn name(&self) -> &'static str {
        "merge_instructions"
    }

    #[allow(clippy::cognitive_complexity)]
    #[allow(clippy::nonminimal_bool)]
    #[allow(clippy::needless_range_loop)]
    fn apply<'a>(&mut self, cx: &'a Compiler, body: &mut Body<'a>) {
        if cx.optimization_level < 2 {
            return;
        }
        for (block_id, block) in body.blocks.iter_mut().enumerate() {
            // don't panic on subnormal assembly
            if block.stmts.is_empty() {
                continue;
            }
            debug!("\n# Block {}", block_id);
            // We go through the merge the operations which we can
            debug!("\tMerging instructions");
            for i in 0..block.stmts.len() {
                if matches!(
                    block.stmts[i].instr,
                    Instruction::DataInstr {
                        instruction: "ctriple",
                        ..
                    }
                ) {
                    merge_ctriples(cx, &mut block.stmts[i..]);
                    continue;
                }
                if let Some((i_stmt, trailing)) = block.stmts[i..].split_first_mut() {
                    // Merge DataInstructions
                    if let Instruction::DataInstr {
                        instruction: i_instr,
                        registers: i_regs,
                    } = &mut i_stmt.instr
                    {
                        // Go through rest of instructions in this block looking for a match
                        for j in 0..trailing.len() {
                            if let Instruction::DataInstr {
                                instruction: j_instr,
                                registers: j_regs,
                            } = &trailing[j].instr
                            {
                                // Need them to be have the same name and also the same
                                // vectorization value [for when compiling Mamba programs]
                                if i_instr == j_instr
                                    && trailing[j].vectorized.elem.get()
                                        == i_stmt.vectorized.elem.get()
                                {
                                    // Need to merge instructions i with j
                                    i_regs.extend(j_regs);
                                    trailing[j].instr = Instruction::Nop;
                                }
                            }
                        }
                    }
                }
            }
            debug!("\t\tFinished optimizing block");
        }
    }
}

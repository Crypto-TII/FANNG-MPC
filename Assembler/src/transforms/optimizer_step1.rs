// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

use crate::asm::AugmentedBlock;
use crate::asm::AugmentedStatement;
use crate::asm::Block;
use crate::asm::Body;
use crate::asm::Effects;
use crate::asm::Instruction;
use crate::asm::Statement;
use crate::errors::ExpectedGot;
use crate::lexer::Register;
use crate::span::Span;
use crate::Compiler;

use std::cmp::{self, Reverse};
use std::collections::{BTreeSet, BinaryHeap, HashMap, HashSet};

#[derive(Default)]
pub struct Pass;

/// Computes the block, the round depth and the instruction depth of every statement.
///
/// The first run visits the statements in their order. Its round depths stay right when openings of the
/// same round are merged, so the second run gets them in `rounds`. It finds new instruction depths, in an
/// order that writes every register before it is read.
#[allow(clippy::cognitive_complexity)]
pub fn augment_block<'a>(
    block: &Block<'a>,
    cx: &Compiler,
    init_instr_depth: &[Register],
    rounds: Option<&[i32]>,
) -> Result<(AugmentedBlock<'a>, Vec<Register>), ()> {
    let mut new_stmts = vec![
        AugmentedStatement {
            instruction_depth: 0,
            round_depth: 0,
            blck: 0,
            stmt: Statement {
                instr: Instruction::Nop,
                vectorized: std::num::NonZeroU32::new(1).unwrap().into(),
                span: Span::DUMMY,
                comment: Span::DUMMY,
            },
            processed: false,
        };
        block.stmts.len()
    ];
    // Copy stmts from block to new_stmts
    for (cnt, stmt) in block.stmts.iter().enumerate() {
        new_stmts[cnt].stmt = stmt.clone();
    }
    let effects: Vec<Effects> = block.stmts.iter().map(|stmt| stmt.effects(cx)).collect();
    // The instruction depth and the round depth of every register that is known so far
    let mut depths: HashMap<Register, (i32, i32)> = HashMap::new();
    // Load in the registers we know should be assigned -1 now, if none
    // we assume all unmet read registers have -1 depth
    let do_loop = rounds.is_some();
    debug!("augment_block {:?}, {}", init_instr_depth, do_loop);
    for &x in init_instr_depth {
        depths.insert(x, (-1, -1));
    }

    // The number of the block that each statement is in
    let mut blcks = Vec::with_capacity(block.stmts.len());
    let mut blck = 0;
    let mut startopen_vect_level = 1;
    for (stmt, effect) in block.stmts.iter().zip(&effects) {
        if effect.barrier {
            blck += 1;
        }
        // Divide also into blocks when we meet a different vectorized startopen from the
        // previous one
        if stmt.is_startopen() && stmt.vectorized.elem.get() != startopen_vect_level {
            blck += 1;
            startopen_vect_level = stmt.vectorized.elem.get();
        }
        blcks.push(blck);
    }

    // The first loop visits every statement. If a statement reads a register that is not written yet, it
    // waits for that register, and is visited again when an instruction writes it: in the same loop if the
    // statement comes later than that instruction, in the next loop otherwise.
    let mut this_loop: BinaryHeap<Reverse<usize>> = (0..block.stmts.len()).map(Reverse).collect();
    let mut next_loop: Vec<Reverse<usize>> = Vec::new();
    let mut waiting: HashMap<Register, Vec<usize>> = HashMap::new();
    // We do not know which addresses are the same. So a memory read stays behind all earlier memory
    // writes, and a memory write stays behind all earlier memory reads and writes.
    let is_memory = |i: usize| effects[i].memory_write || effects[i].memory_read;
    let mut memory_writes: BTreeSet<usize> = (0..block.stmts.len())
        .filter(|&i| effects[i].memory_write)
        .collect();
    let mut memory: BTreeSet<usize> = (0..block.stmts.len()).filter(|&i| is_memory(i)).collect();
    let mut waiting_for_memory: BinaryHeap<Reverse<usize>> = BinaryHeap::new();
    let mut stopopens: BTreeSet<usize> = (0..block.stmts.len())
        .filter(|&i| block.stmts[i].is_stopopen())
        .collect();
    // These go on in the next loop: what is visited later there must also be sorted later
    let mut mem_i_depth = -1;
    let mut mem_r_depth = 0;
    while !this_loop.is_empty() {
        let mut open_i_depth = -1;
        let mut open_r_depth = -1;
        'stmts: while let Some(Reverse(cnt)) = this_loop.pop() {
            let stmt = &block.stmts[cnt];
            let effect = &effects[cnt];
            let is_memory = is_memory(cnt);
            let instruction_depth;
            let round_depth;

            // A stopopen can be in the queue twice
            if new_stmts[cnt].processed || stmt.is_stopopen() && open_i_depth == -1 {
                continue;
            }
            if do_loop && is_memory {
                let before = if effect.memory_write {
                    &memory
                } else {
                    &memory_writes
                };
                if before.iter().next().map_or(false, |&first| first < cnt) {
                    waiting_for_memory.push(Reverse(cnt));
                    continue;
                }
            }

            // Test for non SSA format
            for x in &effect.writes {
                if depths.contains_key(&x) {
                    if do_loop {
                        // We should not really ever get here, as to get
                        // here we should have processed the instruction already
                        cx.report(ExpectedGot {
                            expected: "do_loop",
                            got: stmt.span.with("How did we get here?"),
                        });
                        trace!("    # {}", &x.to_string());
                    } else {
                        info!(%x, ?depths, "skipping start/stop open optimization since code is not in ssa form");
                    }
                    return Err(());
                }
            }

            // Now the actual operations
            // First compute the max depths of the read instructions
            //   - Test for read before write here
            let mut max_instr_depth = -1;
            let mut max_rnd_depth = 0;
            for x in &effect.reads {
                match depths.get(&x) {
                    Some(&(instr_depth, rnd_depth)) => {
                        max_instr_depth = cmp::max(max_instr_depth, instr_depth);
                        max_rnd_depth = cmp::max(max_rnd_depth, rnd_depth);
                    }
                    None if do_loop => {
                        waiting.entry(x).or_default().push(cnt);
                        continue 'stmts;
                    }
                    None => {
                        depths.insert(x, (-1, -1));
                    }
                }
            }

            // If we get here we can deal with this instruction now
            //   - So we do so.

            // Instructions which both load or store
            let mut write_depth = None;
            if is_memory {
                mem_i_depth = cmp::max(mem_i_depth, max_instr_depth) + 1;
                mem_r_depth = cmp::max(mem_r_depth, max_rnd_depth);
                write_depth = Some((mem_i_depth, mem_r_depth));
                instruction_depth = mem_i_depth;
                round_depth = mem_r_depth;
            }
            // Read only instruction
            else if effect.writes.is_empty() && !effect.reads.is_empty() && !stmt.is_startopen() {
                instruction_depth = max_instr_depth + 1;
                round_depth = max_rnd_depth;
            }
            // Write to register instruction
            else if !effect.writes.is_empty() && !stmt.is_stopopen() {
                write_depth = Some((max_instr_depth + 1, max_rnd_depth));
                instruction_depth = max_instr_depth + 1;
                round_depth = max_rnd_depth;
            }
            // StartOpen
            else if stmt.is_startopen() {
                open_i_depth = max_instr_depth + 1;
                open_r_depth = max_rnd_depth;
                instruction_depth = max_instr_depth + 1;
                round_depth = max_rnd_depth;
                // The stopopen that belongs to it was passed over if this is not the first loop
                if let Some(&stopopen) = stopopens.range(cnt..).next() {
                    this_loop.push(Reverse(stopopen));
                }
            }
            // StopOpen
            else if stmt.is_stopopen() {
                write_depth = Some((open_i_depth + 1, open_r_depth + 1));
                instruction_depth = open_i_depth + 1;
                round_depth = open_r_depth + 1;
                open_i_depth = -1;
                open_r_depth = -1;
                stopopens.remove(&cnt);
            } else {
                instruction_depth = 0;
                round_depth = 0;
            }
            new_stmts[cnt].instruction_depth = instruction_depth;
            new_stmts[cnt].round_depth = rounds.map_or(round_depth, |rounds| rounds[cnt]);
            new_stmts[cnt].blck = blcks[cnt];
            new_stmts[cnt].processed = true;

            // Now visit what waited for this statement
            if let Some(depth) = write_depth {
                for x in &effect.writes {
                    depths.insert(x, depth);
                    for i in waiting.remove(&x).unwrap_or_default() {
                        if i > cnt {
                            this_loop.push(Reverse(i));
                        } else {
                            next_loop.push(Reverse(i));
                        }
                    }
                }
            }
            if is_memory {
                memory.remove(&cnt);
                memory_writes.remove(&cnt);
                let first = memory_writes.iter().next().copied();
                let first = first.unwrap_or(block.stmts.len());
                while waiting_for_memory.peek().map_or(false, |i| i.0 <= first) {
                    this_loop.extend(waiting_for_memory.pop());
                }
            }
        }
        this_loop = std::mem::take(&mut next_loop).into();
    }
    if let Some(&i) = waiting.values().flatten().next() {
        cx.report(ExpectedGot {
            expected: "an order of the instructions that writes every register before it is read",
            got: block.stmts[i].span.with("a loop"),
        });
        return Err(());
    }
    debug!("\tFinished looping");

    let new_block = AugmentedBlock { stmts: new_stmts };
    let mut new_init = Vec::new();
    // Print the instructions and the register depths
    if log::log_enabled!(log::Level::Trace) {
        for i in 0..new_block.stmts.len() {
            let relexed = new_block.stmts[i].stmt.relex(cx);
            trace!("    # {}", relexed.0.display(cx));
            trace!(
                "    #  instruction_depth: {}",
                new_block.stmts[i].instruction_depth
            );
            trace!("    #  round_depth: {}", new_block.stmts[i].round_depth);
            trace!("    #  block: {:?}", new_block.stmts[i].blck);
        }
    }
    for (reg, (instr_depth, round_depth)) in &depths {
        trace!(
            "{} has {} instruction depth, {} round depth",
            reg,
            instr_depth,
            round_depth
        );
        if *instr_depth == -1 {
            new_init.push(*reg);
        }
    }
    Ok((new_block, new_init))
}

// We now run the first step of optimize [merge the start/stop opens]
impl super::Pass for Pass {
    fn name(&self) -> &'static str {
        "start_stop_open"
    }

    #[allow(clippy::cognitive_complexity)]
    #[allow(clippy::nonminimal_bool)]
    #[allow(clippy::needless_range_loop)]
    fn apply<'a>(&mut self, cx: &'a Compiler, body: &mut Body<'a>) {
        if cx.optimization_level < 2 {
            return;
        }
        'blocks: for (block_id, block) in body.blocks.iter_mut().enumerate() {
            // don't panic on subnormal assembly
            if block.stmts.is_empty() {
                continue;
            }
            debug!("\n# Block {}", block_id);
            // Everything below needs every stopopen right behind its startopen
            let stmts = &block.stmts;
            if (0..=stmts.len()).any(|i| {
                i.checked_sub(1).map_or(false, |i| stmts[i].is_startopen())
                    != stmts.get(i).map_or(false, |stmt| stmt.is_stopopen())
            }) {
                info!("skipping start/stop open optimization since a stopopen does not follow its startopen");
                continue 'blocks;
            }
            let (mut augmented_block, new_init) = match augment_block(block, cx, &[], None) {
                Ok(data) => data,
                Err(()) => continue 'blocks,
            };
            // We go through the AugmentedBlock and merge start/stop open instructions
            // which have the same round depth and are not seperated by a barrier
            // instruction.
            debug!("\tMerging stop/start open");
            let mut first_startopen = HashMap::new();
            let mut first_stopopen = HashMap::new();
            for j in 0..augmented_block.stmts.len() {
                let j_stmt = &augmented_block.stmts[j];
                let key = (
                    j_stmt.blck,
                    j_stmt.round_depth,
                    j_stmt.stmt.vectorized.elem,
                );
                let i = if j_stmt.stmt.is_startopen() {
                    *first_startopen.entry(key).or_insert(j)
                } else if j_stmt.stmt.is_stopopen() {
                    *first_stopopen.entry(key).or_insert(j)
                } else {
                    continue;
                };
                if i == j {
                    continue;
                }
                // Need to merge instruction j into i, the first one of its kind
                let j_instr =
                    std::mem::replace(&mut augmented_block.stmts[j].stmt.instr, Instruction::Nop);
                match (&mut augmented_block.stmts[i].stmt.instr, j_instr) {
                    (
                        Instruction::StartOpen { registers: i_regs },
                        Instruction::StartOpen { registers: j_regs },
                    ) => i_regs.extend(j_regs),
                    (
                        Instruction::StopOpen { registers: i_regs },
                        Instruction::StopOpen { registers: j_regs },
                    ) => i_regs.extend(j_regs),
                    _ => unreachable!(),
                }
            }
            debug!("\tDone merging stop/start open");

            // Map back to block for next call to augment_block
            for i in 0..augmented_block.stmts.len() {
                block.stmts[i] = augmented_block.stmts[i].stmt.clone();
            }

            // Now recompute the instruction depths
            let rounds: Vec<i32> = augmented_block
                .stmts
                .iter()
                .map(|stmt| stmt.round_depth)
                .collect();
            let (mut augmented_block1, _) = match augment_block(block, cx, &new_init, Some(&rounds))
            {
                Ok(data) => data,
                Err(()) => continue 'blocks,
            };
            // The runtime has one buffer for openings. An opening that depends on a value from an earlier
            // blck does not depend on the stopopen of its own round, so it must be told to wait for it.
            // Only the next round depends on a startopen, so it can go as far back as needed.
            let mut stopopen_depth = HashMap::new();
            for stmt in &augmented_block1.stmts {
                if stmt.stmt.is_stopopen() {
                    stopopen_depth.insert((stmt.blck, stmt.round_depth), stmt.instruction_depth);
                }
            }
            for stmt in &mut augmented_block1.stmts {
                if stmt.stmt.is_startopen() {
                    if let Some(depth) = stopopen_depth.get(&(stmt.blck, stmt.round_depth)) {
                        stmt.instruction_depth = cmp::max(stmt.instruction_depth, depth + 1);
                    }
                }
            }
            debug!("\tDone new augmentation: Now sorting");

            // We go now do the sort mentioned in the Documentation
            for (mut startb, stopb) in augmented_block1.blck_ranges() {
                // The first instruction could be a barrier so we skip it in the sort
                if augmented_block1.stmts[startb].stmt.is_barrier(cx) {
                    startb += 1;
                }

                //              Fast sort variant
                augmented_block1.stmts[startb..=stopb].sort();
            }

            debug!("\tFinished sorting");
            // Map back to block
            for i in 0..augmented_block1.stmts.len() {
                block.stmts[i] = augmented_block1.stmts[i].stmt.clone();
            }

            if cx.optimization_level < 3 {
                continue 'blocks;
            }

            let dummy = Statement {
                instr: Instruction::Nop,
                vectorized: std::num::NonZeroU32::new(1).unwrap().into(),
                span: Span::DUMMY,
                comment: Span::DUMMY,
            };

            // Now attempt to move instructions between a startopen and stopopen
            debug!("\tMoving statements");
            for ((blck, rnd_depth), stmts) in augmented_block1.rounds() {
                trace!("BLCK {}, RND {} : {:?}", blck, rnd_depth, stmts);
                // Check not two startopens with the same round depth and block
                // and if one find all registers in the startopen.
                // Keep the instructions which come before this startopen
                let mut nstart = 0;
                let mut startopen_pos = 0;
                let mut active_registers: HashSet<Register> = HashSet::new();
                for &i in &stmts {
                    if block.stmts[i].is_startopen() {
                        nstart += 1;
                        startopen_pos = i;
                        active_registers.extend(block.stmts[i].read_registers(cx));
                    }
                }
                if nstart > 1 {
                    println!("Something wrongXXXXX");
                    continue 'blocks;
                };
                if nstart == 0 {
                    continue;
                }
                // From the last one to the first
                let mut candidates: Vec<(usize, Effects)> = stmts
                    .iter()
                    .rev()
                    .filter(|&&i| i < startopen_pos)
                    .map(|&i| (i, block.stmts[i].effects(cx)))
                    .collect();
                trace!("\trecursively find all instructions which touch the set");
                trace!("\t{:?} ", active_registers);
                // Now recursively find all instructions which touch these instructions
                // and remove them from those under consideration, also remove any barrier
                // instructions and stopopens
                let mem_write = candidates.iter().any(|(_, effect)| effect.memory_write);
                let mut repeat = true;
                while repeat {
                    trace!("\trepeat");
                    let before = candidates.len();
                    candidates.retain(|(i, effect)| {
                        let needed = effect.memory_write
                            || effect.memory_read && mem_write
                            || (&effect.writes)
                                .into_iter()
                                .any(|x| active_registers.contains(&x));
                        if needed {
                            active_registers.extend(&effect.reads);
                        }
                        !needed && !effect.barrier && !block.stmts[*i].is_stopopen()
                    });
                    repeat = candidates.len() != before;
                }
                let instructions_keep: BTreeSet<usize> =
                    candidates.iter().map(|&(i, _)| i).collect();
                let start = match instructions_keep.iter().next() {
                    Some(&start) => start,
                    None => continue,
                };

                trace!("\trepeat done");
                trace!("\t{:?}", instructions_keep);
                // Now move the kept instructions to after the startopen
                let mut cache = Vec::with_capacity(instructions_keep.len());
                let mut start_free = start;
                for i in start..=startopen_pos {
                    if instructions_keep.contains(&i) {
                        trace!("\t\treserving {}", block.stmts[i].relex(cx).0.display(cx));
                        cache.push(std::mem::replace(&mut block.stmts[i], dummy.clone()));
                    } else {
                        trace!("\t\tmoving {} -> {}", i, start_free);
                        block.stmts.swap(start_free, i);
                        start_free += 1;
                    }
                }
                // put the `instructions_keep` elements back
                block.stmts[start_free..=startopen_pos].swap_with_slice(&mut cache);
            }
            debug!("\t\tFinished optimizing block");
        }
    }
}

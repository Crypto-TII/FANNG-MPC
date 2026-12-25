// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

use super::AugmentedBlock;
use super::AugmentedStatement;
use std::cmp::Ordering;
use std::collections::BTreeMap;

impl<'a> AugmentedBlock<'a> {
    /// The first and the last instruction of every blck
    pub fn blck_ranges(&self) -> Vec<(usize, usize)> {
        let mut ranges = BTreeMap::new();
        for (cnt, stmt) in self.stmts.iter().enumerate() {
            ranges.entry(stmt.blck).or_insert((cnt, cnt)).1 = cnt;
        }
        ranges.into_iter().map(|(_, range)| range).collect()
    }

    /// The instructions of every (blck, round depth).
    /// Note, these may not be contiguous to begin with.
    pub fn rounds(&self) -> BTreeMap<(i32, i32), Vec<usize>> {
        let mut rounds: BTreeMap<_, Vec<usize>> = BTreeMap::new();
        for (cnt, stmt) in self.stmts.iter().enumerate() {
            rounds
                .entry((stmt.blck, stmt.round_depth))
                .or_default()
                .push(cnt);
        }
        rounds
    }
}

impl<'a> PartialEq for AugmentedStatement<'a> {
    fn eq(&self, other: &Self) -> bool {
        self.blck == other.blck
            && self.round_depth == other.round_depth
            && self.instruction_depth == other.instruction_depth
    }
}

impl<'a> Eq for AugmentedStatement<'a> {}

impl<'a> Ord for AugmentedStatement<'a> {
    fn cmp(&self, other: &Self) -> Ordering {
        match () {
            _ if self.blck < other.blck => Ordering::Less,
            _ if self.blck > other.blck => Ordering::Greater,
            _ if self.round_depth < other.round_depth => Ordering::Less,
            _ if self.round_depth > other.round_depth => Ordering::Greater,
            _ if self.instruction_depth < other.instruction_depth => Ordering::Less,
            _ if self.instruction_depth > other.instruction_depth => Ordering::Greater,
            _ => Ordering::Equal,
        }
    }
}

impl<'a> PartialOrd for AugmentedStatement<'a> {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}

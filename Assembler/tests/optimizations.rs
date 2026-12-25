// Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
// Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.
// Copyright (c) 2021, Cosmian Tech SAS, 53-55 rue La Boétie, Paris, France.

#![allow(clippy::cognitive_complexity)]

use std::fs::File;

#[macro_use]
extern crate tracing;

/// Compares the output with the files next to each `.asm`. If they differ, the test writes the new output
/// into them and fails: look at the change with `git diff`, and commit it if it is right.
#[test]
fn optimizations() -> std::io::Result<()> {
    scasm::init_logger().unwrap();
    let mut changed = Vec::new();
    for file in std::fs::read_dir("tests/optimizations")? {
        let file = file?.path();
        let file_path = file.display();
        let span = info_span!("optimizing", %file_path);
        let _enter = span.enter();
        debug!("seen");
        if let Some(extension) = file.extension() {
            if extension == "asm" {
                if let Ok(val) = std::env::var("OPTIMIZATION_TESTS") {
                    if !file.file_name().unwrap().to_str().unwrap().contains(&val) {
                        continue;
                    }
                }
                info!("processing");
                let helper = scasm::Helper::default();
                let cx = scasm::Compiler::new(Box::new(helper.clone()), false);
                let mut parsed = cx.parse_asm(&file, std::fs::File::open(&file)?);
                scasm::transforms::apply_default_optimization_pipeline(&cx, &mut parsed, None);
                let lexed = parsed.relex(&cx);

                let optimized = file.with_extension("optimized");
                let output: String = lexed
                    .iter()
                    .map(|lex| format!("{}\n", lex.display(&cx)))
                    .collect();
                if std::fs::read_to_string(&optimized).unwrap_or_default() != output {
                    std::fs::write(&optimized, output)?;
                    changed.push(optimized);
                }

                if cx.check_for_errors().is_ok() {
                    info!("generating bytecode file");
                    // everything that compiles without errors gets compiled to machine code
                    let file = File::create(file.with_extension("bc"))?;
                    scasm::binary::generate_bytecode(&cx, &lexed, file)?;
                } else if file.with_extension("bc").exists() {
                    warn!("removing bc file");
                    let _ = std::fs::remove_file(file.with_extension("bc"));
                }

                drop(cx);

                let stderr = file.with_extension("stderr");
                let expected = std::fs::read_to_string(&stderr).unwrap_or_default();
                let output = helper.into_inner();
                if expected.trim() != output.trim() {
                    std::fs::write(&stderr, output.trim())?;
                    changed.push(stderr);
                }
            }
        }
    }
    assert!(changed.is_empty(), "the output changed: {:?}", changed);
    Ok(())
}

/// `nop` has no bytecode, so it must also go at level 0
#[test]
fn nop_at_level_0() {
    let helper = scasm::Helper::default();
    let mut cx = scasm::Compiler::new(Box::new(helper), false);
    cx.optimization_level = 0;
    let mut parsed = cx.parse_asm_buf("nop.asm", "ldint r0, 5\njmp 0\nprint_int r0\n".into());
    scasm::transforms::apply_default_optimization_pipeline(&cx, &mut parsed, None);
    let mut bytecode = Vec::new();
    scasm::binary::generate_bytecode(&cx, &parsed.relex(&cx), &mut bytecode).unwrap();
    cx.check_for_errors().unwrap();
    // two instructions: opcode, register, value and opcode, register
    assert_eq!(bytecode.len(), 5 * 4);
}

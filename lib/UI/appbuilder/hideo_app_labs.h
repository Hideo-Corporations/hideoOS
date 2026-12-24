// Hideo App Labs (app_labs.h)
// Multi-Language Application Builder & Bundler for hideoOS
// Supported Languages: H (.hlang), C (.c), Pascal (.pas)

import sys.vga;
import sys.fs;
import sys.mem;
import compiler.hcc;   // Native H Compiler
import compiler.gcc_h; // Freestanding hideoOS C Compiler
import compiler.hpc;   // hideoOS Pascal Compiler

const LABS_VERSION = "1.1.0-hideo";
const MAX_SOURCE_FILES = 32;
const OUTPUT_DIR = "/sys/apps/bin/";

enum SourceLang {
    LANG_UNKNOWN = 0x00,
    LANG_H       = 0x01,
    LANG_C       = 0x02,
    LANG_PASCAL  = 0x03
}

struct AppManifest {
    name: str[64],
    bundle_id: str[128],
    entry_point: str[64],
    primary_lang: SourceLang,
    mod_required: bool,
    target_arch: u8 // 0x01 = x86_32, 0x02 = x86_64
}

struct BuildContext {
    manifest: AppManifest,
    sources: str[MAX_SOURCE_FILES][128],
    source_count: u32,
    build_flags: u32,
    is_compiling: bool
}

fn init_labs_ui() -> void {
    vga.clear(0x00); // Black background
    vga.set_color(0x0B, 0x00); // Cyan on Black
    vga.print("================================================\n");
    vga.print("  HIDEO APP LABS v" + LABS_VERSION + "\n");
    vga.print("  Supported Toolchains: [H] [C] [Pascal]\n");
    vga.print("================================================\n\n");
    vga.set_color(0x0F, 0x00); // Reset to White
}

fn detect_language(filename: str) -> SourceLang {
    if (fs.ends_with(filename, ".hlang") || fs.ends_with(filename, ".h")) {
        return SourceLang.LANG_H;
    } else if (fs.ends_with(filename, ".c")) {
        return SourceLang.LANG_C;
    } else if (fs.ends_with(filename, ".pas") || fs.ends_with(filename, ".pp")) {
        return SourceLang.LANG_PASCAL;
    }
    return SourceLang.LANG_UNKNOWN;
}

fn parse_manifest(path: str) -> AppManifest {
    let raw_data = fs.read_file(path);
    let manifest: AppManifest;
    
    manifest.name = fs.parse_key(raw_data, "APP_NAME");
    manifest.bundle_id = fs.parse_key(raw_data, "BUNDLE_ID");
    manifest.entry_point = fs.parse_key(raw_data, "ENTRY");
    manifest.mod_required = fs.parse_bool(raw_data, "MODIFIABLE_MODE");
    manifest.primary_lang = detect_language(manifest.entry_point);
    manifest.target_arch = 0x01;
    
    return manifest;
}

fn route_compiler(lang: SourceLang, src: str, flags: u32) -> CompiledChunk {
    match (lang) {
        SourceLang.LANG_H => {
            return hcc.compile_unit(src, flags);
        },
        SourceLang.LANG_C => {
            // Compiles freestanding C with hideoOS ABI headers
            return gcc_h.compile_freestanding(src, flags);
        },
        SourceLang.LANG_PASCAL => {
            // Compiles Pascal unit to hideoOS flat object format
            return hpc.compile_pascal_unit(src, flags);
        },
        _ => {
            let err_chunk: CompiledChunk;
            err_chunk.status = 0xFF;
            return err_chunk;
        }
    }
}

fn compile_and_package(ctx: *BuildContext) -> bool {
    ctx.is_compiling = true;
    vga.print("[LABS] Building App: " + ctx.manifest.name + "\n");

    // Verify system permissions if app modifies OS files
    if (ctx.manifest.mod_required && !sys.is_modifiable_mode()) {
        vga.set_color(0x0D, 0x00); // Pink warning
        vga.print("[ERR] Build aborted: Target requires Modifiable System Mode.\n");
        vga.set_color(0x0F, 0x00);
        return false;
    }

    let obj_buffer = mem.alloc(1024 * 512); // 512KB compile buffer
    let offset: u32 = 0;

    // Detect extension and dispatch to H, C, or Pascal compiler
    for (let i: u32 = 0; i < ctx.source_count; i++) {
        let file = ctx.sources[i];
        let lang = detect_language(file);

        if (lang == SourceLang.LANG_UNKNOWN) {
            vga.set_color(0x0C, 0x00);
            vga.print("[ERR] Unsupported file format: " + file + "\n");
            mem.free(obj_buffer);
            return false;
        }

        vga.print("  -> [" + lang_tag(lang) + "] Compiling: " + file + "... ");
        let src = fs.read_file(file);
        let compiled_chunk = route_compiler(lang, src, ctx.build_flags);
        
        if (compiled_chunk.status != 0) {
            vga.set_color(0x0C, 0x00);
            vga.print("[FAILED]\n");
            mem.free(obj_buffer);
            return false;
        }
        
        mem.copy(obj_buffer + offset, compiled_chunk.data, compiled_chunk.size);
        offset += compiled_chunk.size;
        vga.set_color(0x0A, 0x00);
        vga.print("[OK]\n");
        vga.set_color(0x0F, 0x00);
    }

    // Link cross-language object chunks into a single .happ binary
    let out_path = OUTPUT_DIR + ctx.manifest.bundle_id + ".happ";
    let packaged = hcc.link_mixed_objects(obj_buffer, offset, ctx.manifest);
    
    if (fs.write_file(out_path, packaged)) {
        vga.set_color(0x0A, 0x00);
        vga.print("\n[SUCCESS] Multi-language package built: " + out_path + "\n");
    } else {
        vga.set_color(0x0C, 0x00);
        vga.print("\n[ERROR] Failed to write .happ binary to disk.\n");
    }

    vga.set_color(0x0F, 0x00);
    mem.free(obj_buffer);
    ctx.is_compiling = false;
    return true;
}

fn lang_tag(lang: SourceLang) -> str {
    if (lang == SourceLang.LANG_H) { return "H-LANG"; }
    if (lang == SourceLang.LANG_C) { return "C-FREE"; }
    if (lang == SourceLang.LANG_PASCAL) { return "PASCAL"; }
    return "UNK";
}

fn main(argc: u32, argv: str[]) -> u32 {
    init_labs_ui();

    if (argc < 2) {
        vga.print("Usage: applabs <project_manifest.hmanifest>\n");
        vga.print("Supported extensions: .hlang, .c, .pas\n");
        return 1;
    }

    let ctx: BuildContext;
    ctx.manifest = parse_manifest(argv[1]);
    ctx.sources[0] = ctx.manifest.entry_point;
    ctx.source_count = 1;
    ctx.build_flags = 0x02;

    if (compile_and_package(&ctx)) {
        return 0;
    }
    return 1;
}

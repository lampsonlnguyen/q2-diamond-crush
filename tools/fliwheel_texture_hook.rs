// Diamond Crush opt-in, host-only texture capture. No game files embedded.
fn dc_capture_texture(index: usize, name: Option<u32>, kind: &str, tex: &Texture) {
    use std::collections::HashSet;
    use std::hash::{Hash, Hasher};
    use std::io::Write;
    use std::sync::{Mutex, OnceLock};
    struct Capture {
        root: std::path::PathBuf,
        seen: HashSet<(usize, usize, u64)>,
        bytes: usize,
        count: usize,
        stopped: bool,
    }
    static CAPTURE: OnceLock<Option<Mutex<Capture>>> = OnceLock::new();
    let Some(state) = CAPTURE.get_or_init(|| {
        let root = std::path::PathBuf::from(std::env::var_os("DC_TEXTURE_CAPTURE_DIR")?);
        if !root.is_dir() {
            eprintln!("DC texture capture: directory must already exist");
            return None;
        }
        Some(Mutex::new(Capture { root, seen: HashSet::new(), bytes: 0, count: 0, stopped: false }))
    }) else { return; };
    let Ok(mut state) = state.lock() else { return; };
    if state.stopped || tex.width == 0 || tex.height == 0 ||
        tex.width > 4096 || tex.height > 4096 ||
        tex.width.checked_mul(tex.height) != Some(tex.pixels.len()) { return; }
    let mut hash = std::collections::hash_map::DefaultHasher::new();
    for p in &tex.pixels { [p.r, p.g, p.b, p.a].hash(&mut hash); }
    let key = (tex.width, tex.height, hash.finish());
    if state.seen.contains(&key) { return; }
    let bytes = 16 + tex.pixels.len() * 4;
    if state.count >= 2048 || bytes > 128 * 1024 * 1024 - state.bytes {
        eprintln!("DC texture capture: capture limit reached");
        state.stopped = true;
        return;
    }
    let path = state.root.join(format!("tex-{:04}-u{:06}-n{:08x}-{}.dctex",
        state.count, index, name.unwrap_or(0), kind));
    let result = (|| -> std::io::Result<()> {
        let file = std::fs::OpenOptions::new().write(true).create_new(true).open(&path)?;
        let mut f = std::io::BufWriter::new(file);
        f.write_all(b"DCTEX001")?;
        f.write_all(&(tex.width as u32).to_le_bytes())?;
        f.write_all(&(tex.height as u32).to_le_bytes())?;
        for p in &tex.pixels { f.write_all(&[p.r,p.g,p.b,p.a])?; }
        f.flush()
    })();
    match result {
        Ok(()) => { state.seen.insert(key); state.bytes += bytes; state.count += 1; }
        Err(e) => {
            // Do not remove a pre-existing file on create_new failure.
            eprintln!("DC texture capture failed: {}: {}", path.display(), e);
            state.stopped = true;
        }
    }
}

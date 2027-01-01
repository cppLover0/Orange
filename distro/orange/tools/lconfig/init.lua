
local lconfig_src = Source {
    name = "lconfig-src",
    Git("https://github.com/EvalynGoemer/lconfig.git", "d76d842813edcd6c317a232d73be6dc3b78b5c77"),
}

local lconfig = Tool {
    name = "lconfig",
    version = "1.0.0",
    revision = 1,
    source = lconfig_src,
    build = [[
        cargo build --release \
            --manifest-path="${SOURCE_DIR}/Cargo.toml" \
            --target-dir="${BUILD_DIR}" 
    ]],
    install = [[
        install -Dm755 "${BUILD_DIR}/release/lconfig" "${INSTALL_DIR}${PREFIX}/bin/lconfig"
    ]],
}

return lconfig
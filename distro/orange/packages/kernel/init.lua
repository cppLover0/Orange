
lconfig = require("tools.lconfig")

local kernel_source = Source {
    name = "kernel",
    Local("../../kernel")
}

local kernel = Package {
    name = "kernel",
    version = "1.0",
    revision = 2,
    source = kernel_source,
    dependencies = {
        lconfig,
    },
    configure = [[
        cp -rf "${SOURCE_DIR}"/* .
    ]],
    build = [[
        make clean
        make all -j"${PARALLELISM}" ARCH="${ARCH}"
    ]],
    install = [[
        make install DEST_DIR="${INSTALL_DIR}/boot"
    ]],
}

return kernel
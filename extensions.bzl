def _libtorch_repo_impl(repository_ctx):
    # libtorch path
    path = "/opt/libtorch"

    # Symlinks for directories in libtorch
    repository_ctx.symlink(path + "/include", "include")
    repository_ctx.symlink(path + "/lib", "lib")
    repository_ctx.symlink(path + "/share", "share")

    # --- Remember to change directory in linkopts: "-Wl,-rpath,/opt/libtorch/lib" ---
    repository_ctx.file("BUILD", """
cc_library(
    name = "libtorch",
    srcs = [
            "lib/libtorch.so",
            "lib/libtorch_cpu.so",
            "lib/libtorch_cuda.so",
            "lib/libc10.so",
            "lib/libc10_cuda.so",
        ],
    hdrs = glob([
        "include/**/*.h",
        "include/**/*.hpp",
    ]),
    includes = [
        "include",
        "include/torch/csrc/api/include",
    ],
    linkopts = [
        "-L/opt/libtorch/lib",
        "-Wl,-rpath,/opt/libtorch/lib",
        "-Wl,--enable-new-dtags",
        "-ltorch",
        "-ltorch_cuda",
        "-ltorch_cpu",
        "-lc10",
        "-lc10_cuda",
    ],
    visibility = ["//visibility:public"],
)
""")

# Extension definition
libtorch_sdk = repository_rule(
    implementation = _libtorch_repo_impl,
    local = True,
)

def _libtorch_extension_impl(module_ctx):
    libtorch_sdk(name = "libtorch")

libtorch = module_extension(
    implementation = _libtorch_extension_impl,
)

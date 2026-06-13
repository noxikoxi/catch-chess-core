def _libtorch_repo_impl(repository_ctx):
    # libtorch path
    path = "/opt/libtorch"
    cuda_lib_path = "/opt/cuda/lib"

    # Symlinks for directories in libtorch
    repository_ctx.symlink(path + "/include", "include")
    repository_ctx.symlink(path + "/lib", "lib")
    repository_ctx.symlink(path + "/share", "share")

    has_cuda = repository_ctx.path(path + "/libtorch_cuda.so").exists

    cuda_linkopts = []
    if has_cuda:
        cuda_linkopts = [
            "-ltorch_cuda",
            "-lc10_cuda",
            "-lnvrtc"
        ]

    all_linkopts = [
        "-L/opt/libtorch/lib",
        "-L" + cuda_lib_path,
        "-Wl,-rpath,/opt/libtorch/lib",
        "-Wl,-rpath," + cuda_lib_path,
        "-ltorch",
        "-ltorch_cpu",
        "-lc10"
    ] + cuda_linkopts

    # --- Remember to change directory in linkopts: "-Wl,-rpath,/opt/libtorch/lib" ---
    repository_ctx.file("BUILD", """
cc_library(
    name = "libtorch",
    srcs = glob(
            ["lib/*.so*"],
            exclude = [
                "lib/libtorch_python.so*",
                "lib/libnnapi_backend.so*",
            ],
        ),
    hdrs = glob([
        "include/**/*.h",
        "include/**/*.hpp",
    ]),
    includes = [
        "include",
        "include/torch/csrc/api/include",
    ],
    linkopts = {opts},
    visibility = ["//visibility:public"],
)
""".format(opts = all_linkopts))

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

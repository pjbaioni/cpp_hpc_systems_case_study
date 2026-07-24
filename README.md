# cpp_hpc_systems_case_study

Modern C++23 offers important tools for systems-oriented programming, including
RAII, concurrency, filesystem operations, process management, error handling,
and standard-library containers and utilities. For an introduction to related
topics, see the [PACS laboratory on debugging, optimisation, and C++
concurrency](https://github.com/pacs-course/pacs-Labs/blob/main/Labs/2026/11_dbg_opt_c%2B%2B_concurrency/Lab_11.md)
and its references.

This repository is a didactic C++ case study. It uses the creation and
synchronization of standard Unix/Linux user accounts in a small cluster as a
concrete scenario through which to examine those language and library features.
Readers interested in the administrative context may consult Nemeth et al.,
*Unix and Linux System Administration Handbook*, 5th ed., Addison-Wesley, 2017;
in particular, §17.4 provides useful background for the scenario considered here.
The example assumes a particular semicolon-separated CSV input format, text encoding,
local account conventions, filesystem layout, and other case-specific constraints.

It is not production cluster-management software, an endorsed operational
procedure, or a recommendation for managing professional infrastructure. Any
real deployment should be assessed, adapted, and reviewed within its own
operational context.

## Build

```sh
make build
```

The project requires a C++23 compiler and a Linux environment.

## API documentation

With Doxygen installed, generate the HTML documentation with:

```sh
doxygen Doxyfile
```

This writes the site to `docs/index.html`, which can be used as the `/docs`
source for GitHub Pages.

## Illustrative usage

The following is an example workflow for a dedicated exercise environment, such
as a disposable virtual machine or a test cluster. It assumes that the required
Linux account-management tools, filesystems, SSH connectivity, compute-node
names, CSV format, and root permissions have been prepared for the scenario.

```sh
make build
make install
cd /root/users
make users
```

`add_users` creates or updates local accounts and related files. It must run as
root. `synchronize_accounts` stages and promotes the configured account files
on the configured compute nodes; it must also run as root and requires SSH
access to those nodes. The default paths and node names are deliberately
case-specific and can be inspected in the source before adapting the example.

Other useful targets are:

- `make` or `make all`: build the project
- `make users CSV=/path/to/data.csv`: run the example directly from the build tree
- `make install-runtime`: install only the runtime Makefile
- `make clean`: remove build artifacts
- `make distclean`: remove build artifacts and `bin/`
- `make uninstall`: remove installed tools, library, and runtime Makefile

## Installed runtime Makefile

`make install` places a small Makefile in `/root/users`. From that directory,
`make users` runs the installed tools. `CSV`, `OUT_DIR`, and `COMPUTE_NODES`
can be overridden, for example:
`make users CSV=/path/to/data.csv OUT_DIR=/path/to/output COMPUTE_NODES=node01,node02`.

## Topics illustrated

- C++ concurrency: `std::jthread`, mutexes, condition variables, atomics, and a bounded thread pool
- RAII and exception-based error handling
- `std::filesystem` and stream-based file handling
- Standard-library containers, strings, spans, optional values, regular expressions, and algorithms
- The boundary between portable C++ and Linux process and account-management interfaces

## Further exploration

An optional extension is to re-express the bounded concurrent workflow using the
sender/receiver execution model in C++26 `std::execution`. This is an
exploratory direction: current toolchains may require a non-standard implementation.
See [P2300R10 `std::execution`](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p2300r10.html),
related [PACS Laboratory 13 material](https://github.com/pacs-course/pacs-Labs/blob/main/Labs/2026/13_parallel_heat_equation/Lab_13.md) and its references.

## Copyright

Copyright (C) 2026 Paolo Joseph Baioni <paolojoseph.baioni@polimi.it>

# File Synchronization System (FSS)

A Linux-based file synchronization system written in C. FSS monitors configured source directories and synchronizes file changes to destination directories using Linux `inotify`, worker processes, and named pipes.

The project explores process management, inter-process communication, filesystem monitoring, and concurrent task execution.

## Features

- Performs an initial synchronization of configured source and destination pairs.
- Monitors source directories for file creation, modification, and deletion events.
- Runs synchronization work in separate worker processes.
- Limits concurrent workers and queues manual synchronization requests when workers are busy.
- Provides a console client to manage and check monitored directories.
- Records manager activity, worker reports, and errors in log files.
- Includes a Bash utility for inspecting manager logs.

## Important safety notes

- **Use disposable test directories first.** Copying a file can overwrite a same-named file in the destination, and deleting a file from a monitored source triggers deletion of the corresponding destination file. Back up important data before running the manager.
- **The `purge` command is destructive.** It recursively deletes the path passed with `-p`. Verify the path before using it, and never point it at a directory containing data you need.
- **The demo script changes and removes files.** `test_script.sh` runs `make clean`, overwrites `config.txt`, deletes that file during cleanup, and removes its designated temporary directories and log files. Run it only in a disposable copy of the project.

## Architecture

```text
                  +----------------+
                  |  fss_console   |
                  +-------+--------+
                          |
                     Named pipes
                          |
                  +-------v--------+
                  |  fss_manager   |
                  | inotify, queue,|
                  | worker control |
                  +-------+--------+
                          |
                     fork() / exec()
                          |
                  +-------v--------+
                  |   fss_worker   |
                  +----------------+
                    Reports via pipe
```

| Component | Responsibility |
| --- | --- |
| `fss_manager` | Loads configuration, watches source directories, handles console commands, and manages workers and queued tasks. |
| `fss_worker` | Copies or deletes files and reports execution results to the manager. |
| `fss_console` | Sends commands to the manager and displays its responses. |
| `sync_info_mem_store` | Stores monitored source/destination pairs and synchronization information in memory. |
| `sync_task_queue` | Queues synchronization tasks when workers are busy. |
| `fss_script.sh` | Lists directory information from the manager log or purges a specified path. |

## Technologies

- C (C99) and GCC
- Linux and the `inotify` filesystem API
- POSIX processes, signals, `select()`, and named pipes (FIFOs)
- GNU Make
- Bash and GNU awk (`gawk`) for the log utility

## Requirements

- Linux
- GCC
- GNU Make
- Bash
- GNU awk (`gawk`) to use the listing commands in `fss_script.sh`

The manager relies on Linux-specific APIs and is not intended to run natively on Windows or macOS.

## Build and run

The included [`config.txt`](./config.txt) contains two example source/destination pairs. Create the listed directories before starting the manager:

```bash
mkdir -p /tmp/src1 /tmp/dst1 /tmp/src2 /tmp/dst2
make
```

Start the manager in one terminal:

```bash
./fss_manager -l manager.log -c config.txt -n 2
```

Start the console in a second terminal, from the project directory:

```bash
./fss_console -l console.log
```

The manager starts an initial synchronization for each configured pair. Keep both processes running while using the console.

To shut down the manager, enter this command in the console:

```text
shutdown
```

The Makefile also provides `make run`, which starts the manager with `config.txt`, `manager.log`, and a worker limit of 2.

## Configuration

Each non-empty line in the configuration file contains a source directory followed by its destination directory, separated by whitespace:

```text
/path/to/source /path/to/destination
```

Create the directories before starting the manager. Update `config.txt` with paths appropriate for your machine. Paths containing whitespace are not supported by the current configuration format.

## Console commands

Enter commands at the `fss_console` prompt. Use the same source path as in `config.txt`.

| Command | Description |
| --- | --- |
| `add <source> <destination>` | Add a directory pair and start monitoring it. |
| `cancel <source>` | Stop monitoring a source directory. |
| `status <source>` | Show the monitoring status, target, last sync time, and error count. |
| `sync <source>` | Request a full synchronization for a monitored source. |
| `shutdown` | Shut down the manager after active work finishes. |
| `exit` or `quit` | Exit the console client. |

Example:

```text
fss> status /tmp/src1
fss> sync /tmp/src1
fss> cancel /tmp/src1
fss> shutdown
```

## Log utility

Use the manager log to list configured directories and their status:

```bash
bash fss_script.sh -p manager.log -c listAll
bash fss_script.sh -p manager.log -c listMonitored
bash fss_script.sh -p manager.log -c listStopped
```

The `purge` command is destructive; see [Important safety notes](#important-safety-notes) before using it.

## Demo script

`test_script.sh` is a manual smoke-test/demo script, not an automated test suite. See [Important safety notes](#important-safety-notes) before running it.

## Limitations

- Full synchronization handles regular files in the top-level source directory; recursive directory synchronization is not implemented.
- Hidden files and directories are skipped during full synchronization.
- Directory monitoring depends on Linux `inotify`.
- The included demo covers a basic workflow; broader automated unit and integration test coverage is not included.

## Project background

FSS was originally developed as an academic systems-programming project. It demonstrates practical use of Linux process management, inter-process communication, filesystem monitoring, and custom data structures in C.


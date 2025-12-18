# MiniShell – Unix Command Interpreter in C

## 📌 Description
This project consists of the implementation of a **MiniShell**, a Unix-like command interpreter developed in **C**.  
The shell reads command lines from standard input, interprets them and executes them using low-level Unix system calls.

The project was developed as part of the **Operating Systems** course and focuses on process management, inter-process communication, redirections and signal handling in a Unix environment.

---

## 🛠️ Technologies
- C
- Linux / Unix
- POSIX system calls: `fork`, `execvp`, `wait`, `pipe`, `dup`, `open`, `creat`, `signal`
- Makefile

---

## ⚙️ Implemented Features

### Command execution
- Execution of external commands using `fork` and `execvp`
- Argument handling and command parsing

### Pipelines
- Support for pipelines using `|`
- Proper connection of standard input/output between commands

### Redirections
- Input redirection `< file`
- Output redirection `> file`
- Error redirection `>& file`

### Background execution
- Asynchronous execution using `&`
- Background process tracking and `bgpid` management

### Internal commands
Implemented directly inside the shell:
- `cd [directory]`
- `umask [value]`
- `limit [resource [max]]`
- `set [variable [value...]]`

### Environment variables and substitutions
- `~` expansion (home directory)
- `$VARIABLE` environment variable substitution
- Special shell variables:
  - `prompt`
  - `mypid`
  - `bgpid`
  - `status`

### Signal handling
- The shell ignores `SIGINT` and `SIGQUIT`
- Foreground processes keep default signal behavior
- Background processes are protected from terminal signals

---

## ⚠️ Not Implemented

- **Filename expansion (wildcards `?`)**

All features required by the specification were implemented **except filename expansion**, which consists of expanding wildcard patterns to matching filenames in the current directory.

This limitation is explicitly acknowledged and documented.

---

## 📚 What I Learned
- Process creation and management in Unix
- Inter-process communication using pipes
- File descriptor manipulation and I/O redirection
- Signal handling and process control
- Implementation of built-in shell commands
- Working with low-level system calls in C
- Structuring a non-trivial systems programming project

---

## 🚀 How to Build and Run

```bash
make
./msh

# Custom Shell

A fully-featured custom shell implementation in C that supports built-in commands, external program execution, piping, redirection, job control, command history, and signal handling.

## Features

### Core Features
- ✅ **Command Parsing**: Handles multiple arguments, quoted strings, and escape characters
- ✅ **Built-in Commands**: `cd`, `pwd`, `mkdir`, `touch`, `rm`, `ls`, `echo`, `exit`
- ✅ **External Commands**: Execute external programs using `fork()` and `exec()`
- ✅ **Path Support**: Both relative and absolute paths
- ✅ **Piping**: Support for command pipelines using `|`
- ✅ **Redirection**: Input (`<`), output (`>`), and append (`>>`) redirection
- ✅ **Background Processes**: Run commands in background with `&`
- ✅ **Job Control**: Manage background and foreground processes
- ✅ **Command History**: Track and display command history
- ✅ **Signal Handling**: Proper handling of Ctrl+C (SIGINT) and Ctrl+Z (SIGTSTP)
- ✅ **Error Handling**: Graceful error handling with informative messages

### Advanced Features
- ✅ **Job Management**: `jobs`, `fg`, `bg` commands for process control
- ✅ **Process Groups**: Proper process group management for signal handling
- ✅ **Terminal Control**: Foreground/background process group switching

## Building

### Prerequisites
- GCC compiler
- Make utility
- **Unix-like operating system** (Linux, macOS, WSL)
  - ⚠️ **Note**: This shell uses Unix-specific system calls (`fork()`, `execvp()`, etc.) and will **not compile on native Windows**. Use WSL (Windows Subsystem for Linux), a Linux VM, or a Linux/macOS system.

### Compilation

```bash
make
```

This will create the executable in the `build/` directory.

### Clean Build

```bash
make clean
make
```

## Usage

### Running the Shell

```bash
./build/shell
```

Or use the make target:

```bash
make run
```

### Exiting the Shell

Type `exit` or press Ctrl+D (EOF).

## Built-in Commands

### `cd [directory]`
Change the current directory. If no directory is specified, changes to HOME.

```bash
cd /usr/bin
cd ../
cd ~
```

### `pwd`
Print the current working directory.

### `mkdir <directory> [directory2] ...`
Create one or more directories.

```bash
mkdir test
mkdir dir1 dir2 dir3
```

### `touch <file> [file2] ...`
Create one or more empty files.

```bash
touch file.txt
touch a.txt b.txt c.txt
```

### `rm <file> [file2] ...`
Remove one or more files.

```bash
rm file.txt
rm a.txt b.txt
```

### `ls [options] [directory]`
List directory contents. Supports `-a` (all files) and `-l` (long format) options.

```bash
ls
ls -a
ls -l
ls -la /usr/bin
```

### `echo [arguments]`
Print arguments to stdout.

```bash
echo Hello World
echo "Hello World"
```

### `exit [code]`
Exit the shell with optional exit code (default: 0).

### `jobs`
List all background and stopped jobs.

### `fg <job_id>`
Bring a background or stopped job to the foreground.

```bash
fg 1
```

### `bg <job_id>`
Continue a stopped job in the background.

```bash
bg 1
```

### `history`
Display command history.

## Advanced Usage

### Piping

Chain multiple commands together:

```bash
ls -l | grep ".txt"
cat file.txt | wc -l
ps aux | grep firefox
```

### Redirection

#### Input Redirection (`<`)
Read input from a file:

```bash
wc -l < file.txt
sort < unsorted.txt
```

#### Output Redirection (`>`)
Write output to a file (overwrites existing file):

```bash
ls > output.txt
echo "Hello" > greeting.txt
```

#### Append Redirection (`>>`)
Append output to a file:

```bash
echo "New line" >> file.txt
date >> log.txt
```

### Combined Redirection

```bash
sort < input.txt > output.txt
grep "error" < log.txt >> errors.txt
```

### Background Processes

Run commands in the background using `&`:

```bash
sleep 10 &
find / -name "*.txt" > results.txt &
```

The shell will display the job number and PID:
```
[1] 12345
```

### Quoted Strings

Handle spaces and special characters:

```bash
echo "Hello World"
echo 'Single quotes work too'
mkdir "My Directory"
touch "file with spaces.txt"
```

### Escape Characters

Use backslash to escape special characters:

```bash
echo "Line 1\nLine 2"
echo "Quote: \"Hello\""
echo "Path: /usr/bin"
```

Supported escape sequences:
- `\n` - Newline
- `\t` - Tab
- `\\` - Backslash
- `\"` - Double quote
- `\'` - Single quote

### Signal Handling

- **Ctrl+C (SIGINT)**: Interrupts the foreground process
- **Ctrl+Z (SIGTSTP)**: Stops the foreground process (can be resumed with `fg` or `bg`)

## Project Structure

```
custom shell/
├── include/
│   └── shell.h          # Header file with all declarations
├── src/
│   ├── shell.c          # Main shell loop and initialization
│   ├── parser.c         # Command parsing (quotes, escape chars)
│   ├── executor.c       # Command execution (builtin, external, pipes)
│   ├── builtins.c       # Built-in command implementations
│   ├── jobs.c           # Job control functions
│   ├── history.c        # Command history management
│   └── signals.c        # Signal handling
├── build/               # Build output directory (generated)
├── Makefile            # Build configuration
└── README.md           # This file
```

## Implementation Details

### Process Management
- Uses `fork()` to create child processes
- Uses `execvp()` for external command execution
- Proper process group management for signal handling
- Foreground/background process group switching

### Command Parsing
- Handles single and double quotes
- Supports escape characters
- Tokenizes commands and arguments
- Detects pipes, redirections, and background operators

### Job Control
- Tracks background and stopped processes
- Maintains job IDs and states
- Supports foreground/background switching
- Automatic cleanup of completed jobs

### Signal Handling
- SIGINT (Ctrl+C): Interrupts foreground processes
- SIGTSTP (Ctrl+Z): Stops foreground processes
- SIGCHLD: Reaps zombie processes and updates job status

## Limitations

- No tab completion
- No command aliasing
- No environment variable expansion (except `$HOME` for `cd`)
- No wildcard expansion (`*`, `?`)
- History navigation with arrow keys not implemented (use `history` command)

## Testing

### Basic Commands
```bash
pwd
cd /tmp
mkdir test_shell
cd test_shell
touch file1.txt file2.txt
ls
rm file1.txt
echo "Hello from custom shell"
```

### Piping
```bash
ls -l | head -5
cat /etc/passwd | grep root
```

### Redirection
```bash
echo "Test" > test.txt
cat test.txt
echo "Append" >> test.txt
cat < test.txt
```

### Background Jobs
```bash
sleep 5 &
jobs
fg 1
```

### History
```bash
history
```

## Troubleshooting

### Build Errors
- Ensure GCC and Make are installed
- Check that you're on a Unix-like system
- Verify all source files are present

### Runtime Errors
- External commands must be in PATH
- Check file permissions for redirection
- Ensure proper signal handling (may require terminal setup)

## License

This project is provided as-is for educational purposes.

## Author

Custom Shell Implementation - OS Project


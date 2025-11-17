# Quick Start Guide

## Building the Shell

1. **Ensure you're on a Unix-like system** (Linux, macOS, or WSL on Windows)

2. **Navigate to the project directory**:
   ```bash
   cd "custom shell"
   ```

3. **Build the shell**:
   ```bash
   make
   ```

4. **Run the shell**:
   ```bash
   ./build/shell
   ```

   Or use:
   ```bash
   make run
   ```

## First Steps

Once the shell is running, try these commands:

```bash
# See where you are
pwd

# List files
ls

# Create a test directory
mkdir test_shell
cd test_shell

# Create a file
touch hello.txt
echo "Hello from custom shell!" > hello.txt

# View the file
cat hello.txt

# Try piping
ls | grep "hello"

# Try redirection
ls > files.txt
cat files.txt

# Run a background job
sleep 5 &

# Check jobs
jobs

# View history
history

# Exit
exit
```

## Troubleshooting

### Build Errors

**Problem**: `fork` or `execvp` not found
- **Solution**: You're likely on native Windows. Use WSL or a Linux system.

**Problem**: `make: command not found`
- **Solution**: Install make: `sudo apt-get install build-essential` (Linux) or use Xcode Command Line Tools (macOS)

**Problem**: Permission denied
- **Solution**: Make sure you have write permissions in the directory

### Runtime Issues

**Problem**: Commands not found
- **Solution**: External commands must be in your PATH. Built-in commands (cd, ls, etc.) should always work.

**Problem**: Signal handling not working
- **Solution**: Ensure you're running in a proper terminal (not an IDE terminal). Some IDEs don't properly forward signals.

## Next Steps

- Read `README.md` for full documentation
- Check `EXAMPLES.md` for usage examples
- Explore the source code in `src/` directory


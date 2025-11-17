# Custom Shell - Usage Examples

This document provides practical examples of using the custom shell.

## Basic Commands

### Navigation
```bash
# Print current directory
pwd

# Change to home directory
cd ~
cd

# Change to specific directory
cd /usr/bin
cd ../

# Change to relative path
cd Documents/projects
```

### File Operations
```bash
# Create directories
mkdir test
mkdir dir1 dir2 dir3
mkdir -p nested/dir/structure

# Create files
touch file.txt
touch a.txt b.txt c.txt

# List files
ls
ls -a          # Show hidden files
ls -l          # Long format
ls -la         # Both options

# Remove files
rm file.txt
rm a.txt b.txt
```

### Text Output
```bash
# Echo text
echo Hello World
echo "Hello World"
echo 'Single quotes work too'
```

## Piping Examples

### Basic Piping
```bash
# Count lines in a file
cat file.txt | wc -l

# Search for text
cat file.txt | grep "search term"

# Sort output
ls | sort

# Multiple pipes
cat file.txt | grep "error" | wc -l
```

### Advanced Piping
```bash
# Find and process
find . -name "*.txt" | xargs wc -l

# Filter and format
ps aux | grep firefox | awk '{print $2}'

# Chain multiple commands
ls -l | head -10 | tail -5
```

## Redirection Examples

### Output Redirection
```bash
# Save output to file (overwrites)
ls > output.txt
echo "Hello" > greeting.txt

# Append to file
echo "Line 2" >> output.txt
date >> log.txt

# Redirect both stdout and stderr
command > output.txt 2>&1
```

### Input Redirection
```bash
# Read from file
wc -l < file.txt
sort < unsorted.txt

# Combined with other commands
grep "pattern" < input.txt
```

### Combined Redirection
```bash
# Sort input and save output
sort < input.txt > output.txt

# Filter and save
grep "error" < log.txt > errors.txt

# Append filtered results
grep "warning" < log.txt >> warnings.txt
```

## Background Processes

### Running Commands in Background
```bash
# Run command in background
sleep 10 &

# Long-running process
find / -name "*.txt" > results.txt &

# Multiple background jobs
sleep 5 &
sleep 10 &
sleep 15 &
```

### Job Management
```bash
# List all jobs
jobs

# Output example:
# [1] 12345 Running sleep 10
# [2] 12346 Stopped find / -name "*.txt"

# Bring job to foreground
fg 1

# Continue stopped job in background
bg 2
```

## Quoted Strings

### Handling Spaces
```bash
# Create directory with spaces
mkdir "My Directory"
mkdir 'Another Directory'

# Create file with spaces
touch "file with spaces.txt"

# Echo with spaces
echo "Hello World"
```

### Escape Characters
```bash
# Newline
echo "Line 1\nLine 2"

# Tab
echo "Column1\tColumn2"

# Quotes
echo "He said \"Hello\""
echo 'She said \'Hi\''

# Backslash
echo "Path: /usr/bin"
```

## Signal Handling

### Interrupting Processes
```bash
# Start a long-running process
sleep 100

# Press Ctrl+C to interrupt
# The process will be terminated
```

### Suspending Processes
```bash
# Start a process
sleep 100

# Press Ctrl+Z to suspend
# Process will be stopped

# Resume in foreground
fg

# Or resume in background
bg
```

## Command History

### Viewing History
```bash
# Show all commands
history

# Output:
#     1  pwd
#     2  cd /tmp
#     3  mkdir test
#     4  ls
#     5  history
```

## Complex Examples

### File Processing Pipeline
```bash
# Find all .txt files, count lines, sort, and save
find . -name "*.txt" | xargs wc -l | sort -n > line_counts.txt
```

### Log Analysis
```bash
# Extract errors from log file
grep "ERROR" < app.log | sort | uniq > errors.txt

# Count unique errors
grep "ERROR" < app.log | sort | uniq | wc -l
```

### Background Processing
```bash
# Process files in background
for file in *.txt; do
    process_file "$file" > "output_$file" &
done

# Check job status
jobs

# Wait for specific job
fg 1
```

### Combined Operations
```bash
# Create directory, files, and list them
mkdir test_dir && cd test_dir && touch file1.txt file2.txt && ls -l

# Search and save results
grep "pattern" < input.txt | sort | uniq > results.txt &

# Monitor background job
jobs
fg 1
```

## Error Handling

### Invalid Commands
```bash
# Non-existent command
invalid_command
# Output: Error: Command 'invalid_command' not found

# Invalid path
cd /nonexistent/path
# Output: cd: No such file or directory
```

### File Operations
```bash
# Remove non-existent file
rm nonexistent.txt
# Output: rm: No such file or directory

# Create file in non-existent directory
touch /invalid/path/file.txt
# Output: Error message
```

## Tips and Best Practices

1. **Use quotes for filenames with spaces**
   ```bash
   touch "my file.txt"  # Correct
   touch my file.txt    # Creates two files
   ```

2. **Combine commands with pipes for efficiency**
   ```bash
   ls | grep ".txt" | wc -l  # Count .txt files
   ```

3. **Use background jobs for long operations**
   ```bash
   find / -name "*.log" > logs.txt &  # Don't block terminal
   ```

4. **Check job status regularly**
   ```bash
   jobs  # See what's running
   ```

5. **Use history to repeat commands**
   ```bash
   history  # Find command number
   # Then manually retype or use history navigation
   ```

6. **Redirect errors when needed**
   ```bash
   command > output.txt 2>&1  # Redirect both stdout and stderr
   ```


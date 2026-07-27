# Calender v1.0 for Linux & Windows

Support both `Command Line Interface` and `Graphical User Interface`
## Basic usage

```bash
# For windows
cd build/Debug 
# For linux
cd build

# GUI
./calender_gui

# CLI
./calender [-v | --version] [-h | --help] <command> [<args>]
```

### These are common Calender commands used in various situations:
```bash
start and login
   run        Start calender and enter login page
   user       See current logined account

manage tasks
   addtask    Add task to calender of current user
   showtask   Show tasks of certain criteria
   deltask    Delete task of certain task id

quit
   quit       Quit calender server

See './calender help <command>' to read about a specific subcommand.
```
### Command mode
   While server is running, run `./calender` without argument \
   to enter command mode, which supports continuous interation and times out after 60 seconds.

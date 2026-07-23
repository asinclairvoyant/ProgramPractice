# Calender v1.0 for Linux & Windows

Use command line interface.
## Basic usage

```bash
# For windows
cd build/Debug 
# For linux
cd build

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
//if you have lots of commands to input you can use Command mode
	input "./calender" to open Command mode

# hw1-sdi2100172 (AM:1115202100172 Ονομ/υμο: Γέωργιος Σκούρας)


## Overview
This project implements a **File Synchronization System (FSS)** that allows monitoring, synchronization, and management of directories and files. The system consists of multiple components that work together to handle file synchronization tasks, monitor changes in directories, and provide a console interface for user interaction.


## Components

### 1. **fss_manager**
- **What it does**: Acts as the brain of the system, managing synchronization tasks, workers, and directory monitoring.
  - Reads configuration files to initialize sync tasks.
  - Spawns worker processes to handle file operations.
  - Monitors directories using `inotify` for changes like new files, edits, or deletions.
  - Talks to the console through named pipes (`fss_in` and `fss_out`).
  - Keeps a log of everything it does.

### 2. **fss_worker**
- **What it does**: A helper process that takes care of specific file sync tasks.
  - Handles file operations like copying, modifying, or deleting based on the task type.
  - Reports back to the manager with the task status.
  - Deals with errors and creates detailed reports.

### 3. **fss_console**
- **What it does**: A console interface to interact with the system.
  - Lets you send commands to the manager (like `add`, `cancel`, `status`, `sync`, or `shutdown`).
  - Displays responses from the manager.
  - Logs all commands and responses for reference.

### 4. **fss_script.sh**
- **What it does**: A handy script for managing logs and directories.
  - Lists all monitored directories, stopped ones, and their statuses.
  - Helps clean up specific files or directories.

### 5. **sync_info_mem_store**
- **What it does**: Keeps track of sync information in memory.
  - Stores details like source/target directories, last sync time, and error counts.
  - Uses a linked list to manage multiple sync tasks.

### 6. **sync_task_queue**
- **What it does**: A queue for organizing sync tasks.
  - Adds tasks to the queue and processes them in order.
  - Makes sure tasks are handled one at a time, in the right sequence.

---

## How to RUN


### Build Instructions

0. Note: Be sure you have the directories and files created beforehand and change the config.txt accordingly (for example):
    ```bash
    mkdir -p /tmp/src1 /tmp/dst1 

1. Compile the project using `make`:
   ```bash
   make clean 
   make
   ```


2. In the first terminal start the `fss_mananger`:
  - The line can be modified in the MAKEFILE
   ```bash
   make or make all  
   ```


3. In the second terminal start the `fss_console`:
  - The console_log.log will be created automatically 
    ```bash
    ./fss_console -l console_log.log
    ```

4. (Optional) Open a third terminal and test the `fss_script`:
  - The manager.log will be created automatically after do the previous steps 
    ```bash
    bash fss_script.sh -p manager.log -c listAll

5. TEST

6. (Optional) I created a simple `test_script` to demonstrate a basic run of the program. You can execute it to quickly see how the system operates:
  ```bash
  bash test_script.sh
  ```


## Notes 
I could not test for all the problems the programm may have
Also did not have the time chnage the format and change/add more comments or delete unnecessary things that in the end was not used and maybe some debugging messages 

Side note: I like how the README came out 

#!/bin/bash


# Function to show usage instructions
usage() { 
  cat <<EOF
Usage: $0 -p <path> -c <command> 
Commands:
  listAll       - Shows all directories and their last sync + status + details
  listMonitored - Shows directories currently being monitored
  listStopped   - Shows directories that stopped being monitored
  purge         - Deletes the file or directory you specify with <path>
EOF
  exit 1
}

# Initialize variables for the path and command
path=""
cmd=""

# Parse command-line arguments
while getopts "p:c:" opt; do
  case $opt in
    p) path="$OPTARG" ;;  # Save the path (log file or directory to purge)
    c) cmd="$OPTARG" ;;   # Save the command (what you want to do)
    *) usage ;;           # If something's wrong, show usage info
  esac
done

# Make sure both path and command are provided
[[ -z "$path" || -z "$cmd" ]] && usage

# Handle commands like listAll, listMonitored, and listStopped
if [[ "$cmd" =~ ^list(All|Monitored|Stopped)$ ]]; then
  # Check if the log file exists and is readable
  [[ ! -r "$path" ]] && { echo "Can't read log: $path"; exit 1; }

  # Use awk to process the log file
  awk -v cmd="$cmd" '
    BEGIN {
      PROCINFO["sorted_in"] = "@ind_str_asc"  # Sort output alphabetically
    }
    /Added sync info:/ {
      # Match lines like "Added sync info: SRC -> TGT"
      if (match($0, /Added sync info: ([^ ]+) -> ([^ ]+)/, m)) {
        target[m[1]] = m[2]  # Save the target directory
        active[m[1]] = 1     # Mark it as active
      }
    }
    /Monitoring stopped for/ {
      # Match lines like "Monitoring stopped for SRC"
      if (match($0, /Monitoring stopped for ([^ ]+)/, m)) {
        active[m[1]] = 0  # Mark it as stopped
      }
    }
    /Report:/ {
      # Match report lines to extract timestamp, source, status, and details
      if (match($0,
          /\[([0-9-]+ [0-9:]+)\]:.*SRC=([^ ]+).*STATUS=([^ ]+).*DETAILS=[[:space:]]*([^ ](.*?)) ERR_COUNT/,
          m)) {
        last_time[m[2]] = m[1]  # Save the timestamp as last sync time
        status[m[2]]    = m[3]  # Save the status (e.g., SUCCESS, ERROR)
        details[m[2]]   = m[4]  # Save additional details
      }
    }
    END {
      # Loop through all sources and print their info
      for (s in target) {
        t  = target[s]  # Get the target directory
        lt = (s in last_time ? last_time[s] : "N/A")  # Last sync time or N/A
        st = (s in status    ? status[s]    : "N/A")  # Status or N/A
        dt = (s in details   ? details[s]   : "N/A")  # Details or N/A
        # Print based on the command
        if (cmd=="listAll" ||
            (cmd=="listMonitored" && active[s]==1) ||
            (cmd=="listStopped"   && active[s]==0)) {
          printf("%s -> %s [Last Sync: %s] [%s] %s\n", s, t, lt, st, dt)
        }
      }
    }
  ' "$path"
  exit 0
fi

# Handle the purge command
if [[ "$cmd" == "purge" ]]; then
  # Check if the file or directory exists
  if [[ -e "$path" ]]; then
    echo "Deleting: $path"  # Tell the user what's being deleted
    rm -rf -- "$path"  # Delete it (be careful with rm -rf! or we are fucked)
    echo "Done!"  # Confirm the deletion
    exit 0
  else
    echo "Error: Not found: $path" >&2  # Show an error if it doesn't exist
    exit 1
  fi
fi

# If the command isn't valid, show usage instructions
usage
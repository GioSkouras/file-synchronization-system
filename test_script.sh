#!/bin/bash
set -e

#  Cleanup from previous runs
make clean
rm -rf /tmp/fss_test{1,2} /tmp/fss_back{1,2} manager.log console.log fss_in fss_out
make all
# Create folders and config file
mkdir -p /tmp/fss_test1 /tmp/fss_test2 /tmp/fss_back1 /tmp/fss_back2
cat > config.txt <<EOF
/tmp/fss_test1 /tmp/fss_back1
/tmp/fss_test2 /tmp/fss_back2
EOF

#  Write  files
echo "hello1" > /tmp/fss_test1/file1.txt
echo "hello2" > /tmp/fss_test2/file2.txt

# Start manager 
./fss_manager -l manager.log -c config.txt -n 2 &
MGR=$!
sleep 1

#  Open console in the background 
exec 3<> >(./fss_console -l console.log)    #
exec 4<&3                                 

# Test FULL sync with inotify
echo "sync /tmp/fss_test1" >&3
sleep 1

# Test ADDED: modify the file
echo "world1" >> /tmp/fss_test1/file1.txt
sleep 1   # inotify will trigger ADDED/MODIFIED

# Test DELETED: delete the file
rm /tmp/fss_test2/file2.txt
sleep 1

# Stop monitoring
echo "cancel /tmp/fss_test1" >&3
sleep 1

#  Shutdown
echo "shutdown" >&3
sleep 1
kill $MGR 2>/dev/null || true

#  Display results
echo; echo "=== MANAGER LOG ==="
cat manager.log
echo; echo "=== CONSOLE LOG ==="
cat console.log

#  Cleanup
rm -rf /tmp/fss_test{1,2} /tmp/fss_back{1,2} fss_in fss_out config.txt
echo; echo "=== TEST COMPLETED ==="
make clean
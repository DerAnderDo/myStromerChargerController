#!/bin/bash

# compile
g++ main.cpp -o myStromer -lcurl -std=c++17

# Move to target device
scp myStromer root@192.168.178.3:/home/andi/services/myStromer

rm main

#!/bin/bash

# g++ -o main main.cpp -fprofile-arcs -ftest-coverage -g

scp -r root@10.9.100.12:/data/cover/*  /mnt/c/WORK/12-BTM/001-Develop/00-APP/btm_trdp_app/build/CMakeFiles/btm_service.dir/src/

arm-poky-linux-gnueabi-gcov *

#lcov --rc lcov_branch_coverage=1 --capture --directory ./ --output-file generated.info
lcov --rc lcov_branch_coverage=1 --capture --gcov-tool=arm-poky-linux-gnueabi-gcov --directory ./ --output-file generated.info

genhtml generated.info --branch-coverage --output-directory ./

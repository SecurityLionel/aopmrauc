#!/bin/bash
if [ $# -ne 1 ]; then
	echo "we need a paramter"
	exit 1
fi

n=$1
for ((i=0; i<n; i++)); do
	./dbcnt $i 0 1
done

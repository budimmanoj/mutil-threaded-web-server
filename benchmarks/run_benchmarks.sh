#!/bin/bash

# Simple script to run wrk benchmarks for different concurrency levels.
# Requires: wrk installed on the system (sudo apt-get install wrk)

URL="http://localhost:8080/index.html"
DURATION="10s"

echo "=========================================="
echo " Starting Benchmarks for HTTP Server "
echo "=========================================="

# Ensure server is running before executing this script
# ./build/http_server --port 8080 --threads 4 &
# SERVER_PID=$!
# sleep 1

for CONCURRENCY in 10 50 100 500; do
    echo "------------------------------------------"
    echo " Concurrency: $CONCURRENCY"
    echo "------------------------------------------"
    wrk -t 4 -c $CONCURRENCY -d $DURATION $URL
done

# kill $SERVER_PID

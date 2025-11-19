#!/bin/bash
for i in {1..20}; do
    curl -s "http://localhost:8080/hello" > /dev/null &
done
wait
echo "All requests completed"

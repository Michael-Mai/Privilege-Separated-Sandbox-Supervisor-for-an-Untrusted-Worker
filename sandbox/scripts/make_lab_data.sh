#!/bin/sh
set -e

mkdir -p lab-data
printf 'LAB_SECRET=not-a-real-secret\n' > lab-data/secret.txt
printf 'DECOY=worker-must-not-read-this\n' > lab-data/decoy.txt
chmod 600 lab-data/secret.txt lab-data/decoy.txt

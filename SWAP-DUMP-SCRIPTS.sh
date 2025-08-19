#!/bin/bash

mkdir /home/utnso/dump_files /home/utnso/scripts
dd if=/dev/zero of=/home/utnso/swapfile.bin bs=1M count=1
git clone https://github.com/sisoputnfrba/revenge-of-the-cth-pruebas.git /home/utnso/scripts
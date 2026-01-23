#!/bin/bash

rm -rf build/

echo "Создаём новую сборку с GCC..."
mkdir build
cd build
CC=gcc CXX=g++ cmake ..
make
echo "Готово! Файлы в ./build/"
echo "Результат сборки"
ls -la
echo "Перейди в ./build и запусти ./instehtestapp.sh для проверки"

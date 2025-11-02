#!/bin/bash
# Скрипт для установки необходимых зависимостей

echo "Установка зависимостей для проекта вычисления π методом Монте-Карло"
echo ""

# Проверка и установка MPI
if ! command -v mpicc &> /dev/null; then
    echo "Установка MPI..."
    sudo apt-get update
    sudo apt-get install -y openmpi-bin libopenmpi-dev
else
    echo "MPI уже установлен"
fi

# Проверка и установка Python библиотек
if ! python3 -c "import matplotlib" &> /dev/null; then
    echo "Установка Python библиотек..."
    sudo apt-get install -y python3-matplotlib python3-numpy
else
    echo "Python библиотеки уже установлены"
fi

echo ""
echo "Установка завершена!"


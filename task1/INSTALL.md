# Инструкция по установке и запуску

## Быстрая установка

Запустите скрипт установки (требуются права sudo):

```bash
./setup.sh
```

Или установите вручную:

```bash
# Установка MPI
sudo apt-get update
sudo apt-get install -y openmpi-bin libopenmpi-dev

# Установка Python библиотек
sudo apt-get install -y python3-matplotlib python3-numpy
```

## Проверка установки

После установки проверьте:

```bash
# Проверка MPI
mpicc --version
mpirun --version

# Проверка Python библиотек
python3 -c "import matplotlib; import numpy; print('OK')"
```

## Компиляция и запуск

```bash
# Компиляция
make

# Тестовый запуск (4 процесса, 1 миллион точек)
mpirun -np 4 ./monte_carlo_pi 1000000

# Построение графиков
python3 plot_results.py
```

## Если возникают проблемы

1. Убедитесь, что все зависимости установлены
2. Проверьте, что MPI доступен: `which mpicc`
3. Проверьте права на выполнение: `chmod +x monte_carlo_pi`


#!/usr/bin/env python3
"""
Скрипт для построения графиков времени выполнения, ускорения и эффективности
для алгоритма Кэннона умножения матриц
"""

import subprocess
import re
import matplotlib.pyplot as plt
import numpy as np

# Размеры матриц для тестирования
MATRIX_SIZES = [100, 200, 500, 1000, 2000]

# Количество процессов для тестирования (должны быть полными квадратами)
PROCESSES = [1, 4, 9, 16]

PROGRAM_NAME = "matrix_mult"

def run_experiment(num_processes, matrix_size):
    """Запускает эксперимент и возвращает время выполнения"""
    cmd = ['mpirun', '--oversubscribe', '-np', str(num_processes), 
           './' + PROGRAM_NAME, str(matrix_size)]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
        
        # Извлечение времени выполнения из stderr
        for line in result.stderr.split('\n'):
            if 'TIME=' in line:
                match = re.search(r'TIME=([\d.]+)', line)
                if match:
                    return float(match.group(1))
        
        # Если не найдено в stderr, попробуем stdout
        match = re.search(r'Время выполнения: ([\d.]+) секунд', result.stdout)
        if match:
            return float(match.group(1))
            
        print(f"Ошибка: не удалось извлечь время для {num_processes} процессов, размер {matrix_size}")
        if result.stderr:
            print(f"stderr: {result.stderr[:200]}")
        return None
        
    except subprocess.TimeoutExpired:
        print(f"Время ожидания истекло для {num_processes} процессов, размер {matrix_size}")
        return None
    except Exception as e:
        print(f"Ошибка при запуске: {e}")
        return None

def collect_data():
    """Собирает данные для всех экспериментов"""
    data = {}
    
    print("Сбор данных для построения графиков...")
    print(f"Размеры матриц: {MATRIX_SIZES}")
    print(f"Количество процессов: {PROCESSES}")
    print()
    
    for size in MATRIX_SIZES:
        data[size] = {}
        print(f"Размер матрицы: {size}x{size}")
        
        for num_proc in PROCESSES:
            print(f"  Запуск с {num_proc} процессом(ами)...", end=' ', flush=True)
            time = run_experiment(num_proc, size)
            if time is not None:
                data[size][num_proc] = time
                print(f"{time:.6f} с")
            else:
                print("ОШИБКА")
        print()
    
    return data

def plot_performance_graphs(data):
    """Строит графики производительности"""
    
    # Создаем фигуру с тремя подграфиками
    fig, axes = plt.subplots(1, 3, figsize=(24, 8))
    
    # Увеличиваем расстояние между подграфиками
    plt.subplots_adjust(hspace=0.4, wspace=0.4, top=0.90, bottom=0.10, left=0.08, right=0.97)
    
    # Подготовка данных для графиков
    processes_array = np.array(PROCESSES)
    matrix_sizes_sorted = sorted(MATRIX_SIZES)
    
    # График 1: Время выполнения
    ax1 = axes[0]
    for size in matrix_sizes_sorted:
        if size not in data:
            continue
        times = []
        procs_used = []
        for num_proc in PROCESSES:
            if num_proc in data[size]:
                times.append(data[size][num_proc])
                procs_used.append(num_proc)
        
        if times:
            ax1.plot(procs_used, times, marker='o', linewidth=2, markersize=8, 
                    label=f'{size}×{size}')
    
    ax1.set_xlabel('Количество процессов', fontsize=12, labelpad=12)
    ax1.set_ylabel('Время выполнения (секунды)', fontsize=12, labelpad=12)
    ax1.set_title('Алгоритм Кэннона: Время выполнения', fontsize=13, fontweight='bold', pad=20, y=1.02)
    ax1.legend(fontsize=9, loc='upper right', ncol=2, framealpha=0.9, columnspacing=0.8)
    ax1.grid(True, alpha=0.3)
    ax1.set_xscale('log', base=2)
    ax1.tick_params(labelsize=10, pad=5)
    
    # График 2: Ускорение
    ax2 = axes[1]
    for size in matrix_sizes_sorted:
        if size not in data or 1 not in data[size]:
            continue
        base_time = data[size][1]
        speeds = []
        procs_used = []
        for num_proc in PROCESSES:
            if num_proc in data[size] and num_proc > 1:
                speedup = base_time / data[size][num_proc]
                speeds.append(speedup)
                procs_used.append(num_proc)
        
        if speeds:
            line = ax2.plot(procs_used, speeds, marker='s', linewidth=2, markersize=8, 
                    label=f'{size}×{size}')
            line_color = line[0].get_color()
            # Идеальное ускорение
            ideal_speeds = procs_used
            ax2.plot(procs_used, ideal_speeds, '--', alpha=0.3, linewidth=1, 
                    label=f'{size}×{size} (идеальное)', color=line_color)
    
    ax2.set_xlabel('Количество процессов', fontsize=12, labelpad=12)
    ax2.set_ylabel('Ускорение', fontsize=12, labelpad=12)
    ax2.set_title('Алгоритм Кэннона: Ускорение', fontsize=13, fontweight='bold', pad=20, y=1.02)
    ax2.legend(fontsize=9, loc='upper left', ncol=2, framealpha=0.9, columnspacing=0.8)
    ax2.grid(True, alpha=0.3)
    ax2.set_xscale('log', base=2)
    ax2.tick_params(labelsize=10, pad=5)
    
    # График 3: Эффективность
    ax3 = axes[2]
    for size in matrix_sizes_sorted:
        if size not in data or 1 not in data[size]:
            continue
        base_time = data[size][1]
        efficiencies = []
        procs_used = []
        for num_proc in PROCESSES:
            if num_proc in data[size] and num_proc > 1:
                speedup = base_time / data[size][num_proc]
                efficiency = speedup / num_proc
                efficiencies.append(efficiency)
                procs_used.append(num_proc)
        
        if efficiencies:
            ax3.plot(procs_used, efficiencies, marker='^', linewidth=2, markersize=8, 
                    label=f'{size}×{size}')
    
    ax3.set_xlabel('Количество процессов', fontsize=12, labelpad=12)
    ax3.set_ylabel('Эффективность', fontsize=12, labelpad=12)
    ax3.set_title('Алгоритм Кэннона: Эффективность', fontsize=13, fontweight='bold', pad=20, y=1.02)
    ax3.legend(fontsize=9, loc='lower right', ncol=2, framealpha=0.9, columnspacing=0.8)
    ax3.grid(True, alpha=0.3)
    ax3.set_xscale('log', base=2)
    ax3.set_ylim([0, 1.1])
    ax3.tick_params(labelsize=10, pad=5)
    
    # Сохранение графика
    output_file = 'performance_graphs.png'
    plt.savefig(output_file, dpi=300, bbox_inches='tight', facecolor='white', edgecolor='none', pad_inches=0.2)
    print(f"Графики сохранены в файл: {output_file}")

def print_results_table(data):
    """Выводит таблицу результатов"""
    print("\n" + "="*80)
    print("РЕЗУЛЬТАТЫ ЭКСПЕРИМЕНТОВ")
    print("="*80)
    
    for size in sorted(MATRIX_SIZES):
        if size not in data:
            continue
        print(f"\nРазмер матрицы: {size}×{size}")
        print("-" * 80)
        print(f"{'Процессы':<12} {'Время (с)':<15} {'Ускорение':<12} {'Эффективность':<15}")
        print("-" * 80)
        
        base_time = None
        if 1 in data[size]:
            base_time = data[size][1]
        
        for num_proc in PROCESSES:
            if num_proc not in data[size]:
                continue
            time = data[size][num_proc]
            speedup = ""
            efficiency = ""
            
            if base_time is not None and num_proc > 1:
                sp = base_time / time
                eff = sp / num_proc
                speedup = f"{sp:.2f}x"
                efficiency = f"{eff*100:.1f}%"
            
            print(f"{num_proc:<12} {time:<15.6f} {speedup:<12} {efficiency:<15}")

def main():
    """Основная функция"""
    print("="*80)
    print("АЛГОРИТМ КЭННОНА: ИЗМЕРЕНИЕ ПРОИЗВОДИТЕЛЬНОСТИ")
    print("="*80)
    print()
    
    # Сбор данных
    data = collect_data()
    
    # Построение графиков
    print("\nПостроение графиков...")
    plot_performance_graphs(data)
    
    # Вывод таблицы результатов
    print_results_table(data)
    
    print("\n" + "="*80)
    print("ГОТОВО!")
    print("="*80)

if __name__ == "__main__":
    main()


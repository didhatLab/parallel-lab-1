#!/usr/bin/env python3
"""
Скрипт для построения графиков времени выполнения, ускорения и эффективности
для трех алгоритмов умножения матрицы на вектор: по строкам, по столбцам, по блокам
"""

import subprocess
import re
import matplotlib.pyplot as plt
import numpy as np

# Размеры матриц для тестирования
MATRIX_SIZES = [500, 1000, 2000, 4000, 8000]

# Количество процессов для тестирования
PROCESSES = [1, 2, 4, 8]

# Типы алгоритмов
ALGORITHMS = {
    1: ("По строкам", "matrix_vector_rows"),
    2: ("По столбцам", "matrix_vector_columns"),
    3: ("По блокам", "matrix_vector_blocks")
}

def run_experiment(num_processes, matrix_size, algorithm):
    """Запускает эксперимент и возвращает время выполнения"""
    alg_name, prog_name = ALGORITHMS[algorithm]
    cmd = ['mpirun', '--oversubscribe', '-np', str(num_processes), 
           './' + prog_name, str(matrix_size)]
    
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
            
        print(f"Ошибка: не удалось извлечь время для {num_processes} процессов, размер {matrix_size}, алгоритм {algorithm}")
        if result.stderr:
            print(f"stderr: {result.stderr[:200]}")
        return None
        
    except subprocess.TimeoutExpired:
        print(f"Время ожидания истекло для {num_processes} процессов, размер {matrix_size}, алгоритм {algorithm}")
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
    print(f"Алгоритмы: {list(ALGORITHMS.values())}")
    print()
    
    for alg in ALGORITHMS.keys():
        data[alg] = {}
        print(f"Алгоритм: {ALGORITHMS[alg]}")
        
        for size in MATRIX_SIZES:
            data[alg][size] = {}
            print(f"  Размер матрицы: {size}x{size}")
            
            for np in PROCESSES:
                print(f"    Запуск с {np} процессом(ами)...", end=' ', flush=True)
                time = run_experiment(np, size, alg)
                if time is not None:
                    data[alg][size][np] = time
                    print(f"{time:.6f} с")
                else:
                    print("ОШИБКА")
            print()
    
    return data

def plot_performance_graphs(data):
    """Строит графики производительности"""
    
    # Создаем фигуру с подграфиками для каждого алгоритма
    fig, axes = plt.subplots(len(ALGORITHMS), 3, figsize=(24, 8 * len(ALGORITHMS)))
    
    # Увеличиваем расстояние между подграфиками (больше вертикальное расстояние)
    plt.subplots_adjust(hspace=0.6, wspace=0.4, top=0.96, bottom=0.08, left=0.10, right=0.97)
    
    if len(ALGORITHMS) == 1:
        axes = axes.reshape(1, -1)
    
    for alg_idx, alg in enumerate(ALGORITHMS.keys()):
        alg_name = ALGORITHMS[alg][0]
        
        # Подготовка данных для графиков
        times_by_size = {}
        for size in MATRIX_SIZES:
            times_by_size[size] = []
            for np in PROCESSES:
                if np in data[alg][size]:
                    times_by_size[size].append(data[alg][size][np])
                else:
                    times_by_size[size].append(None)
        
        # Вычисление ускорения и эффективности относительно 1 процесса
        speedups_by_size = {}
        efficiencies_by_size = {}
        
        for size in MATRIX_SIZES:
            speedups_by_size[size] = []
            efficiencies_by_size[size] = []
            time_seq = data[alg][size].get(1)
            
            if time_seq and time_seq > 0:
                for np in PROCESSES:
                    time_par = data[alg][size].get(np)
                    if time_par and time_par > 0:
                        speedup = time_seq / time_par
                        efficiency = speedup / np
                        speedups_by_size[size].append(speedup)
                        efficiencies_by_size[size].append(efficiency)
                    else:
                        speedups_by_size[size].append(None)
                        efficiencies_by_size[size].append(None)
            else:
                speedups_by_size[size] = [None] * len(PROCESSES)
                efficiencies_by_size[size] = [None] * len(PROCESSES)
        
        # График 1: Время выполнения
        ax1 = axes[alg_idx, 0]
        for size in MATRIX_SIZES:
            times = times_by_size[size]
            valid_np = [np for np, t in zip(PROCESSES, times) if t is not None]
            valid_times = [t for t in times if t is not None]
            if valid_times:
                ax1.plot(valid_np, valid_times, 'o-', linewidth=2, markersize=6, 
                        label=f'{size}x{size}')
        ax1.set_xlabel('Количество процессов', fontsize=10, labelpad=12)
        ax1.set_ylabel('Время выполнения (секунды)', fontsize=10, labelpad=12)
        ax1.set_title(f'{alg_name}: Время выполнения', fontsize=11, fontweight='bold', pad=20, y=1.02)
        ax1.legend(fontsize=8, loc='upper right', ncol=2, framealpha=0.9, columnspacing=0.8)
        ax1.grid(True, alpha=0.3)
        ax1.set_xscale('log', base=2)
        ax1.tick_params(labelsize=9, pad=5)
        
        # График 2: Ускорение
        ax2 = axes[alg_idx, 1]
        for size in MATRIX_SIZES:
            speedups = speedups_by_size[size]
            valid_np = [np for np, s in zip(PROCESSES, speedups) if s is not None]
            valid_speedups = [s for s in speedups if s is not None]
            if valid_speedups:
                ax2.plot(valid_np, valid_speedups, 's-', linewidth=2, markersize=6, 
                        label=f'{size}x{size}')
        # Линия идеального ускорения
        if len(PROCESSES) > 0:
            max_np = max(PROCESSES)
            ax2.plot([1, max_np], [1, max_np], 'r--', linewidth=1.5, label='Идеальное ускорение')
        ax2.set_xlabel('Количество процессов', fontsize=10, labelpad=12)
        ax2.set_ylabel('Ускорение', fontsize=10, labelpad=12)
        ax2.set_title(f'{alg_name}: Ускорение', fontsize=11, fontweight='bold', pad=20, y=1.02)
        ax2.legend(fontsize=8, loc='upper left', ncol=2, framealpha=0.9, columnspacing=0.8)
        ax2.grid(True, alpha=0.3)
        ax2.set_xscale('log', base=2)
        ax2.tick_params(labelsize=9, pad=5)
        
        # График 3: Эффективность
        ax3 = axes[alg_idx, 2]
        for size in MATRIX_SIZES:
            efficiencies = efficiencies_by_size[size]
            valid_np = [np for np, e in zip(PROCESSES, efficiencies) if e is not None]
            valid_effs = [e for e in efficiencies if e is not None]
            if valid_effs:
                ax3.plot(valid_np, valid_effs, '^-', linewidth=2, markersize=6, 
                        label=f'{size}x{size}')
        ax3.axhline(y=1.0, color='r', linestyle='--', linewidth=1.5, label='Идеальная эффективность')
        ax3.set_xlabel('Количество процессов', fontsize=10, labelpad=12)
        ax3.set_ylabel('Эффективность', fontsize=10, labelpad=12)
        ax3.set_title(f'{alg_name}: Эффективность', fontsize=11, fontweight='bold', pad=20, y=1.02)
        ax3.legend(fontsize=8, loc='lower right', ncol=2, framealpha=0.9, columnspacing=0.8)
        ax3.grid(True, alpha=0.3)
        ax3.set_xscale('log', base=2)
        ax3.set_ylim([0, 1.1])
        ax3.tick_params(labelsize=9, pad=5)
    
    # Сохранение графика без tight_layout, так как уже настроили subplots_adjust
    output_file = 'performance_graphs.png'
    plt.savefig(output_file, dpi=300, bbox_inches='tight', facecolor='white', edgecolor='none', pad_inches=0.2)
    print(f"Графики сохранены в файл: {output_file}")

def print_results_table(data):
    """Выводит таблицу результатов"""
    print("\n" + "="*100)
    print("РЕЗУЛЬТАТЫ ЭКСПЕРИМЕНТОВ")
    print("="*100)
    
    for alg in ALGORITHMS.keys():
        alg_name = ALGORITHMS[alg]
        print(f"\n{alg_name}:")
        print("-" * 100)
        
        for size in MATRIX_SIZES:
            print(f"\nРазмер матрицы: {size}x{size}")
            print(f"{'Процессы':<12} {'Время (с)':<15} {'Ускорение':<15} {'Эффективность':<15}")
            print("-" * 100)
            
            time_seq = data[alg][size].get(1)
            for np in PROCESSES:
                time = data[alg][size].get(np)
                if time is not None:
                    time_str = f"{time:.6f}"
                    if time_seq and time_seq > 0:
                        speedup = time_seq / time
                        efficiency = speedup / np
                        speedup_str = f"{speedup:.4f}"
                        eff_str = f"{efficiency:.4f}"
                    else:
                        speedup_str = "N/A"
                        eff_str = "N/A"
                    print(f"{np:<12} {time_str:<15} {speedup_str:<15} {eff_str:<15}")
                else:
                    print(f"{np:<12} {'N/A':<15} {'N/A':<15} {'N/A':<15}")

def print_conclusions(data):
    """Выводит выводы о быстродействии алгоритмов"""
    print("\n" + "="*100)
    print("ВЫВОДЫ О БЫСТРОДЕЙСТВИИ АЛГОРИТМОВ")
    print("="*100)
    
    for alg in ALGORITHMS.keys():
        alg_name = ALGORITHMS[alg]
        print(f"\n{alg_name}:")
        print("-" * 100)
        
        # Находим лучшие результаты для каждого размера
        for size in MATRIX_SIZES:
            times = [data[alg][size].get(np) for np in PROCESSES]
            valid_times = [(np, t) for np, t in zip(PROCESSES, times) if t is not None]
            
            if valid_times:
                best_time_pair = min(valid_times, key=lambda x: x[1])
                best_np, best_time = best_time_pair
                time_seq = data[alg][size].get(1)
                
                if time_seq and time_seq > 0:
                    max_speedup = time_seq / best_time
                    max_efficiency = max_speedup / best_np
                    print(f"  Размер {size}x{size}:")
                    print(f"    - Лучшее время: {best_time:.6f} с ({best_np} процессов)")
                    print(f"    - Максимальное ускорение: {max_speedup:.4f}x")
                    print(f"    - Эффективность при максимальном ускорении: {max_efficiency:.4f}")
    
    # Сравнение алгоритмов
    print("\nСРАВНЕНИЕ АЛГОРИТМОВ:")
    print("-" * 100)
    
    # Для каждого размера найдем лучший алгоритм
    for size in MATRIX_SIZES:
        best_alg = None
        best_time = float('inf')
        best_np = 0
        
        for alg in ALGORITHMS.keys():
            for np in PROCESSES:
                time = data[alg][size].get(np)
                if time and time < best_time:
                    best_time = time
                    best_alg = ALGORITHMS[alg]
                    best_np = np
        
        if best_alg:
            print(f"  Размер {size}x{size}: Лучший алгоритм - {best_alg} "
                  f"({best_np} процессов, время: {best_time:.6f} с)")

def main():
    # Сбор данных
    data = collect_data()
    
    # Построение графиков
    plot_performance_graphs(data)
    
    # Вывод таблиц результатов
    print_results_table(data)
    
    # Выводы
    print_conclusions(data)
    
    plt.show()

if __name__ == '__main__':
    main()


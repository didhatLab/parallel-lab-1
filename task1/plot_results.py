#!/usr/bin/env python3
"""
Скрипт для построения графиков времени выполнения, ускорения и эффективности
для параллельной программы вычисления π методом Монте-Карло
"""

import subprocess
import re
import matplotlib.pyplot as plt
import numpy as np

# Количество точек для тестирования
N_POINTS = 10000000

# Количество процессов для тестирования
PROCESSES = [1, 2, 4, 8, 16]

def run_experiment(num_processes, n_points):
    """Запускает эксперимент и возвращает время выполнения"""
    # Используем --oversubscribe для запуска больше процессов, чем доступно ядер
    cmd = ['mpirun', '--oversubscribe', '-np', str(num_processes), './monte_carlo_pi', str(n_points)]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
        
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
            
        print(f"Ошибка: не удалось извлечь время для {num_processes} процессов")
        print(f"stdout: {result.stdout}")
        print(f"stderr: {result.stderr}")
        return None
        
    except subprocess.TimeoutExpired:
        print(f"Время ожидания истекло для {num_processes} процессов")
        return None
    except Exception as e:
        print(f"Ошибка при запуске для {num_processes} процессов: {e}")
        return None

def main():
    print("Запуск экспериментов для построения графиков...")
    print(f"Количество точек: {N_POINTS}")
    print(f"Количество процессов: {PROCESSES}")
    print()
    
    times = []
    
    # Запуск экспериментов
    for np in PROCESSES:
        print(f"Запуск с {np} процессом(ами)...")
        time = run_experiment(np, N_POINTS)
        if time is not None:
            times.append(time)
            print(f"  Время выполнения: {time:.6f} секунд")
        else:
            print(f"  Ошибка при выполнении")
            times.append(None)
        print()
    
    # Проверка наличия данных
    if all(t is None for t in times):
        print("Ошибка: не удалось получить данные для построения графиков")
        return
    
    # Вычисление ускорения и эффективности
    time_seq = times[0]  # Время для одного процесса
    
    speedups = []
    efficiencies = []
    
    for i, time in enumerate(times):
        if time is not None and time > 0:
            speedup = time_seq / time
            efficiency = speedup / PROCESSES[i]
            speedups.append(speedup)
            efficiencies.append(efficiency)
        else:
            speedups.append(None)
            efficiencies.append(None)
    
    # Построение графиков
    fig, axes = plt.subplots(1, 3, figsize=(18, 5))
    
    # График времени выполнения
    ax1 = axes[0]
    valid_processes = [p for p, t in zip(PROCESSES, times) if t is not None]
    valid_times = [t for t in times if t is not None]
    ax1.plot(valid_processes, valid_times, 'bo-', linewidth=2, markersize=8)
    ax1.set_xlabel('Количество процессов', fontsize=12)
    ax1.set_ylabel('Время выполнения (секунды)', fontsize=12)
    ax1.set_title('Время выполнения', fontsize=14, fontweight='bold')
    ax1.grid(True, alpha=0.3)
    ax1.set_xscale('log', base=2)
    
    # График ускорения
    ax2 = axes[1]
    valid_speedups = [s for s in speedups if s is not None]
    ax2.plot(valid_processes, valid_speedups, 'go-', linewidth=2, markersize=8, label='Реальное ускорение')
    ax2.plot(valid_processes, valid_processes, 'r--', linewidth=2, label='Идеальное ускорение')
    ax2.set_xlabel('Количество процессов', fontsize=12)
    ax2.set_ylabel('Ускорение', fontsize=12)
    ax2.set_title('Ускорение', fontsize=14, fontweight='bold')
    ax2.legend(fontsize=10)
    ax2.grid(True, alpha=0.3)
    ax2.set_xscale('log', base=2)
    
    # График эффективности
    ax3 = axes[2]
    valid_efficiencies = [e for e in efficiencies if e is not None]
    ax3.plot(valid_processes, valid_efficiencies, 'mo-', linewidth=2, markersize=8)
    ax3.axhline(y=1.0, color='r', linestyle='--', linewidth=2, label='Идеальная эффективность')
    ax3.set_xlabel('Количество процессов', fontsize=12)
    ax3.set_ylabel('Эффективность', fontsize=12)
    ax3.set_title('Эффективность', fontsize=14, fontweight='bold')
    ax3.legend(fontsize=10)
    ax3.grid(True, alpha=0.3)
    ax3.set_xscale('log', base=2)
    ax3.set_ylim([0, 1.1])
    
    plt.tight_layout()
    
    # Сохранение графика
    output_file = 'performance_graphs.png'
    plt.savefig(output_file, dpi=300, bbox_inches='tight')
    print(f"Графики сохранены в файл: {output_file}")
    
    # Вывод таблицы результатов
    print("\n" + "="*70)
    print("Результаты экспериментов")
    print("="*70)
    print(f"{'Процессы':<10} {'Время (с)':<15} {'Ускорение':<15} {'Эффективность':<15}")
    print("-"*70)
    for i, np in enumerate(PROCESSES):
        time_str = f"{times[i]:.6f}" if times[i] is not None else "N/A"
        speedup_str = f"{speedups[i]:.4f}" if speedups[i] is not None else "N/A"
        eff_str = f"{efficiencies[i]:.4f}" if efficiencies[i] is not None else "N/A"
        print(f"{np:<10} {time_str:<15} {speedup_str:<15} {eff_str:<15}")
    print("="*70)
    
    # Выводы
    print("\nВыводы:")
    print(f"- Последовательное время выполнения (1 процесс): {times[0]:.6f} с")
    if len(valid_times) > 1:
        best_time_idx = valid_times.index(min(valid_times))
        best_processes = valid_processes[best_time_idx]
        print(f"- Наилучшее время выполнения: {min(valid_times):.6f} с ({best_processes} процессов)")
        print(f"- Максимальное ускорение: {max(valid_speedups):.4f}x ({valid_processes[valid_speedups.index(max(valid_speedups))]} процессов)")
        print(f"- Максимальная эффективность: {max(valid_efficiencies):.4f} ({valid_processes[valid_efficiencies.index(max(valid_efficiencies))]} процессов)")
        
        # Анализ эффективности
        if len(valid_efficiencies) > 1:
            efficiency_decrease = valid_efficiencies[0] - valid_efficiencies[-1]
            print(f"- Снижение эффективности при увеличении процессов: {efficiency_decrease:.4f}")
    
    plt.show()

if __name__ == '__main__':
    main()


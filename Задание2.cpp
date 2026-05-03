#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <random>
#include <atomic>

std::atomic<bool> hardwareInfoPrinted(false);


void addRange(const std::vector<double>& a,
              const std::vector<double>& b,
              std::vector<double>& result,
              size_t start, size_t end) {
    
    bool expected = false;
    if (hardwareInfoPrinted.compare_exchange_strong(expected, true)) {
        std::cout << "[Поток] Доступно аппаратных ядер: "
                  << std::thread::hardware_concurrency() << std::endl;
    }

    for (size_t i = start; i < end; ++i) {
        result[i] = a[i] + b[i];
    }
}


double parallelAdd(const std::vector<double>& a,
                   const std::vector<double>& b,
                   std::vector<double>& result,
                   int numThreads) {
    size_t n = a.size();
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    size_t chunk = n / numThreads;
    size_t remainder = n % numThreads;

    auto startTime = std::chrono::high_resolution_clock::now();

    size_t start = 0;
    for (int t = 0; t < numThreads; ++t) {
        size_t end = start + chunk + (t < (int)remainder ? 1 : 0);
        threads.emplace_back(addRange, std::cref(a), std::cref(b),
                             std::ref(result), start, end);
        start = end;
    }

    for (auto& th : threads) th.join();

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = endTime - startTime;
    return elapsed.count();

void fillVectors(std::vector<double>& a, std::vector<double>& b) {
    std::mt19937 gen(42);
    std::uniform_real_distribution<double> dist(0.0, 100.0);
    for (size_t i = 0; i < a.size(); ++i) {
        a[i] = dist(gen);
        b[i] = dist(gen);
    }
}

int main() {
    std::vector<size_t> sizes = {1000, 10000, 100000, 1000000};
    std::vector<int> threadCounts = {2, 4, 8, 16};

    // Таблица результатов: [размер][число потоков] -> время в мс
    std::vector<std::vector<double>> results(sizes.size(),
                                             std::vector<double>(threadCounts.size(), 0.0));

    std::cout << "Запуск параллельного сложения векторов...\n" << std::endl;

    for (size_t i = 0; i < sizes.size(); ++i) {
        size_t n = sizes[i];
        std::vector<double> a(n), b(n), result(n);
        fillVectors(a, b);

        for (size_t j = 0; j < threadCounts.size(); ++j) {
            // Несколько прогонов для усреднения времени
            const int runs = 5;
            double total = 0.0;
            for (int r = 0; r < runs; ++r) {
                total += parallelAdd(a, b, result, threadCounts[j]);
            }
            results[i][j] = total / runs;
        }
    }

    // Вывод таблицы результатов
    std::cout << "\n=========================================================================\n";
    std::cout << "Время выполнения сложения векторов (мс), усреднено по 5 запускам\n";
    std::cout << "=========================================================================\n";

    std::cout << std::setw(12) << "Размер";
    for (int t : threadCounts) {
        std::cout << std::setw(14) << (std::to_string(t) + " потоков");
    }
    std::cout << std::setw(18) << "Лучшее" << std::endl;
    std::cout << std::string(75, '-') << std::endl;

    std::cout << std::fixed << std::setprecision(4);
    for (size_t i = 0; i < sizes.size(); ++i) {
        std::cout << std::setw(12) << sizes[i];

        double bestTime = results[i][0];
        int bestThreads = threadCounts[0];

        for (size_t j = 0; j < threadCounts.size(); ++j) {
            std::cout << std::setw(14) << results[i][j];
            if (results[i][j] < bestTime) {
                bestTime = results[i][j];
                bestThreads = threadCounts[j];
            }
        }
        std::cout << std::setw(14) << bestThreads << " пот.";
        std::cout << std::endl;
    }
    std::cout << std::string(75, '-') << std::endl;

    // Определение оптимального числа потоков по сумме всех тестов
    std::vector<double> totals(threadCounts.size(), 0.0);
    for (size_t j = 0; j < threadCounts.size(); ++j) {
        for (size_t i = 0; i < sizes.size(); ++i) {
            totals[j] += results[i][j];
        }
    }
    int bestIdx = 0;
    for (size_t j = 1; j < totals.size(); ++j) {
        if (totals[j] < totals[bestIdx]) bestIdx = (int)j;
    }

    std::cout << "\nИтог: в среднем самый быстрый результат даёт "
              << threadCounts[bestIdx] << " потоков." << std::endl;

    return 0;
}

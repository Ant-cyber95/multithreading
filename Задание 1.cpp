#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>

std::mutex mtx;
int clientCounter = 0; 

void clientThread(int maxClients) {
    for (int i = 1; i <= maxClients; ++i) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        {
            std::lock_guard<std::mutex> lock(mtx);
            ++clientCounter;
            std::cout << "[Клиент] Пришёл клиент №" << i
                      << ". В очереди: " << clientCounter << std::endl;
        }
    }
    std::cout << "[Клиент] Все клиенты пришли (" << maxClients << ")." << std::endl;
}

// Поток-операционист: раз в 2 секунды уменьшает счётчик
void operatorThread(int maxClients) {
    int served = 0;
    while (served < maxClients) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        std::lock_guard<std::mutex> lock(mtx);
        if (clientCounter > 0) {
            --clientCounter;
            ++served;
            std::cout << "[Операционист] Обслужил клиента. Осталось в очереди: "
                      << clientCounter << " (всего обслужено: " << served << ")"
                      << std::endl;
        } else {
            std::cout << "[Операционист] Очередь пуста, жду клиентов..." << std::endl;
        }
    }
    std::cout << "[Операционист] Все клиенты обслужены. Рабочий день окончен." << std::endl;
}

int main() {
    int maxClients;
    std::cout << "Введите максимальное количество клиентов: ";
    std::cin >> maxClients;

    if (maxClients <= 0) {
        std::cerr << "Количество клиентов должно быть положительным." << std::endl;
        return 1;
    }

    std::cout << "Открываем окошко обслуживания...\n" << std::endl;

    std::thread tClient(clientThread, maxClients);
    std::thread tOperator(operatorThread, maxClients);

    tClient.join();
    tOperator.join();

    std::cout << "\nПрограмма завершена." << std::endl;
    return 0;
}

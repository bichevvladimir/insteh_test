/*
 * Файл: server_app.cpp
 *
 * Copyright (c) 2026 Vladimir Bichev
 *
 * Разрешается повторное распространение и использование как в виде исходного кода,
 * так и в двоичной форме, с изменениями или без, при соблюдении следующих условий:
 *
 * 1. При повторном распространении исходного кода должно сохраняться указанное
 *    выше уведомление об авторском праве, этот список условий и последующий
 *    отказ от гарантий.
 * 2. При повторном распространении в двоичной форме должна сохраняться указанная
 *    выше информация об авторском праве, этот список условий и последующий
 *    отказ от гарантий в документации и/или в других материалах, поставляемых
 *    при распространении.
 *
 * ЭТА ПРОГРАММА ПРЕДОСТАВЛЕНА «КАК ЕСТЬ», БЕЗ КАКИХ-ЛИБО ГАРАНТИЙ, ЯВНО ВЫРАЖЕННЫХ
 * ИЛИ ПОДРАЗУМЕВАЕМЫХ, ВКЛЮЧАЯ, НО НЕ ОГРАНИЧИВАЯСЬ ГАРАНТИЯМИ ТОВАРНОЙ
 * ПРИГОДНОСТИ ИЛИ СООТВЕТСТВИЯ КОНКРЕТНЫМ ЦЕЛЯМ. АВТОР НЕ НЕСЁТ ОТВЕТСТВЕННОСТИ
 * ЗА ЛЮБОЙ ВОЗМОЖНЫЙ ВРЕД, ПРИЧИНЕННЫЙ ИСПОЛЬЗОВАНИЕМ ЭТОЙ ПРОГРАММЫ.
 */

#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <ctime>
#include <chrono>
#include <thread>
#include <vector>
#include <signal.h>
#include <atomic>
#include <fcntl.h>

const char* SOCKET_PATH = "/tmp/testserversocet";
std::atomic<bool> server_running(true);
std::mutex log_mutex;
std::vector<std::thread> client_threads;

// Обработчик сигналов для корректного завершения
void signal_handler(int sig) {
//	std::cout << "\nПолучен сигнал " << sig << ". Инициируем завершение сервера...\n";
	server_running = false;
}

// Получение локального времени
std::string get_current_local_time() {
	auto now = std::chrono::system_clock::now();
	std::time_t now_time = std::chrono::system_clock::to_time_t(now);
	struct tm local_time;
	localtime_r(&now_time, &local_time);

	char buffer[20];
	strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time);
	return std::string(buffer);
}

void log_message(const std::string& message) {
	std::lock_guard<std::mutex> lock(log_mutex);
	std::ofstream log_file("server.log", std::ios::app);
	if (log_file.is_open()) {
		log_file << "[" << get_current_local_time() << "] " << message << "\n";
		log_file.flush();
	}
}

// Обработчик потока для одного клиента
void handle_client(int client_fd) {
	log_message("Новый клиент подключен (FD: " + std::to_string(client_fd) + ")");
//	std::cout << "[" << get_current_local_time() << "] Новый клиент подключен (FD: " << client_fd << ")\n";

	char buffer[1024];
	while (server_running) {ssize_t bytes = recv(client_fd, buffer, sizeof(buffer) - 1, MSG_DONTWAIT);

	if (bytes == -1) {
		if (errno == EAGAIN || errno == EWOULDBLOCK) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Нет данных для чтения пауза
			continue;
		}
		break; // Ошибка чтения
	}

	if (bytes == 0) {
		// Клиент закрыл соединение
		break;
	}

	buffer[bytes] = '\0';
	std::string original_str(buffer);
	std::string input = original_str;

	// Очистка от управляющих символов
	input.erase(std::remove(input.begin(), input.end(), '\n'), input.end());
	input.erase(std::remove(input.begin(), input.end(), '\r'), input.end());
	std::string clean_log_str = original_str;
	clean_log_str.erase(std::remove(clean_log_str.begin(), clean_log_str.end(), '\n'), clean_log_str.end());
	clean_log_str.erase(std::remove(clean_log_str.begin(), clean_log_str.end(), '\r'), clean_log_str.end());

	// Замер времени обработки
	auto start_time = std::chrono::high_resolution_clock::now();
	std::reverse(input.begin(), input.end());
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

	// Формирование ответа
	input += '\n';
	send(client_fd, input.c_str(), input.size(), 0);

	// Логирование
	log_message("Клиент FD:" + std::to_string(client_fd) + 
			" | Строка: \"" + clean_log_str + "\" | Обработка: " + 
			std::to_string(duration.count()) + " мкс");
//		std::cout << "[" << get_current_local_time() << "] FD:" << client_fd 
//			<< " Обработано: \"" << clean_log_str << "\" -> \"" 
//			<< input.substr(0, input.size()-1) << "\" (" 
//			<< duration.count() << " мкс)\n";
	}

	close(client_fd);
	log_message("Клиент отключен (FD: " + std::to_string(client_fd) + ")");
//	std::cout << "[" << get_current_local_time() << "] Клиент отключен (FD: " << client_fd << ")\n";
}

int main() {
	// Регистрация обработчиков сигналов
	signal(SIGINT, signal_handler);
	signal(SIGTERM, signal_handler);

	// Очистка старого сокета
	unlink(SOCKET_PATH);

	// Создание сокета
	int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (server_fd == -1) {
		std::cerr << "Ошибка создания сокета: " << strerror(errno) << std::endl;
		return 1;
	}

	// Настройка адреса
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

	// Привязка сокета
	if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		std::cerr << "Ошибка bind: " << strerror(errno) << std::endl;
		close(server_fd);
		unlink(SOCKET_PATH);
		return 1;
	}

	// Ожидание подключений (очередь до 10 клиентов)
	if (listen(server_fd, 10) == -1) {
		std::cerr << "Ошибка listen: " << strerror(errno) << std::endl;
		close(server_fd);
		unlink(SOCKET_PATH);
		return 1;
	}

	log_message("СЕРВЕР ЗАПУЩЕН (многопоточный режим)");
//	std::cout << "Многопоточный сервер запущен на " << SOCKET_PATH << "\n";
//	std::cout << "Для завершения нажмите Ctrl+C\n" << std::endl;

	// Устанавливаем неблокирующий режим для accept
	int flags = fcntl(server_fd, F_GETFL, 0);
	fcntl(server_fd, F_SETFL, flags | O_NONBLOCK);

	while (server_running) {
		struct sockaddr_un client_addr;
		socklen_t client_len = sizeof(client_addr);

	// Принятие подключения (неблокирующий режим)
	int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);

	if (client_fd == -1) {
		if (errno == EAGAIN || errno == EWOULDBLOCK) {
			// Нет новых подключений - ждём немного
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			continue;
		}
		if (errno == EINTR) continue; // Прервано сигналом
			std::cerr << "Ошибка accept: " << strerror(errno) << std::endl;
			continue;
		}

	// Устанавливаем неблокирующий режим для клиентского сокета
	flags = fcntl(client_fd, F_GETFL, 0);
	fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);

	// Создаём поток для обработки клиента
	client_threads.emplace_back(std::thread(handle_client, client_fd));

	// Отделяем поток, чтобы не хранить все дескрипторы
	client_threads.back().detach();
	}

	// Очистка перед завершением
	std::cout << "\nОжидание завершения клиентских потоков..." << std::endl;
	// Закрываем серверный сокет для разблокировки accept
	close(server_fd);

	// Ждём завершения всех потоков (максимум 5 секунд)
	auto start_time = std::chrono::steady_clock::now();
	while (!client_threads.empty() && 
		std::chrono::steady_clock::now() - start_time < std::chrono::seconds(5)) {
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	// Принудительно закрываем оставшиеся соединения
	unlink(SOCKET_PATH);
	log_message("СЕРВЕР ОСТАНОВЛЕН");
	std::cout << "Сервер корректно завершил работу.\n";
	return 0;
}

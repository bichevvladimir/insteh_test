/*
 * Файл: client_app.cpp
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
#include <chrono>
#include <thread>

const char* SOCKET_PATH = "/tmp/testserversocet";

int main() {
	std::cout << "Запуск клиента...\n";

	// Создание сокета
	int sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sockfd == -1) {
		std::cerr << "Ошибка создания сокета: " << strerror(errno) << std::endl;
		return 1;
	}

	// Настройка адреса
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

	// Подключение к серверу (с повторными попытками)
	std::cout << "Подключение к серверу " << SOCKET_PATH << "...\n";
	int attempts = 0;
	while (attempts < 5) {
		if (connect(sockfd, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
			std::cout << "Успешное подключение к серверу!\n\n";
			break;
		}

		attempts++;
		std::cerr << "Попытка " << attempts << "/5: " << strerror(errno) << std::endl;
		if (attempts == 5) {
			std::cerr << "Не удалось подключиться к серверу. Убедитесь, что сервер запущен.\n";
			close(sockfd);
			return 1;
		}
		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	std::cout << "Введите строки для отправки на сервер (введите 'quit' для выхода):\n";
	std::string line;
	char buffer[1024];

	while (true) {
		std::cout << "Введите запрос: ";
		if (!std::getline(std::cin, line)) break;
		if (line == "quit") break;

	// Отправка строки
	line += '\n';
	if (send(sockfd, line.c_str(), line.size(), 0) == -1) {
		std::cerr << "Ошибка отправки: " << strerror(errno) << std::endl;
		break;
	}

	// Получение ответа
	ssize_t bytes = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
	if (bytes <= 0) {
		if (bytes == 0) {
			std::cerr << "Сервер закрыл соединение.\n";
		}
		else {
			std::cerr << "Ошибка получения данных: " << strerror(errno) << std::endl;
		}
		break;
		}

		buffer[bytes] = '\0';
		std::cout << "Ответ: " << buffer;
	}

	close(sockfd);
	std::cout << "\nКлиент завершил работу.\n";
	return 0;
}

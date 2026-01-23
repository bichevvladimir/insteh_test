#!/bin/bash

# Файл: instehtestapp.sh
#
# Copyright (c) 2026 Vladimir Bichev
#
# Разрешается повторное распространение и использование как в виде исходного кода,
# так и в двоичной форме, с изменениями или без, при соблюдении следующих условий:
#
# 1. При повторном распространении исходного кода должно сохраняться указанное
#    выше уведомление об авторском праве, этот список условий и последующий
#    отказ от гарантий.
# 2. При повторном распространении в двоичной форме должна сохраняться указанная
#    выше информация об авторском праве, этот список условий и последующий
#    отказ от гарантий в документации и/или в других материалах, поставляемых
#    при распространении.
#
# ЭТА ПРОГРАММА ПРЕДОСТАВЛЕНА «КАК ЕСТЬ», БЕЗ КАКИХ-ЛИБО ГАРАНТИЙ, ЯВНО ВЫРАЖЕННЫХ
# ИЛИ ПОДРАЗУМЕВАЕМЫХ, ВКЛЮЧАЯ, НО НЕ ОГРАНИЧИВАЯСЬ ГАРАНТИЯМИ ТОВАРНОЙ
# ПРИГОДНОСТИ ИЛИ СООТВЕТСТВИЯ КОНКРЕТНЫМ ЦЕЛЯМ. АВТОР НЕ НЕСЁТ ОТВЕТСТВЕННОСТИ
# ЗА ЛЮБОЙ ВОЗМОЖНЫЙ ВРЕД, ПРИЧИНЕННЫЙ ИСПОЛЬЗОВАНИЕМ ЭТОЙ ПРОГРАММЫ.


CLIENT_APP="./clientapp"
SERVER_APP="./serverapp"
PORT="/tmp/testserversocet"
IN_FIFO="/tmp/clientapp_input.$$"
OUT_FIFO="/tmp/clientapp_output.$$"
RUNNING=false


cleanup(){
	# Проверить, жив ли процесс клиента
	if kill -0 "$CLIENT_APP_PID" 2>/dev/null; then
		echo "Завершение приложения клиента..."
		kill "$CLIENT_APP_PID"
		wait "$CLIENT_APP_PID" 2>/dev/null
	else
		echo "Приложение клиента завершено."
	fi

        # Проверить, жив ли процесс сервера
        if kill -0 "$SERVER_APP_PID" 2>/dev/null; then
                echo "Завершение приложения сервера..."
                kill "$SERVER_APP_PID"
                wait "$SERVER_APP_PID" 2>/dev/null
        else
                echo "Приложение сервера завершено."
        fi

	RUNNING=false
	rm -f "$IN_FIFO" "$OUT_FIFO" "$PORT"
	exit
}

# Проверка существования прогорамм
if [ ! -x "$CLIENT_APP" ]; then
	echo "Ошибка: приложение '$CLIENT_APP' не найдено или не исполняемо." >&2
	exit 1
fi

if [ ! -x "$SERVER_APP" ]; then
	echo "Ошибка: приложение '$SERVER_APP' не найдено или не исполняемо." >&2
	exit 1
fi

# Обработать сигналы
trap cleanup EXIT INT TERM

echo "Ожидаю команду: старт / start"

while true; do
	read -r cmd

	case "$cmd" in
		старт|start)
			if [ "$RUNNING" = true ]; then
				echo "Приложение уже запущено"
				continue
			fi

			# Создать FIFO
			mkfifo "$IN_FIFO" "$OUT_FIFO" || { echo "Не удалось создать INFIFO"; exit 1; }
			wait

			# Запуск демона сервера
			"$SERVER_APP" 2>&1 &
			SERVER_APP_PID=$!
			echo "Сервер запущен с PID: '$SERVER_APP_PID'"

			# Запуск клиента с перенаправлением потоков
			"$CLIENT_APP" < "$IN_FIFO" > "$OUT_FIFO" 2>&1 &
			CLIENT_APP_PID=$!
			echo "Клиент запущен с PID: '$CLIENT_APP_PID'"

			# Запустить фоновое чтение вывода
			(
			cat "$OUT_FIFO"
			) &

			# Открыть каналы для чтения/записи
			exec 3>"$IN_FIFO"

			# Переключиться в режим передачи ввода
			while read -r user_input; do
				case "$user_input" in
					стоп|stop)
						echo "Остановка приложения..."
						cleanup
						break 2  # Выход из обоих циклов
						;;
					*)
						echo "$user_input" >&3
						;;
				esac
			done
			;;

		стоп|stop)
			if [ "$RUNNING" = false ]; then
				echo "Приложение не запущено"
			else
				echo "Используйте команду 'стоп' только в режиме общения."
			fi
			;;

		*)
			echo "Неизвестная команда. Используйте: старт / start"
			;;
	esac
done

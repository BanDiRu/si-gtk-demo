# Makefile для сборки демонстрационного GTK-приложения
# Использование:
#   make          — собрать проект
#   make clean    — удалить скомпилированный файл
#   make run      — собрать и запустить

CC     = gcc
TARGET = demo
SRC    = demo.c

# Флаги компиляции:
#   pkg-config --cflags gtk+-3.0  — пути к заголовкам GTK
#   -Wall -Wextra                 — включаем все предупреждения
#   -g                            — отладочная информация
CFLAGS = $(shell pkg-config --cflags gtk+-3.0) -Wall -Wextra -g

# Флаги компоновщика:
#   pkg-config --libs gtk+-3.0    — подключаем библиотеки GTK
LIBS   = $(shell pkg-config --libs gtk+-3.0)

# Главная цель — собрать исполняемый файл
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)
	@echo "Сборка завершена: ./$(TARGET)"

# Запуск программы
run: $(TARGET)
	./$(TARGET)

# Запуск с аргументами (демонстрация темы 7-8)
run-args: $(TARGET)
	./$(TARGET) --imya Ivan --vozrast 21 --gruppa B3

# Удалить скомпилированный файл
clean:
	rm -f $(TARGET)
	@echo "Очищено."

.PHONY: clean run run-args

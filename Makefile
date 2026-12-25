CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
TARGET = sysmonitord
SRC = src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC) src/config.h src/collector.h src/logger.h src/temperature.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/
	install -d /etc/sysmonitord
	install -m 644 config/config.conf /etc/sysmonitord/
	install -m 644 systemd/sysmonitord.service /etc/systemd/system/
	systemctl daemon-reload

uninstall:
	systemctl stop sysmonitord || true
	systemctl disable sysmonitord || true
	rm -f /usr/local/bin/$(TARGET)
	rm -rf /etc/sysmonitord
	rm -f /etc/systemd/system/sysmonitord.service
	systemctl daemon-reload

.PHONY: all clean install uninstall

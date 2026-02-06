CC = g++
CFLAGS = -Wall -Wextra -pedantic -std=c++20
LDFLAGS =

SRCS = main.cpp TCP/tcp_client_core.cpp TCP/tcp_client_listener.cpp TCP/tcp_client_sender.cpp \
       UDP/udp_client_core.cpp UDP/udp_client_listener.cpp UDP/udp_client_message_constructor.cpp \
       UDP/udp_client_sender.cpp validators/validators.cpp
OBJS = $(SRCS:.cpp=.o)

TARGET = IPK24-CHAT

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@
	rm -f $(OBJS)

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
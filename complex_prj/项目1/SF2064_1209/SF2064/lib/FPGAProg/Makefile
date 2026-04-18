# 编译器和标志
CC = gcc
CFLAGS = -Wall -Wextra -fPIC -Irtm -I../p2s/include
LDFLAGS = -L../p2s -lp2s
SHARED_FLAG = -shared

# 源文件和目标文件
#SRC_DIR = FPGAProg
#SRCS = $(wildcard $(SRC_DIR)/*.c)
#OBJS = $(patsubst $(SRC_DIR)/%.c, %.o, $(SRCS))
SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
TARGET = libFPGAProg.so

# 默认目标：生成动态库
all: $(TARGET)

# 生成动态库
$(TARGET): $(OBJS)
	$(CC) $(SHARED_FLAG) -o $@ $^ $(LDFLAGS)

# 编译源文件到目标文件
%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
